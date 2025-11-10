#include "http_server.h"

#include <esp_http_server.h>
#include <esp_spiffs.h>
#include <esp_log.h>
#include <esp_vfs.h>
#include <websocket.h>

#include "websocket.h"

#include <algorithm>

/* Max length a file path can have on storage */
#define FILE_PATH_MAX (ESP_VFS_PATH_MAX + CONFIG_SPIFFS_OBJ_NAME_LEN)

/* Max size of an individual file. Make sure this
 * value is same as that set in upload_script.html */
#define MAX_FILE_SIZE (200 * 1024) // 200 KB
#define MAX_FILE_SIZE_STR "200KB"

/* Scratch buffer size */
#define SCRATCH_BUFSIZE 8192

struct file_server_data {
	/* Base path of file storage */
	char base_path[ESP_VFS_PATH_MAX + 1];

	/* Scratch buffer for temporary storage during file transfer */
	char scratch[SCRATCH_BUFSIZE];
};

static const char *TAG = "file_server";

void mount_fs() {
	static const char *TAG = "filesystem";

	ESP_LOGI(TAG, "Initializing SPIFFS");

	esp_vfs_spiffs_conf_t conf = { .base_path = "/spiffs", .partition_label = NULL, .max_files = 5, .format_if_mount_failed = false };

	// Use settings defined above to initialize and mount SPIFFS filesystem.
	// Note: esp_vfs_spiffs_register is an all-in-one convenience function.
	esp_err_t ret = esp_vfs_spiffs_register(&conf);

	if (ret != ESP_OK) {
		if (ret == ESP_FAIL) {
			ESP_LOGE(TAG, "Failed to mount or format filesystem");
		} else if (ret == ESP_ERR_NOT_FOUND) {
			ESP_LOGE(TAG, "Failed to find SPIFFS partition");
		} else {
			ESP_LOGE(TAG, "Failed to initialize SPIFFS (%s)", esp_err_to_name(ret));
		}
		return;
	}
}

/////////////////////////////

#define IS_FILE_EXT(filename, ext) (strcasecmp(&filename[strlen(filename) - sizeof(ext) + 1], ext) == 0)

/* Set HTTP response content type according to file extension */
static esp_err_t set_content_type_from_file(httpd_req_t *req, const char *filename) {
	if (IS_FILE_EXT(filename, ".pdf")) {
		return httpd_resp_set_type(req, "application/pdf");
	} else if (IS_FILE_EXT(filename, ".html")) {
		return httpd_resp_set_type(req, "text/html");
	} else if (IS_FILE_EXT(filename, ".jpeg")) {
		return httpd_resp_set_type(req, "image/jpeg");
	} else if (IS_FILE_EXT(filename, ".ico")) {
		return httpd_resp_set_type(req, "image/x-icon");
	} else if (IS_FILE_EXT(filename, ".js")) {
		return httpd_resp_set_type(req, "text/javascript");
	} else if (IS_FILE_EXT(filename, ".css")) {
		return httpd_resp_set_type(req, "text/css");
	} else if (IS_FILE_EXT(filename, ".json")) {
		return httpd_resp_set_type(req, "application/json");
	} else if (IS_FILE_EXT(filename, ".png")) {
		return httpd_resp_set_type(req, "image/png");
	} else if (IS_FILE_EXT(filename, ".svg")) {
		return httpd_resp_set_type(req, "image/svg+xml");
	} else if (IS_FILE_EXT(filename, ".woff")) {
		return httpd_resp_set_type(req, "application/font-woff");
	} else if (IS_FILE_EXT(filename, ".woff2")) {
		return httpd_resp_set_type(req, "application/font-woff2");
	}
	/* This is a limited set only */
	/* For any other type always set as plain text */
	return httpd_resp_set_type(req, "text/plain");
}

/* Handler to redirect incoming GET request for /index.html to /
 * This can be overridden by uploading file with same name */
static esp_err_t index_html_get_handler(httpd_req_t *req) {
	httpd_resp_set_status(req, "307 Temporary Redirect");
	httpd_resp_set_hdr(req, "Location", "/index.html");
	httpd_resp_send(req, NULL, 0); // Response body can be empty
	return ESP_OK;
}

/* Copies the full path into destination buffer and returns
 * pointer to path (skipping the preceding base path) */
