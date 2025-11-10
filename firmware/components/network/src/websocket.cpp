#include "websocket.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_http_server.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <functional>
#include <span>
#include <esp_err.h>
#include <mutex>


static const char *TAG = "websocket";

#define MAX_CLIENTS 16
#define WEBSOCKET_PATH "/ws"
#define MAX_JSON_MESSAGE_SIZE 1024 // Maximum size for JSON message
#define MAX_LOG_BUFFER_SIZE 512 // Maximum size for log messages

static httpd_handle_t s_server = NULL; // Static server handle

static std::function<void(std::span<uint8_t>)>		      g_callback;
static std::function<void(char *, httpd_handle_t hd, int fd)> g_stringCallback;

// Buffer for log messages
static char s_log_buffer[MAX_LOG_BUFFER_SIZE];

typedef struct {
	httpd_handle_t hd;
	int	       client_fd;
	bool	       in_use;
} ws_client_t;

struct async_resp_arg {
	httpd_handle_t hd;
	int	       fd;
	char	     *json_message; // Changed to store formatted JSON message
	size_t	       message_len; // Added to store binary data length
};

static ws_client_t clients[MAX_CLIENTS] = { 0 };

static std::mutex g_callback_mutex;
static std::mutex g_server_mutex;

static esp_err_t ws_handler(httpd_req_t *req) {
	if (req->method == HTTP_GET) {
		ESP_LOGI(TAG, "Handshake done, the new connection was opened");
		return ESP_OK;

	}
	httpd_ws_frame_t ws_pkt;
	uint8_t		*buf = NULL;
	memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
	ws_pkt.type = HTTPD_WS_TYPE_TEXT;

	esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);


	if (ret != ESP_OK) {
		ESP_LOGE(TAG, "httpd_ws_recv_frame failed to get frame len with %d", ret);
		return ret;
	}
	ESP_LOGD(TAG, "frame len is %d", ws_pkt.len);
	if (ws_pkt.len) {
		buf = (uint8_t *)calloc(1, ws_pkt.len + 1);
		if (buf == NULL) {
			ESP_LOGE(TAG, "Failed to calloc memory for buf");
			return ESP_ERR_NO_MEM;
		}
		ws_pkt.payload = buf;

		ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
		if (ret != ESP_OK) {
			ESP_LOGE(TAG, "httpd_ws_recv_frame failed with %d", ret);
			free(buf);
			return ret;
		}
	}
	ESP_LOGD(TAG, "Packet type: %d", ws_pkt.type);
	if (ws_pkt.type == HTTPD_WS_TYPE_TEXT) {
		ESP_LOGI(TAG, "received websocket text message");
		g_stringCallback((char *)ws_pkt.payload, req->handle, httpd_req_to_sockfd(req));
		free(buf);
		return ESP_OK;
	} else if (ws_pkt.type == HTTPD_WS_TYPE_BINARY) {
		ESP_LOGI(TAG, "Calling callback binary");
		std::span<uint8_t> data_span(ws_pkt.payload, ws_pkt.len);
		// XXX check if callback is valid
		g_callback(data_span);
		free(buf);
		return ESP_OK;
	}

	free(buf);
	return ESP_OK;
}

esp_err_t register_websocket_handler(httpd_handle_t server, std::function<void(std::span<uint8_t>)> callback,
				     std::function<void(char *, httpd_handle_t hd, int fd)> stringCallback) {
	s_server	 = server; // Store the server handle
	g_callback	 = callback;
	g_stringCallback = stringCallback;

	httpd_uri_t ws = {
		.uri = WEBSOCKET_PATH, .method = HTTP_GET, .handler = ws_handler, .user_ctx = NULL, .is_websocket = true, .handle_ws_control_frames = true
	};

	esp_err_t ret = httpd_register_uri_handler(server, &ws);
	if (ret != ESP_OK) {
		ESP_LOGE(TAG, "Failed to register WebSocket handler");
		return ret;
	}

	return ESP_OK;
}

