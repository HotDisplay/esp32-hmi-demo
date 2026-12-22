/**
 * @file display_test.c
 * @brief 实现上电原生显示测试的画面绘制、双缓冲刷新和背光控制。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-10-20
 */
#include "sdkconfig.h"

#if CONFIG_DISPLAY_TEST_DEMO
#include <stdint.h>
#include <string.h>
#include "display_test.h"
#include "display_test_resource.h"
#include "display_format.h"
#include "bsp.h"
#include "panel.h"
#include "esp_attr.h"
#include "esp_check.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#if CONFIG_DISPLAY_INTERFACE_RGB
#include "esp_lcd_panel_rgb.h"
#else
#include "esp_lcd_mipi_dsi.h"
#endif

static const char *TAG = "LCD_TEST";

_Static_assert(LCD_NUM_FB == DISPLAY_FRAMEBUFFER_COUNT, "LCD test requires two frame buffers");

/**
 * @brief 在显示驱动的中断回调中通知测试任务。
 *
 * RGB 路径使用帧缓冲完成事件，MIPI DPI 路径使用刷新完成事件。
 *
 * @param[in] panel 触发事件的面板句柄。
 * @param[in] event 驱动提供的完成事件数据。
 * @param[in] ctx 注册回调时传入的帧完成计数信号量。
 * @return 唤醒了更高优先级的任务时返回 true。
 */
#if CONFIG_DISPLAY_INTERFACE_RGB
static bool IRAM_ATTR frame_done(esp_lcd_panel_handle_t panel,
                                const esp_lcd_rgb_panel_event_data_t *event, void *ctx)
#else
static bool IRAM_ATTR frame_done(esp_lcd_panel_handle_t panel,
                                esp_lcd_dpi_panel_event_data_t *event, void *ctx)
#endif
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR((SemaphoreHandle_t)ctx, &woken);
    return woken == pdTRUE;
}

/**
 * @brief 提交一帧并等待上一帧缓冲可复用。
 *
 * 提交后清空已积存的通知，再等待两次完成事件，覆盖缓冲切换及
 * DMA 或中转缓冲对上一帧的剩余读取。
 *
 * @param[in] panel 已初始化的显示面板。
 * @param[in] fb 已填充完整测试画面的驱动帧缓冲。
 * @param[in] done 帧完成计数信号量。
 * @return 成功时返回 ESP_OK，提交失败或等待超时时返回相应的错误码。
 */
static esp_err_t present(esp_lcd_panel_handle_t panel, void *fb, SemaphoreHandle_t done)
{
    ESP_RETURN_ON_ERROR(esp_lcd_panel_draw_bitmap(panel, 0, 0, LCD_H_RES, LCD_V_RES, fb),
                        TAG, "submit frame");
    while (xSemaphoreTake(done, 0) == pdTRUE) {}
    for (int i = 0; i < 2; i++) {
        ESP_RETURN_ON_FALSE(xSemaphoreTake(done, pdMS_TO_TICKS(1000)) == pdTRUE,
                            ESP_ERR_TIMEOUT, TAG, "frame refresh timeout");
    }
    return ESP_OK;
}

/**
 * @brief 按显示接口的像素格式填充整帧测试图样。
 *
 * RGB 并口帧缓冲使用 RGB565，MIPI DPI 帧缓冲按 B、G、R 字节顺序存放
 * RGB888 像素。灰阶和彩条在屏宽不小于屏高时使用竖条，其余情况使用横条。
 *
 * @param[out] fb 当前可写的整屏帧缓冲。
 * @param[in] pattern 纯色、灰阶、彩条或棋盘格的图样编号。
 */
