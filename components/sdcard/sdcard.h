#pragma once

#include "esp_err.h"

esp_err_t sdcard_init(void);

/* Startup mount result; ESP_ERR_NOT_FINISHED before sdcard_init(). */
esp_err_t sdcard_init_result(void);
