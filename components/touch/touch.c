/**
 * @file touch.c
 * @brief Initialize the selected I2C touch controller and its board interface.
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-11-28
 */
#include "touch.h"

#include "bsp.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/gpio.h"
#include "driver/i2c_master.h"

#include "esp_err.h"
#include "esp_check.h"
#include "esp_log.h"

/* Controller creation follows the independent Touch Selection setting. */
#if defined(CONFIG_BSP_TOUCH_GT911)
#include "esp_lcd_touch_gt911.h"
#elif defined(CONFIG_BSP_TOUCH_AXS15260D)
#include "esp_lcd_touch_axs15260d.h"
#elif defined(CONFIG_BSP_TOUCH_ST7123)
#include "esp_lcd_touch_st7123.h"
#endif

static const char *TAG = "TOUCH";

#if defined(CONFIG_DISPLAY_USE_TOUCHPAD) && \
    (defined(CONFIG_BSP_TOUCH_GT911) || defined(CONFIG_BSP_TOUCH_AXS15260D) || defined(CONFIG_BSP_TOUCH_ST7123))
static esp_lcd_touch_handle_t s_touch_handle = NULL;
#endif

/* ===== Per-chip reset sequences =====================================
 * Each controller latches its I2C address differently, so the sequences are
 * kept completely separate: editing one can never affect the other.
 * The BSP only provides the pin primitives (GPIO or IO expander).         */

#if defined(CONFIG_BSP_TOUCH_GT911)

/**
 * GT911 selects its I2C address by sampling the INT pin while reset is
 * released (0x5D or 0x14 depending on the datasheet option). If INT is left
 * floating or at the wrong level at that instant, the chip comes up on the
 * other address and every transfer NACKs — which is exactly the "wrong
 * address" symptom this separation prevents.
 */
static esp_err_t touch_reset_gt911(void)
{
    /* INT is driven low first: that is the address-select strapping level.
     *
     * NOTE: the delays below are carried over verbatim from the original
     * board-verified sequence. They were tuned on real hardware — do NOT
     * shorten them to "textbook" values, the latch window is what keeps
     * GT911 from coming up on the wrong I2C address. */
    ESP_RETURN_ON_ERROR(bsp_touch_set_int(0), TAG, "gt911: int low");

    ESP_RETURN_ON_ERROR(bsp_touch_set_reset(1), TAG, "gt911: assert rst");
    vTaskDelay(pdMS_TO_TICKS(10));
    ESP_RETURN_ON_ERROR(bsp_touch_set_reset(0), TAG, "gt911: release rst");

    /* Address is latched while INT is held low: do not touch INT in here. */
    vTaskDelay(pdMS_TO_TICKS(200));

    /* hand INT back to input so the driver can use it as an IRQ line */
    ESP_RETURN_ON_ERROR(bsp_touch_release_int(), TAG, "gt911: release int");
    return ESP_OK;
}
#endif /* CONFIG_BSP_TOUCH_GT911 */

#if defined(CONFIG_BSP_TOUCH_AXS15260D)

/**
 * AXS15260D uses a fixed I2C address, so only a clean reset pulse plus enough
 * time for internal initialization is required. Deliberately kept apart from
 * the GT911 sequence above.
 */
static esp_err_t touch_reset_axs15260d(void)
{
    ESP_RETURN_ON_ERROR(bsp_touch_set_reset(1), TAG, "axs: assert rst");
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_RETURN_ON_ERROR(bsp_touch_set_reset(0), TAG, "axs: release rst");

    /* wait for internal init before the first I2C transfer */
    vTaskDelay(pdMS_TO_TICKS(200));
    return ESP_OK;
}
#endif /* CONFIG_BSP_TOUCH_AXS15260D */

#if defined(CONFIG_BSP_TOUCH_ST7123)
/**
 * @brief Reset ST7123 on TP_RESX and check when it responds on I2C.
 *
 * Timing follows sections 5.1 and 5.4 of the Sitronix interface protocol
 * V01.11. Two extra ticks cover millisecond rounding and the partial first tick.
 */
static esp_err_t touch_reset_st7123(i2c_master_bus_handle_t bus, uint16_t address)
{
    const int probe_timeout_ms = 20;
    esp_err_t probe_err = i2c_master_probe(bus, address, probe_timeout_ms);
    ESP_LOGI(TAG, "ST7123 0x%02X before TP_RST: %s", (unsigned)address, esp_err_to_name(probe_err));

    ESP_RETURN_ON_ERROR(bsp_touch_set_reset(0), TAG, "st7123: release rst");
    vTaskDelay(pdMS_TO_TICKS(10) + 2);  /* IOVCC on to TP_RESX assertion */
    ESP_RETURN_ON_ERROR(bsp_touch_set_reset(1), TAG, "st7123: assert rst");
    vTaskDelay(pdMS_TO_TICKS(2) + 2);   /* TP_RESX low pulse */
    ESP_RETURN_ON_ERROR(bsp_touch_set_reset(0), TAG, "st7123: release rst");

    const TickType_t released_at = xTaskGetTickCount();
    const unsigned probe_times_ms[] = { 20, 50, 100, 200 };
    for (size_t i = 0; i < sizeof(probe_times_ms) / sizeof(probe_times_ms[0]); ++i) {
        TickType_t deadline = released_at;
        xTaskDelayUntil(&deadline, pdMS_TO_TICKS(probe_times_ms[i]) + 2);
        const unsigned long elapsed_ms = pdTICKS_TO_MS(xTaskGetTickCount() - released_at);
        probe_err = i2c_master_probe(bus, address, probe_timeout_ms);
        ESP_LOGI(TAG, "ST7123 0x%02X after TP_RST +%lu ms: %s",
                 (unsigned)address, elapsed_ms, esp_err_to_name(probe_err));
        if (probe_err == ESP_OK) {
            break;
        }
    }
    return ESP_OK;
}
#endif /* CONFIG_BSP_TOUCH_ST7123 */

