#pragma once

#include "esp_err.h"
#include "esp_lcd_touch.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize the independently selected touch controller
 *
 * Select the touch driver in menuconfig -> Touch Selection independently of
 * the display panel. Coordinate limits follow the selected panel resolution.
 *
 * Must be called after bsp_init(), because the reset line may live on the
 * board's IO expander.
 *
 * @param[out] out_touch  Required. NULL on failure or when disabled by menuconfig.
 * @return
 *      - ESP_OK with a live handle, or with NULL when touch is disabled
 *      - ESP_ERR_NOT_SUPPORTED if the selected reset or driver is unavailable
 *      - The original reset, probe, bus, IO or driver error on failure
 */
esp_err_t touch_init(esp_lcd_touch_handle_t *out_touch);

#ifdef __cplusplus
}
#endif
