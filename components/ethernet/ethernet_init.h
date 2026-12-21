#pragma once

#include "esp_err.h"

esp_err_t ethernet_init(void);

/* Driver startup result; ESP_ERR_NOT_FINISHED until ethernet_init() returns. */
esp_err_t ethernet_init_result(void);
