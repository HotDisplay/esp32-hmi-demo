#include "display.h"
#include "esp_check.h"
#include "esp_err.h"
#include "esp_log.h"

#include "esp_ldo_regulator.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_mipi_dsi.h"

#include "bsp.h"
#include "panel.h"

#include "esp_lcd_mipi.h"

static const char *TAG = "DISPLAY_MIPI";

esp_err_t display_init_mipi(esp_lcd_panel_handle_t *out_panel) {
    ESP_RETURN_ON_FALSE(out_panel != NULL, ESP_ERR_INVALID_ARG, TAG, "missing output handle");
    *out_panel = NULL;
    esp_err_t ret;

    // Turn on the power for MIPI DSI PHY, so it can go from "No Power" state to "Shutdown" state
    esp_ldo_channel_handle_t ldo_mipi_phy = NULL;

    esp_ldo_channel_config_t ldo_mipi_phy_config = {
        .chan_id = 3,
        .voltage_mv = 2500,
    };
    ESP_RETURN_ON_ERROR(esp_ldo_acquire_channel(&ldo_mipi_phy_config, &ldo_mipi_phy), TAG, "acquire DSI PHY LDO");
    ESP_LOGI(TAG, "MIPI DSI PHY Powered on");

    // create MIPI DSI bus
    esp_lcd_dsi_bus_handle_t dsi_bus_handle;
    esp_lcd_dsi_bus_config_t dsi_bus_config = {
        .bus_id = 0,
        .num_data_lanes = 2,
        .lane_bit_rate_mbps = BIT_RATE_MBPS,
    };

    ESP_GOTO_ON_ERROR(esp_lcd_new_dsi_bus(&dsi_bus_config, &dsi_bus_handle), release_ldo, TAG, "create DSI bus");

    esp_lcd_panel_io_handle_t dsi_io_handle;
    esp_lcd_dbi_io_config_t dsi_io_config = {
        .virtual_channel = 0,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };

    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_io_dbi(dsi_bus_handle, &dsi_io_config, &dsi_io_handle),
                      delete_bus, TAG, "create DBI IO");

    esp_lcd_dpi_panel_config_t dpi_config = {
        .num_fbs = LCD_NUM_FB,
        .virtual_channel = 0,
        .dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT,
        .dpi_clock_freq_mhz = LCD_FREQ_MHZ,
#if PANEL_MIPI_COLOR_BITS == 16
        .in_color_format = LCD_COLOR_FMT_RGB565,
#elif PANEL_MIPI_COLOR_BITS == 18
        .in_color_format = LCD_COLOR_FMT_RGB666,
#else
        .in_color_format = LCD_COLOR_FMT_RGB888,
#endif
        .video_timing = {
            .h_size = LCD_H_RES,
            .v_size = LCD_V_RES,
            .hsync_back_porch = LCD_HBP,
            .hsync_pulse_width = LCD_HSYNC,
            .hsync_front_porch = LCD_HFP,
            .vsync_back_porch = LCD_VBP,
            .vsync_pulse_width = LCD_VSYNC,
            .vsync_front_porch = LCD_VFP,
        },
    };

    mipi_panel_vendor_config_t vendor_config = {
        .init_cmds = PANEL_MIPI_INIT_CMDS,
        .init_cmds_size = PANEL_MIPI_INIT_CMDS_SIZE,
        .mipi_config = {
            .dsi_bus = dsi_bus_handle,
            .dpi_config = &dpi_config,
        },
    };
    esp_lcd_panel_dev_config_t lcd_dev_config = {
        .reset_gpio_num = -1,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = PANEL_MIPI_COLOR_BITS,
        .vendor_config = &vendor_config,
    };
    // Panel RST/SLEEP are routed through the board IO expander; BSP owns that
    // hardware, so power-on + reset happen here via the BSP API (not the generic driver).
    esp_lcd_panel_handle_t panel = NULL;
    ESP_GOTO_ON_ERROR(esp_lcd_new_panel_mipi(dsi_io_handle, &lcd_dev_config, &panel),
                      delete_io, TAG, "create MIPI panel");
    ESP_GOTO_ON_ERROR(bsp_display_enable(1), delete_panel, TAG, "display enable");
    ESP_GOTO_ON_ERROR(bsp_display_reset(), delete_panel, TAG, "display reset");
    ESP_GOTO_ON_ERROR(esp_lcd_panel_init(panel), delete_panel, TAG, "MIPI panel init");

    ESP_LOGI(TAG, "MIPI panel ready");
    *out_panel = panel;
    return ESP_OK;

delete_panel:
    ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_display_enable(false));
    if (esp_lcd_panel_del(panel) != ESP_OK) {
        ESP_LOGE(TAG, "MIPI panel cleanup failed, keeping DBI, DSI bus and PHY power");
        return ret;
    }
delete_io:
    if (esp_lcd_panel_io_del(dsi_io_handle) != ESP_OK) {
        ESP_LOGE(TAG, "DBI IO cleanup failed, keeping DSI bus and PHY power");
        return ret;
    }
delete_bus:
    if (esp_lcd_del_dsi_bus(dsi_bus_handle) != ESP_OK) {
        ESP_LOGE(TAG, "DSI bus cleanup failed, keeping PHY power");
        return ret;
    }
release_ldo:
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_ldo_release_channel(ldo_mipi_phy));
    return ret;
}
