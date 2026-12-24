/* Alternative app_main for a customer HMI using the existing board configuration. */
#include "bsp.h"
#include "display.h"
#include "esp_check.h"
#include "esp_lvgl_port.h"
#include "lv_init.h"
#include "panel_info.h"
#include "touch.h"

static const char *TAG = "Minimal LVGL";

void app_main(void)
{
    esp_lcd_panel_handle_t panel = NULL;
    esp_lcd_touch_handle_t touch = NULL;

    ESP_RETURN_VOID_ON_ERROR(bsp_init(), TAG, "board initialization failed");
    ESP_RETURN_VOID_ON_ERROR(display_init(&panel), TAG, "display initialization failed");
    esp_err_t touch_result = touch_init(&touch);
    if (touch_result != ESP_OK) {
        ESP_LOGW(TAG, "Continuing without touch: %s", esp_err_to_name(touch_result));
    }
    ESP_RETURN_VOID_ON_ERROR(lvgl_init(panel, touch), TAG, "LVGL initialization failed");

    ESP_RETURN_VOID_ON_ERROR(lvgl_port_lock(0) ? ESP_OK : ESP_ERR_TIMEOUT, TAG, "UI lock failed");
    lv_obj_t *label = lv_label_create(lv_screen_active());
    lv_label_set_text_fmt(label, "%s\n%u x %u", panel_get_name(),
                          (unsigned)panel_get_width(), (unsigned)panel_get_height());
    lv_obj_center(label);
    lvgl_port_unlock();

    /* UI creation has completed. Actual frame transmission is asynchronous. */
    ESP_RETURN_VOID_ON_ERROR(bsp_backlight_enable(), TAG, "backlight enable failed");
}
