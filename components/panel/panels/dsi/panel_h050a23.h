#pragma once

#include "esp_lcd_mipi.h"

/* ===== Panel: H050A23 (5.0 inch / 800x480 / MIPI DSI / GT911) ===== */

#define BSP_PANEL_NAME          "H050A23 (5.0 inch / 800x480)"

#define LCD_FREQ_MHZ            30
#define LCD_H_RES               800
#define LCD_V_RES               480
#define LCD_HSYNC               20      /* HSPW  */
#define LCD_HBP                 90      /* HBPD  */
#define LCD_HFP                 90      /* HFPD  */
#define LCD_VSYNC               8       /* VSPW  */
#define LCD_VBP                 8      /* VBPD  */
#define LCD_VFP                 20      /* VFPD  */

#define BIT_RATE_MBPS           500
#define LCD_NUM_FB              2

/* MIPI DPI input color format / controller color depth for this panel.
 * COLMOD is set by esp_lcd_mipi based on this value. */
#define PANEL_MIPI_COLOR_BITS   24   /* 16=RGB565, 18=RGB666, 24=RGB888 */

/* Touch coordinate limits follow the display geometry.
 * Select the touch controller independently in menuconfig. */
#define BSP_TOUCH_X_MAX          800
#define BSP_TOUCH_Y_MAX          480
#define BSP_TOUCH_SWAP_XY        0

/* ===== MIPI init command sequence (per-panel) =====
 * Layout: {cmd, {data...}, data_bytes, delay_ms}
 * Source: user-provided ST7703-style init sequence for H050A11 (480x854).
 * Note: 0x11 (Sleep Out) and 0x29 (Display On) are included here because the
 * generic esp_lcd_mipi driver does NOT emit them automatically.
 */