/* ==================================================================== */

esp_err_t touch_init(esp_lcd_touch_handle_t *out_touch)
{
    if (out_touch != NULL) {
        *out_touch = NULL;
    }

#if !defined(CONFIG_DISPLAY_USE_TOUCHPAD)
    ESP_LOGI(TAG, "Touchpad disabled by menuconfig");
    return ESP_OK;

#elif !defined(CONFIG_BSP_TOUCH_GT911) && !defined(CONFIG_BSP_TOUCH_AXS15260D) && !defined(CONFIG_BSP_TOUCH_ST7123)
    ESP_LOGW(TAG, "No touch driver selected");
    return ESP_OK;

#else
    i2c_master_bus_handle_t i2c_bus = NULL;
    esp_lcd_panel_io_handle_t io_handle = NULL;

    i2c_master_bus_config_t i2c_cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .sda_io_num = BSP_I2C0_SDA,
        .scl_io_num = BSP_I2C0_SCL,
        .i2c_port = I2C_NUM_0,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = false,
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&i2c_cfg, &i2c_bus), TAG, "i2c bus failed");

    /* IO config and driver data must always come from the SAME chip, otherwise
     * they get mismatched when the touch selection changes. */
#if defined(CONFIG_BSP_TOUCH_GT911)
    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG();
    esp_lcd_touch_io_gt911_config_t tp_drv_cfg = { 0 };
#elif defined(CONFIG_BSP_TOUCH_AXS15260D)
    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_AXS15260D_CONFIG();
    esp_lcd_touch_io_axs15260d_config_t tp_drv_cfg = { 0 };
#else
    esp_lcd_panel_io_i2c_config_t io_cfg = ESP_LCD_TOUCH_IO_I2C_ST7123_CONFIG();
#endif

#if !defined(CONFIG_BSP_TOUCH_ST7123)
    io_cfg.scl_speed_hz = 400000;
    tp_drv_cfg.dev_addr = io_cfg.dev_addr;
#endif

    esp_lcd_touch_config_t touch_cfg = {
        .x_max = BSP_TOUCH_X_MAX,
        .y_max = BSP_TOUCH_Y_MAX,
        .int_gpio_num = BSP_CTP_INT,
        .levels = {
            .reset = 0,
            .interrupt = 0,
        },
        .flags = {
            .swap_xy = BSP_TOUCH_SWAP_XY,
        },
#if !defined(CONFIG_BSP_TOUCH_ST7123)
        .driver_data = &tp_drv_cfg,
#endif
    };

    /* Run the reset sequence that belongs to the selected chip. When it
     * succeeds the chip is already out of reset, so the driver must not reset
     * it again — otherwise the address strapping is repeated under different
     * INT conditions and may latch the wrong address. */
#if defined(CONFIG_BSP_TOUCH_GT911)
    esp_err_t rst_err = touch_reset_gt911();
#elif defined(CONFIG_BSP_TOUCH_AXS15260D)
    esp_err_t rst_err = touch_reset_axs15260d();
#else
    esp_err_t rst_err = touch_reset_st7123(i2c_bus, io_cfg.dev_addr);
#endif

    if (rst_err == ESP_OK) {
        /* The BSP has completed reset, including on boards with an expander. */
        touch_cfg.rst_gpio_num = GPIO_NUM_NC;
#if defined(CONFIG_BSP_TOUCH_ST7123)
    } else {
        return ESP_OK;
#elif defined(BSP_CTP_RST)
    } else {
        /* No usable reset pin on this board: let the driver drive it directly */
        ESP_LOGW(TAG, "board reset unavailable (%s), driver drives BSP_CTP_RST",
                 esp_err_to_name(rst_err));
        touch_cfg.rst_gpio_num = BSP_CTP_RST;
#endif
    }

    ESP_RETURN_ON_ERROR(esp_lcd_new_panel_io_i2c(i2c_bus, &io_cfg, &io_handle), TAG, "create panel io failed");

    /* A touch failure must not abort the whole boot: the display stays usable,
     * s_touch_handle remains NULL and callers run display-only. */
#if defined(CONFIG_BSP_TOUCH_GT911)
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_touch_new_i2c_gt911(io_handle, &touch_cfg, &s_touch_handle));
#elif defined(CONFIG_BSP_TOUCH_AXS15260D)
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_touch_new_i2c_axs15260d(io_handle, &touch_cfg, &s_touch_handle));
#else
    esp_err_t err = esp_lcd_touch_new_i2c_st7123(io_handle, &touch_cfg, &s_touch_handle);
    if (err != ESP_OK) {
        esp_err_t probe_err = i2c_master_probe(i2c_bus, io_cfg.dev_addr, 50);
        ESP_LOGW(TAG, "ST7123 init failed: %s, probe 0x%02X: %s (SDA=%d SCL=%d)",
                 esp_err_to_name(err), (unsigned)io_cfg.dev_addr, esp_err_to_name(probe_err),
                 BSP_I2C0_SDA, BSP_I2C0_SCL);
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_lcd_panel_io_del(io_handle));
        return ESP_OK;
    }
#endif

    if (out_touch != NULL) {
        *out_touch = s_touch_handle;
    }
    return ESP_OK;
#endif
}