static const char *get_path_from_uri(char *dest, const char *base_path, const char *uri, size_t destsize) {
	const size_t base_pathlen = strlen(base_path);
	size_t	     pathlen	  = strlen(uri);

	const char *quest = strchr(uri, '?');
	if (quest) {
		pathlen = std::min<int>(pathlen, quest - uri);
	}
	const char *hash = strchr(uri, '#');
	if (hash) {
		pathlen = std::min<int>(pathlen, hash - uri);
	}

	if (base_pathlen + pathlen + 1 > destsize) {
		/* Full path string won't fit into destination buffer */
		return NULL;
	}

	/* Construct full path (base + path) */
	strcpy(dest, base_path);
	strlcpy(dest + base_pathlen, uri, pathlen + 1);

	/* Return pointer to path, skipping the base */
	return dest + base_pathlen;
}

esp_err_t get_req_handler(httpd_req_t *req) {
	char	    filepath[FILE_PATH_MAX];
	FILE	     *fd = NULL;
	struct stat file_stat;

	const char *filename = get_path_from_uri(filepath, ((struct file_server_data *)req->user_ctx)->base_path, req->uri, sizeof(filepath));

	if (!filename) {
		ESP_LOGE(TAG, "Filename is too long");
		/* Respond with 500 Internal Server Error */
		httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Filename too long");
		return ESP_FAIL;
	}

	// /* If name has trailing '/', respond with directory contents */
	// if (filename[strlen(filename) - 1] == '/') {
	//     return http_resp_dir_html(req, filepath);
	// }

	if (stat(filepath, &file_stat) == -1) {
		/* If file not present on SPIFFS check if URI
         * corresponds to one of the hardcoded paths */
		if (strcmp(filename, "/") == 0) {
			return index_html_get_handler(req);
		}
		// else if (strcmp(filename, "/favicon.ico") == 0) {
		//     return favicon_get_handler(req);
		// }
		ESP_LOGE(TAG, "Failed to stat file : %s", filepath);
		/* Respond with 404 Not Found */
		// httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "File does not exist");
		// return ESP_FAIL;

		
		httpd_resp_set_status(req, "307 Temporary Redirect");
		httpd_resp_set_hdr(req, "Location", "/index.html");
		httpd_resp_send(req, NULL, 0); // Response body can be empty
		return ESP_OK;
		
	}

	fd = fopen(filepath, "r");
	if (!fd) {
		ESP_LOGE(TAG, "Failed to read existing file : %s", filepath);
		/* Respond with 500 Internal Server Error */
		httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to read existing file");
		return ESP_FAIL;
	}

	ESP_LOGI(TAG, "Sending file : %s (%ld bytes)...", filename, file_stat.st_size);
	set_content_type_from_file(req, filename);

	/* Retrieve the pointer to scratch buffer for temporary storage */
	char  *chunk = ((struct file_server_data *)req->user_ctx)->scratch;
	size_t chunksize;
	do {
		/* Read file in chunks into the scratch buffer */
		chunksize = fread(chunk, 1, SCRATCH_BUFSIZE, fd);

		if (chunksize > 0) {
			/* Send the buffer contents as HTTP response chunk */
			if (httpd_resp_send_chunk(req, chunk, chunksize) != ESP_OK) {
				fclose(fd);
				ESP_LOGE(TAG, "File sending failed!");
				/* Abort sending file */
				httpd_resp_sendstr_chunk(req, NULL);
				/* Respond with 500 Internal Server Error */
				httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Failed to send file");
				return ESP_FAIL;
			}
		}

		/* Keep looping till the whole file is sent */
	} while (chunksize != 0);

	/* Close file after sending complete */
	fclose(fd);
	ESP_LOGI(TAG, "File sending complete");

	/* Respond with an empty chunk to signal HTTP response completion */
	httpd_resp_set_hdr(req, "Connection", "close");
	httpd_resp_send_chunk(req, NULL, 0);
	return ESP_OK;
}

//////////////////////////////////////

/*
 * Structure holding server handle
 * and internal socket fd in order
 * to use out of request send
 */
struct async_resp_arg {
	httpd_handle_t hd;
	int	       fd;
};

/*
 * async send function, which we put into the httpd work queue
 */