static const mipi_panel_init_cmd_t PANEL_MIPI_INIT_CMDS[] = {
    /* PAGE1 - Power Setting */
    {0xEE, (uint8_t[]) { 0x01 }, 1, 0},
    {0xEA, (uint8_t[]) { 0x07 }, 1, 0},
    {0xEB, (uint8_t[]) { 0x12 }, 1, 0},
    {0x0A, (uint8_t[]) { 0x40 }, 1, 0},   // VCOM
    {0x17, (uint8_t[]) { 0x35 }, 1, 0},   // VDDD
    {0x28, (uint8_t[]) { 0x28 }, 1, 0},   // VGH
    {0x29, (uint8_t[]) { 0x25 }, 1, 0},   // VGL
    {0x2A, (uint8_t[]) { 0x62 }, 1, 0},
    {0x2F, (uint8_t[]) { 0xF3 }, 1, 0},

    /* PAGE2 */
    {0xEE, (uint8_t[]) { 0x02 }, 1, 0},
    {0x39, (uint8_t[]) { 0xA0 }, 1, 0},   // VSPNR 5.0V

    /* GAMMA 2.2 */
    {0x00, (uint8_t[]) { 0x00 }, 1, 0},
    {0x01, (uint8_t[]) { 0x04 }, 1, 0},
    {0x02, (uint8_t[]) { 0x08 }, 1, 0},
    {0x03, (uint8_t[]) { 0x06 }, 1, 0},
    {0x04, (uint8_t[]) { 0x0C }, 1, 0},
    {0x05, (uint8_t[]) { 0x26 }, 1, 0},
    {0x06, (uint8_t[]) { 0x09 }, 1, 0},
    {0x07, (uint8_t[]) { 0x0B }, 1, 0},
    {0x08, (uint8_t[]) { 0x0C }, 1, 0},
    {0x09, (uint8_t[]) { 0x0B }, 1, 0},
    {0x0A, (uint8_t[]) { 0x0F }, 1, 0},
    {0x0B, (uint8_t[]) { 0x44 }, 1, 0},
    {0x0C, (uint8_t[]) { 0x13 }, 1, 0},
    {0x0D, (uint8_t[]) { 0x19 }, 1, 0},
    {0x0E, (uint8_t[]) { 0x28 }, 1, 0},
    {0x0F, (uint8_t[]) { 0x2D }, 1, 0},
    {0x10, (uint8_t[]) { 0x3F }, 1, 0},

    {0x20, (uint8_t[]) { 0x00 }, 1, 0},
    {0x21, (uint8_t[]) { 0x04 }, 1, 0},
    {0x22, (uint8_t[]) { 0x08 }, 1, 0},
    {0x23, (uint8_t[]) { 0x06 }, 1, 0},
    {0x24, (uint8_t[]) { 0x0C }, 1, 0},
    {0x25, (uint8_t[]) { 0x26 }, 1, 0},
    {0x26, (uint8_t[]) { 0x09 }, 1, 0},
    {0x27, (uint8_t[]) { 0x0B }, 1, 0},
    {0x28, (uint8_t[]) { 0x0C }, 1, 0},
    {0x29, (uint8_t[]) { 0x0B }, 1, 0},
    {0x2A, (uint8_t[]) { 0x0F }, 1, 0},
    {0x2B, (uint8_t[]) { 0x44 }, 1, 0},
    {0x2C, (uint8_t[]) { 0x13 }, 1, 0},
    {0x2D, (uint8_t[]) { 0x19 }, 1, 0},
    {0x2E, (uint8_t[]) { 0x28 }, 1, 0},
    {0x2F, (uint8_t[]) { 0x2D }, 1, 0},
    {0x30, (uint8_t[]) { 0x3F }, 1, 0},

    /* PAGE3 */
    {0xEE, (uint8_t[]) { 0x03 }, 1, 0},
    {0x0B, (uint8_t[]) { 0x55 }, 1, 0},
    {0x0F, (uint8_t[]) { 0xB9 }, 1, 0},

    /* PAGE4 */
    {0xEE, (uint8_t[]) { 0x04 }, 1, 0},
    {0x00, (uint8_t[]) { 0x00 }, 1, 0},
    {0x01, (uint8_t[]) { 0x00 }, 1, 0},
    {0x02, (uint8_t[]) { 0xF0 }, 1, 0},
    {0x03, (uint8_t[]) { 0x03 }, 1, 0},
    {0x04, (uint8_t[]) { 0x20 }, 1, 0},
    {0x06, (uint8_t[]) { 0x06 }, 1, 0},
    {0x07, (uint8_t[]) { 0x05 }, 1, 0},
    {0x08, (uint8_t[]) { 0x12 }, 1, 0},   // SS-TP
    {0x09, (uint8_t[]) { 0x20 }, 1, 0},   // POL
    {0x0A, (uint8_t[]) { 0x09 }, 1, 0},   // SMGIP
    {0x0B, (uint8_t[]) { 0x00 }, 1, 0},
    {0x20, (uint8_t[]) { 0x40 }, 1, 0},
    {0x2A, (uint8_t[]) { 0x00 }, 1, 0},
    {0x40, (uint8_t[]) { 0x80 }, 1, 0},
    {0x46, (uint8_t[]) { 0x10 }, 1, 0},
    {0x47, (uint8_t[]) { 0x10 }, 1, 0},
    {0x48, (uint8_t[]) { 0x0F }, 1, 0},
    {0x49, (uint8_t[]) { 0x0F }, 1, 0},

    /* PAGE5 */
    {0xEE, (uint8_t[]) { 0x05 }, 1, 0},
    {0x00, (uint8_t[]) { 0x00 }, 1, 0},
    {0x01, (uint8_t[]) { 0x04 }, 1, 0},   // STVA
    {0x02, (uint8_t[]) { 0x15 }, 1, 0},
    {0x03, (uint8_t[]) { 0x05 }, 1, 0},
    {0x10, (uint8_t[]) { 0x02 }, 1, 0},
    {0x11, (uint8_t[]) { 0x06 }, 1, 0},   // CKVA
    {0x12, (uint8_t[]) { 0x45 }, 1, 0},
    {0x13, (uint8_t[]) { 0x05 }, 1, 0},
    {0x19, (uint8_t[]) { 0xCD }, 1, 0},
    {0x1A, (uint8_t[]) { 0x73 }, 1, 0},
    {0x23, (uint8_t[]) { 0x00 }, 1, 0},
    {0x40, (uint8_t[]) { 0xEE }, 1, 0},
    {0x43, (uint8_t[]) { 0x00 }, 1, 0},
    {0x44, (uint8_t[]) { 0x01 }, 1, 0},
    {0x45, (uint8_t[]) { 0x81 }, 1, 0},
    {0x46, (uint8_t[]) { 0x06 }, 1, 0},
    {0x47, (uint8_t[]) { 0x00 }, 1, 0},

    /* PAGE6 */
    {0xEE, (uint8_t[]) { 0x06 }, 1, 0},
    {0x00, (uint8_t[]) { 0x23 }, 1, 0},
    {0x01, (uint8_t[]) { 0x01 }, 1, 0},
    {0x06, (uint8_t[]) { 0xCD }, 1, 0},
    {0x08, (uint8_t[]) { 0x67 }, 1, 0},
    {0x09, (uint8_t[]) { 0x45 }, 1, 0},
    {0x0A, (uint8_t[]) { 0x23 }, 1, 0},
    {0x0B, (uint8_t[]) { 0x01 }, 1, 0},

    /* PAGE7 - GIP LEFT 1-12 */
    {0xEE, (uint8_t[]) { 0x07 }, 1, 0},
    {0x00, (uint8_t[]) { 0x16 }, 1, 0},
    {0x01, (uint8_t[]) { 0x14 }, 1, 0},
    {0x02, (uint8_t[]) { 0x3C }, 1, 0},
    {0x03, (uint8_t[]) { 0x0C }, 1, 0},
    {0x04, (uint8_t[]) { 0x0D }, 1, 0},
    {0x05, (uint8_t[]) { 0x10 }, 1, 0},
    {0x06, (uint8_t[]) { 0x12 }, 1, 0},
    {0x07, (uint8_t[]) { 0x3F }, 1, 0},
    {0x08, (uint8_t[]) { 0x00 }, 1, 0},
    {0x09, (uint8_t[]) { 0x02 }, 1, 0},
    {0x0A, (uint8_t[]) { 0x3C }, 1, 0},
    {0x0B, (uint8_t[]) { 0x3C }, 1, 0},

    /* GIP RIGHT 1-12 */
    {0x20, (uint8_t[]) { 0x17 }, 1, 0},
    {0x21, (uint8_t[]) { 0x15 }, 1, 0},
    {0x22, (uint8_t[]) { 0x3C }, 1, 0},
    {0x23, (uint8_t[]) { 0x0C }, 1, 0},
    {0x24, (uint8_t[]) { 0x0D }, 1, 0},
    {0x25, (uint8_t[]) { 0x11 }, 1, 0},
    {0x26, (uint8_t[]) { 0x13 }, 1, 0},
    {0x27, (uint8_t[]) { 0x3F }, 1, 0},
    {0x28, (uint8_t[]) { 0x01 }, 1, 0},
    {0x29, (uint8_t[]) { 0x03 }, 1, 0},
    {0x2A, (uint8_t[]) { 0x3C }, 1, 0},
    {0x2B, (uint8_t[]) { 0x3C }, 1, 0},

    /* PAGE8 */
    {0xEE, (uint8_t[]) { 0x08 }, 1, 0},
    {0x10, (uint8_t[]) { 0x02 }, 1, 0}, // 2 Lane, pending confirmation
    {0x11, (uint8_t[]) { 0x83 }, 1, 0},
    {0x12, (uint8_t[]) { 0xDA }, 1, 0},
    {0x13, (uint8_t[]) { 0x1C }, 1, 0},
    {0x18, (uint8_t[]) { 0x00 }, 1, 0},

    /* PAGE15 */
    {0xEE, (uint8_t[]) { 0x0F }, 1, 0},
    {0x00, (uint8_t[]) { 0x01 }, 1, 0},
    {0x01, (uint8_t[]) { 0x10 }, 1, 0},

    {0xEA, (uint8_t[]) { 0x00 }, 1, 0},
    {0xEB, (uint8_t[]) { 0x00 }, 1, 0},

    /* PAGE0 */
    {0xEE, (uint8_t[]) { 0x00 }, 1, 0},
    {0x36, (uint8_t[]) { 0x00 }, 1, 0},

    {0x11, (uint8_t[]) { 0x00 }, 0, 120}, // Sleep Out
    {0x29, (uint8_t[]) { 0x00 }, 0, 120}, // Display On
};
#define PANEL_MIPI_INIT_CMDS_SIZE    (sizeof(PANEL_MIPI_INIT_CMDS) / sizeof(mipi_panel_init_cmd_t))
