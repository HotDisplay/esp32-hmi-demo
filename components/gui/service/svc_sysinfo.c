/**
 * @file svc_sysinfo.c
 * @brief 从 BSP 和 ESP-IDF 读取设备、固件及运行资源信息。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-12-10
 */
#include "svc_sysinfo.h"

#include <stdio.h>
#include <string.h>

#include "bsp.h"
#include "panel_info.h"
#include "esp_app_desc.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "sdkconfig.h"

#define INTERNAL_HEAP_CAPS (MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL)
#define PSRAM_HEAP_CAPS    (MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM)

static void format_build_time(sysinfo_t *out, const esp_app_desc_t *app)
{
    /* 固件描述符使用编译器的英文月份，缺省时日期和时间均为空。 */
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    if (strlen(app->date) != 11 || strlen(app->time) < 5) return;
    for (unsigned i = 0; i < 12; ++i) {
        if (strncmp(app->date, months + 3 * i, 3) == 0) {
            snprintf(out->build_time, sizeof(out->build_time), "%.4s-%02u-%c%c %.5s",
                     app->date + 7, i + 1, app->date[4] == ' ' ? '0' : app->date[4],
                     app->date[5], app->time);
            return;
        }
    }
}

void svc_sysinfo_get(sysinfo_t *out)
{
    const esp_app_desc_t *app = esp_app_get_description();
    esp_chip_info_t chip;
    esp_chip_info(&chip);
    *out = (sysinfo_t){
        .board = bsp_board_name(),
#if CONFIG_IDF_TARGET_ESP32P4
        .chip = "ESP32-P4",
#elif CONFIG_IDF_TARGET_ESP32S3
        .chip = "ESP32-S3",
#else
        .chip = CONFIG_IDF_TARGET,
#endif
#if CONFIG_DISPLAY_INTERFACE_RGB
        .output = "RGB565",
#elif CONFIG_DISPLAY_INTERFACE_MIPI
        .output = "MIPI DSI",
#endif
#if !BSP_HAS_TOUCH_I2C
        .touch = "Unsupported",
#elif !CONFIG_DISPLAY_USE_TOUCHPAD
        .touch = "Disabled",
#elif CONFIG_BSP_TOUCH_GT911
        .touch = "GT911",
#elif CONFIG_BSP_TOUCH_AXS15260D
        .touch = "AXS15260D",
#elif CONFIG_BSP_TOUCH_ST7123
        .touch = "ST7123",
#else
        .touch = "Unconfigured",
#endif
        .idf_ver = app->idf_ver,
        .fw_ver = app->version,
        .width = panel_get_width(),
        .height = panel_get_height(),
        .cpu_cores = chip.cores,
        .cpu_mhz = esp_rom_get_cpu_ticks_per_us(),
        .internal_heap_size = heap_caps_get_total_size(INTERNAL_HEAP_CAPS),
        .psram_heap_size = heap_caps_get_total_size(PSRAM_HEAP_CAPS),
    };
    const char *panel = panel_get_name();
    snprintf(out->panel, sizeof(out->panel), "%.*s", (int)strcspn(panel, " "), panel);
    format_build_time(out, app);
    if (esp_flash_get_size(NULL, &out->flash_size) != ESP_OK) out->flash_size = 0;
}

void svc_sysinfo_read_runtime(sysinfo_runtime_t *out)
{
    *out = (sysinfo_runtime_t){
        .internal_heap_free = heap_caps_get_free_size(INTERNAL_HEAP_CAPS),
        .psram_heap_free = heap_caps_get_free_size(PSRAM_HEAP_CAPS),
        .uptime_s = (uint64_t)esp_timer_get_time() / 1000000,
    };
}
