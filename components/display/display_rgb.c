#include "display.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_check.h"

/* BSP board + panel macros come via bsp.h chain */
#include "bsp.h"
#include "panel.h"

static const char *TAG = "DISPLAY_RGB";

#if CONFIG_GUI_CSI_CAMERA_RGB_DIRECT_DMA
#define RGB_BOUNCE_LINES 0
#elif CONFIG_GUI_CSI_CAMERA
#define RGB_BOUNCE_LINES 20
#else
#define RGB_BOUNCE_LINES 10
#endif

esp_err_t display_init_rgb(esp_lcd_panel_handle_t *out_panel) {
    ESP_RETURN_ON_FALSE(out_panel != NULL, ESP_ERR_INVALID_ARG, TAG, "missing output handle");
    *out_panel = NULL;
    ESP_LOGI(TAG, "Init RGB panel: %dx%d PCLK=%lu Hz", LCD_H_RES, LCD_V_RES, LCD_PIXEL_CLOCK_HZ);

    esp_lcd_rgb_panel_config_t cfg = {
        .data_width = RGB_LCD_DATA_BITS,
        .dma_burst_size = 64,
        .num_fbs = LCD_NUM_FB,
        .bounce_buffer_size_px = RGB_BOUNCE_LINES * LCD_H_RES, // Allow margin for CSI/PPA memory traffic
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .disp_gpio_num = -1, // DISP/EN is driven by the BSP (expander on some boards)
        .pclk_gpio_num = BSP_LCD_PCLK,
        .vsync_gpio_num = BSP_LCD_VSYNC,
        .hsync_gpio_num = BSP_LCD_HSYNC,
        .de_gpio_num = BSP_LCD_DE,
        .data_gpio_nums = {
            BSP_LCD_D0,  BSP_LCD_D1,  BSP_LCD_D2,  BSP_LCD_D3,
            BSP_LCD_D4,  BSP_LCD_D5,  BSP_LCD_D6,  BSP_LCD_D7,
            BSP_LCD_D8,  BSP_LCD_D9,  BSP_LCD_D10, BSP_LCD_D11,
            BSP_LCD_D12, BSP_LCD_D13, BSP_LCD_D14, BSP_LCD_D15,
#if RGB_LCD_DATA_BITS > 16
            BSP_LCD_D16, BSP_LCD_D17, BSP_LCD_D18, BSP_LCD_D19,
            BSP_LCD_D20, BSP_LCD_D21, BSP_LCD_D22, BSP_LCD_D23,
#endif
        },
        .timings = {
            .pclk_hz = LCD_PIXEL_CLOCK_HZ,
            .h_res = LCD_H_RES,
            .v_res = LCD_V_RES,
            .hsync_back_porch = LCD_HBP,
            .hsync_front_porch = LCD_HFP,
            .hsync_pulse_width = LCD_HSYNC,
            .vsync_back_porch = LCD_VBP,
            .vsync_front_porch = LCD_VFP,
            .vsync_pulse_width = LCD_VSYNC,
            .flags = {.pclk_active_neg = LCD_PCLK_ACTIVE_NEG },
        },
        .flags.fb_in_psram = true,
    };

    esp_lcd_panel_handle_t panel = NULL;
    esp_err_t ret;
    ESP_RETURN_ON_ERROR(esp_lcd_new_rgb_panel(&cfg, &panel), TAG, "new rgb panel");

    /* Panel RST / EN may live on the IO expander (e.g. ESP32P4-DEMO-A02); let
     * the BSP handle them so this component stays board-agnostic. On boards
     * without such wiring these are no-ops and the panel driver resets itself. */
    ESP_GOTO_ON_ERROR(bsp_display_enable(true), err, TAG, "display enable");
    ESP_GOTO_ON_ERROR(bsp_display_reset(), err, TAG, "display reset");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_init(panel), err, TAG, "panel init");

    ESP_LOGI(TAG, "RGB panel ready: %s, bounce lines=%d",
             RGB_BOUNCE_LINES ? "bounce buffer" : "direct DMA", RGB_BOUNCE_LINES);
    *out_panel = panel;
    return ESP_OK;

err:
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_del(panel));
    ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_display_enable(false));
    return ret;
}