static void ws_async_send(void *arg) {
	static const char	  *data	= "Async data";
	struct async_resp_arg *resp_arg = (async_resp_arg *)arg;
	httpd_handle_t	       hd	= resp_arg->hd;
	int		       fd	= resp_arg->fd;
	httpd_ws_frame_t       ws_pkt;
	memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
	ws_pkt.payload = (uint8_t *)data;
	ws_pkt.len     = strlen(data);
	ws_pkt.type    = HTTPD_WS_TYPE_TEXT;

	httpd_ws_send_frame_async(hd, fd, &ws_pkt);
	free(resp_arg);
}

static esp_err_t trigger_async_send(httpd_handle_t handle, httpd_req_t *req) {
	struct async_resp_arg *resp_arg = (async_resp_arg *)malloc(sizeof(struct async_resp_arg));
	if (resp_arg == NULL) {
		return ESP_ERR_NO_MEM;
	}
	resp_arg->hd  = req->handle;
	resp_arg->fd  = httpd_req_to_sockfd(req);
	esp_err_t ret = httpd_queue_work(handle, ws_async_send, resp_arg);
	if (ret != ESP_OK) {
		free(resp_arg);
	}
	return ret;
}

esp_err_t sendStringData(httpd_handle_t hd, int fd, const char *data) {
	// Create a WebSocket frame
	httpd_ws_frame_t ws_pkt;
	memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
	ws_pkt.payload = (uint8_t *)data; // Pointer to the FlatBuffer data
	ws_pkt.len     = strlen(data); // Length of the FlatBuffer data
	ws_pkt.type    = HTTPD_WS_TYPE_TEXT; // Set type to binary

	// Send the WebSocket frame
	esp_err_t err = httpd_ws_send_frame_async(hd, fd, &ws_pkt);
	if (err != ESP_OK) {
		ESP_LOGE("WS_SEND", "Failed to send String message: %s", esp_err_to_name(err));
		return err;
	}

	ESP_LOGI("WS_SEND", "String message sent successfully");
	return ESP_OK;
}

esp_err_t sendBinaryData(httpd_handle_t hd, int fd, uint8_t *data, size_t data_len) {
	// Create a WebSocket frame
	httpd_ws_frame_t ws_pkt;
	memset(&ws_pkt, 0, sizeof(httpd_ws_frame_t));
	ws_pkt.payload = data; // Pointer to the FlatBuffer data
	ws_pkt.len     = data_len; // Length of the FlatBuffer data
	ws_pkt.type    = HTTPD_WS_TYPE_BINARY; // Set type to binary

	// Send the WebSocket frame
	esp_err_t err = httpd_ws_send_frame_async(hd, fd, &ws_pkt);
	if (err != ESP_OK) {
		ESP_LOGE("WS_SEND", "Failed to send Binary message: %s", esp_err_to_name(err));
		return err;
	}

	ESP_LOGI("WS_SEND", "Binary message sent successfully");
	return ESP_OK;
}

esp_err_t setup_server(std::function<void(std::span<uint8_t>)> cb, std::function<void(char *, httpd_handle_t hd, int fd)> sCb) {
	mount_fs();

	static struct file_server_data *server_data = NULL;
	static const char		  *base_path   = "/spiffs";

	/* Allocate memory for server data */
	server_data = (struct file_server_data *)calloc(1, sizeof(struct file_server_data));
	if (!server_data) {
		ESP_LOGE(TAG, "Failed to allocate memory for server data");
		return ESP_ERR_NO_MEM;
	}
	strlcpy(server_data->base_path, base_path, sizeof(server_data->base_path));

	httpd_config_t config = HTTPD_DEFAULT_CONFIG();
	httpd_handle_t server = NULL;

	config.core_id = 0;

	/* Use the URI wildcard matching function in order to
     * allow the same handler to respond to multiple different
     * target URIs which match the wildcard scheme */
	config.uri_match_fn = httpd_uri_match_wildcard;

	httpd_uri_t uri_get = { .uri = "/*", .method = HTTP_GET, .handler = get_req_handler, .user_ctx = server_data };

	if (httpd_start(&server, &config) == ESP_OK) {
		esp_err_t ws_reg_ret = register_websocket_handler(server, cb, sCb);
		if (ws_reg_ret != ESP_OK) {
			ESP_LOGE(TAG, "Failed to register WebSocket handler");
		}
		httpd_register_uri_handler(server, &uri_get);

		ESP_LOGI(TAG, "HTTP server started");
	}

	return ESP_OK;
}