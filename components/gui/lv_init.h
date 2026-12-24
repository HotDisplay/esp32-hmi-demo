#pragma once

#include "esp_err.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_touch.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize LVGL and bind it to the given panel / touch handles
 *
 * @param panel  LCD panel handle created by display_init()
 * @param touch  touch handle from touch_init(), may be NULL
 *               (then LVGL runs display-only, no input device is created)
 * @return ESP_OK when the LVGL display is registered, even if touch is unavailable.
 *
 * Call once during startup, without holding the LVGL lock. The caller retains
 * ownership of the driver handles and keeps them alive while the port uses
 * them. Restart before retrying a failed startup. After success, use
 * lvgl_port_lock() / lvgl_port_unlock() around application UI creation.
 * This function does not create a UI, wait for a frame or enable backlight.
 */
esp_err_t lvgl_init(esp_lcd_panel_handle_t panel, esp_lcd_touch_handle_t touch);

#ifdef __cplusplus
}
#endif