static void fill_pattern(void *fb, unsigned pattern)
{
    unsigned count = pattern == DISPLAY_TEST_GRAYSCALE ? 16 :
                     pattern == DISPLAY_TEST_COLOR_BARS ? DISPLAY_TEST_COLOR_BAR_COUNT :
                     pattern == DISPLAY_TEST_CHECKERBOARD ? 2 : 1;
    uint32_t colors[16];
    for (unsigned i = 0; i < count; i++) colors[i] = display_test_pattern_color(pattern, i);
    for (unsigned y = 0; y < LCD_V_RES; y++) {
#if DISPLAY_RGB565
        uint16_t *row = (uint16_t *)fb + y * LCD_H_RES;
#else
        uint8_t *row = (uint8_t *)fb + y * LCD_H_RES * DISPLAY_PIXEL_BYTES;
#endif
        for (unsigned x = 0; x < LCD_H_RES; x++) {
            unsigned level = pattern == DISPLAY_TEST_CHECKERBOARD ?
                (x / DISPLAY_TEST_CHECKER_SIZE + y / DISPLAY_TEST_CHECKER_SIZE) & 1 :
                LCD_H_RES >= LCD_V_RES ? x * count / LCD_H_RES : y * count / LCD_V_RES;
            uint32_t color = colors[level];
            uint8_t r = color >> 16;
            uint8_t g = color >> 8;
            uint8_t b = color;
#if DISPLAY_RGB565
            row[x] = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
#else
            *row++ = b;
            *row++ = g;
            *row++ = r;
#endif
        }
    }
}

esp_err_t display_test_run(esp_lcd_panel_handle_t panel)
{
    void *fb[DISPLAY_FRAMEBUFFER_COUNT] = {NULL, NULL};
    SemaphoreHandle_t done = xSemaphoreCreateCounting(2, 0);
    ESP_RETURN_ON_FALSE(done, ESP_ERR_NO_MEM, TAG, "frame semaphore");

    esp_err_t err;
#if CONFIG_DISPLAY_INTERFACE_RGB
    err = esp_lcd_rgb_panel_get_frame_buffer(panel, DISPLAY_FRAMEBUFFER_COUNT, &fb[0], &fb[1]);
    const esp_lcd_rgb_panel_event_callbacks_t callbacks = {.on_frame_buf_complete = frame_done};
    if (err == ESP_OK) {
        err = esp_lcd_rgb_panel_register_event_callbacks(panel, &callbacks, done);
    }
#else
    err = esp_lcd_dpi_panel_get_frame_buffer(panel, DISPLAY_FRAMEBUFFER_COUNT, &fb[0], &fb[1]);
    const esp_lcd_dpi_panel_event_callbacks_t callbacks = {.on_refresh_done = frame_done};
    if (err == ESP_OK) {
        err = esp_lcd_dpi_panel_register_event_callbacks(panel, &callbacks, done);
    }
#endif
    if (err != ESP_OK) {
        vSemaphoreDelete(done);
        return err;
    }

    display_test_image_t image;
    display_test_image_open(&image);
    unsigned next_fb = 1; /* 驱动初始扫描 fb[0]，先绘制另一块缓冲。 */
    bool backlight_on = false;
    while (true) {
        for (unsigned stage = 0; stage < (image.pixels ? DISPLAY_TEST_PATTERN_COUNT : DISPLAY_TEST_IMAGE); stage++) {
            ESP_LOGI(TAG, "%s (%dx%d)", display_test_pattern_names[stage], LCD_H_RES, LCD_V_RES);
            if (stage == DISPLAY_TEST_IMAGE) {
                memcpy(fb[next_fb], image.pixels, DISPLAY_FRAME_BYTES(LCD_H_RES, LCD_V_RES));
            } else {
                fill_pattern(fb[next_fb], stage);
            }
            err = present(panel, fb[next_fb], done);
            if (err == ESP_OK && !backlight_on) {
                err = bsp_backlight_enable();
                backlight_on = err == ESP_OK;
            }
            if (err != ESP_OK) {
                display_test_image_close(&image);
                /* 驱动仍可能调用刷新回调，保留其信号量上下文。 */
                return err;
            }
            next_fb ^= 1;
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}

#endif
