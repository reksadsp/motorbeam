#pragma once

#include <esp_err.h>
#include <span>
#include <functional>
#include "http_server.h"

#include <esp_http_server.h>

esp_err_t setup_server(std::function<void(std::span<uint8_t>)>, std::function<void(char *, httpd_handle_t, int)>);

esp_err_t sendBinaryData(httpd_handle_t hd, int fd, uint8_t *data, size_t data_len);

esp_err_t sendStringData(httpd_handle_t hd, int fd, const char *data);