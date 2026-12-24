#include <stdio.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"

#include "esp_err.h"
#include "esp_check.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_lvgl_port.h"

#include "app_hmi_demo.h"
#include "bsp.h"
#include "panel_info.h"
#include "display.h"
#include "display_test.h"
#include "touch.h"
#include "lv_init.h"
#include "svc_wifi.h"
#include "ethernet_init.h"
#include "sdcard.h"

static const char *TAG = "Main";

static esp_err_t init_nvs(void) {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS recovery after %s", esp_err_to_name(err));
        ESP_RETURN_ON_ERROR(nvs_flash_erase(), TAG, "NVS recovery erase failed");
        err = nvs_flash_init();
    }
    return err;
}

void app_main(void) {
    /* NVS and the shared network setup remain prerequisites for application startup. */
    ESP_RETURN_VOID_ON_ERROR(init_nvs(), TAG, "NVS initialization failed, startup stopped");
    /* Wi-Fi and Ethernet share the TCP/IP stack and default event loop. */
    ESP_RETURN_VOID_ON_ERROR(esp_netif_init(), TAG, "network stack initialization failed");
    ESP_RETURN_VOID_ON_ERROR(esp_event_loop_create_default(), TAG, "default event loop creation failed");

    ESP_LOGI(TAG, "Board: %s", bsp_board_name());
    ESP_LOGI(TAG, "Panel: %s", panel_get_name());
    ESP_LOGI(TAG, "Screen: %dx%d", panel_get_width(), panel_get_height());

    esp_lcd_panel_handle_t panel = NULL;
    esp_lcd_touch_handle_t touch = NULL;

    /* Board resources: IO expander + backlight PWM (backlight stays off).
     * Must run first — the touch reset line may live on the IO expander. */
    ESP_RETURN_VOID_ON_ERROR(bsp_init(), TAG, "BSP initialization failed, display stopped");

    /* Initialize display interface (RGB / MIPI, dispatched by menuconfig) */
    ESP_RETURN_VOID_ON_ERROR(display_init(&panel), TAG, "display initialization failed");

#if CONFIG_DISPLAY_TEST_DEMO
    ESP_RETURN_VOID_ON_ERROR(display_test_run(panel), TAG, "native display test failed");
    return;
#endif

    /* Touch controller is selected independently in menuconfig. */
    esp_err_t err = touch_init(&touch);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Continuing without touch: %s", esp_err_to_name(err));
    }

    /* Initialize Slot 0 before the Wi-Fi worker opens C6 SDIO on Slot 1. */
    err = sdcard_init();
    if (err != ESP_OK && err != ESP_ERR_NOT_SUPPORTED) {
        ESP_LOGW(TAG, "Continuing without SD card: %s", esp_err_to_name(err));
    }

    ESP_RETURN_VOID_ON_ERROR(lvgl_init(panel, touch), TAG, "LVGL initialization failed, backlight stays off");

    /* Callbacks may already be active. Leave the port alive on lock failure. */
    ESP_RETURN_VOID_ON_ERROR(lvgl_port_lock(0) ? ESP_OK : ESP_ERR_TIMEOUT, TAG, "HMI lock failed, backlight stays off");
    app_hmi_demo();
    lvgl_port_unlock();

    /* The UI has been created. This does not wait for a refresh-complete event. */
    ESP_RETURN_VOID_ON_ERROR(bsp_backlight_enable(), TAG, "HMI backlight could not be enabled");

    /* Unsupported or disabled Ethernet is optional, just like SD storage. */
    err = ethernet_init();
    if (err != ESP_OK && err != ESP_ERR_NOT_SUPPORTED) {
        ESP_LOGW(TAG, "Continuing without Ethernet: %s", esp_err_to_name(err));
    }
}
