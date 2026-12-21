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
 * @return ESP_OK when the HMI has been created, even if touch is unavailable.
 *         Success does not imply that the first frame has reached the LCD.
 */
esp_err_t lvgl_init(esp_lcd_panel_handle_t panel, esp_lcd_touch_handle_t touch);

#ifdef __cplusplus
}
#endif