// Common function to handle client iteration and message sending
static esp_err_t broadcast_to_clients(httpd_handle_t server, const void *data, size_t data_len, httpd_ws_type_t ws_type, void (*send_func)(void *)) {
	if (server == NULL) {
		ESP_LOGE(TAG, "WebSocket server not initialized");
		return ESP_FAIL;
	}

	if (data == NULL) {
		ESP_LOGE(TAG, "Data cannot be NULL");
		return ESP_FAIL;
	}

	ESP_LOGI(TAG, "Sending %s data of length: %d", ws_type == HTTPD_WS_TYPE_TEXT ? "text" : "binary", data_len);

	size_t num_clients = MAX_CLIENTS;
	int    client_fds[MAX_CLIENTS];
	if (httpd_get_client_list(server, &num_clients, client_fds) == ESP_OK) {
		for (size_t i = 0; i < num_clients; ++i) {
			int sock = client_fds[i];
			if (httpd_ws_get_fd_info(server, sock) == HTTPD_WS_CLIENT_WEBSOCKET) {
				struct async_resp_arg *resp_arg = (struct async_resp_arg *)malloc(sizeof(struct async_resp_arg));
				if (resp_arg == NULL) {
					ESP_LOGE(TAG, "Failed to allocate memory for async response");
					continue;
				}

				// Allocate and copy data for this client
				resp_arg->json_message = (char *)malloc(data_len);
				if (resp_arg->json_message == NULL) {
					ESP_LOGE(TAG, "Failed to allocate memory for client data");
					free(resp_arg);
					continue;
				}

				// Copy the data and store its length
				memcpy(resp_arg->json_message, data, data_len);
				resp_arg->message_len = data_len;

				resp_arg->hd = server;
				resp_arg->fd = sock;

				if (httpd_queue_work(resp_arg->hd, send_func, resp_arg) != ESP_OK) {
					ESP_LOGE(TAG, "httpd_queue_work failed!");
					free(resp_arg->json_message);
					free(resp_arg);
					continue;
				}
			}
		}
		return ESP_OK;
	}

	ESP_LOGE(TAG, "httpd_get_client_list failed!");
	return ESP_FAIL;
}

static void send_ws_message(void *arg) {
	struct async_resp_arg *resp_arg = (struct async_resp_arg *)arg;
	httpd_handle_t	       hd	= resp_arg->hd;
	int		       fd	= resp_arg->fd;
	const char		   *message	= resp_arg->json_message;

	httpd_ws_frame_t ws_pkt;
	memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
	ws_pkt.payload = (uint8_t *)message;
	ws_pkt.len     = strlen(message);
	ws_pkt.type    = HTTPD_WS_TYPE_TEXT;

	httpd_ws_send_frame_async(hd, fd, &ws_pkt);
	free(resp_arg->json_message);
	free(resp_arg);
}

static void send_ws_binary_message(void *arg) {
	struct async_resp_arg *resp_arg = (struct async_resp_arg *)arg;
	httpd_handle_t	       hd	= resp_arg->hd;
	int		       fd	= resp_arg->fd;
	const uint8_t	      *data	= (const uint8_t *)resp_arg->json_message;

	httpd_ws_frame_t ws_pkt;
	memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
	ws_pkt.payload = (uint8_t *)data;
	ws_pkt.len     = resp_arg->message_len;
	ws_pkt.type    = HTTPD_WS_TYPE_BINARY;

	httpd_ws_send_frame_async(hd, fd, &ws_pkt);
	free(resp_arg->json_message);
	free(resp_arg);
}

esp_err_t wss_server_send_messages(const char *data) {
	return broadcast_to_clients(s_server, data, strlen(data), HTTPD_WS_TYPE_TEXT, send_ws_message);
}

esp_err_t wss_server_send_binary(const uint8_t *data, size_t data_len) {
	return broadcast_to_clients(s_server, data, data_len, HTTPD_WS_TYPE_BINARY, send_ws_binary_message);
}

// Add type aliases for callbacks
using BinaryMessageCallback = std::function<void(std::span<uint8_t>)>;
using StringMessageCallback = std::function<void(char *, httpd_handle_t, int)>;

// Add proper const-correctness and documentation
esp_err_t setup_server(const BinaryMessageCallback &binary_cb, const StringMessageCallback &string_cb);

esp_err_t sendBinaryData(httpd_handle_t hd, int fd, const uint8_t *data, size_t data_len);

esp_err_t sendStringData(httpd_handle_t hd, int fd, const char *data);
