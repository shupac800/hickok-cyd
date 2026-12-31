#pragma once
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_ERR_INVALID_ARG 1
#define ESP_ERR_INVALID_SIZE 2
#define ESP_ERR_INVALID_STATE 3
#define ESP_ERR_INVALID_VERSION 4
#define ESP_ERR_NVS_NOT_FOUND 5
#define ESP_ERR_NVS_NOT_ENOUGH_SPACE 6
const char *esp_err_to_name(esp_err_t err);
