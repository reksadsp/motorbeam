#ifndef WEBSOCKET_HANDLER_H
#define WEBSOCKET_HANDLER_H

#include "esp_http_server.h"
#include "esp_err.h"
#include <span>
#include <functional>


enum class WebSocketMessageType {
	PRESET_UP,
	PRESET_DOWN,
};

// Register the WebSocket URI handler with the HTTP server
esp_err_t register_websocket_handler(httpd_handle_t server, std::function<void(std::span<uint8_t>)> callback,
				     std::function<void(char *, httpd_handle_t hd, int fd)> stringCallback);

// Function for other modules to broadcast messages to all connected WebSocket clients
esp_err_t wss_server_send_messages(const char *data);
esp_err_t wss_server_send_binary(const uint8_t *data, size_t data_len);
esp_err_t build_websocket_message(WebSocketMessageType type, char *buffer);
#endif // WEBSOCKET_HANDLER_H
