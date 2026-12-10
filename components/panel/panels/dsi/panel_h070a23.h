/**
 * @file panel_h070a23.h
 * @brief H070A23 7.0 英寸 1024×600 MIPI DSI 面板的屏参及初始化序列。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @copyright Copyright (c) 2024-2026, ArtInChip Technology Co., Ltd
 * @author Lee
 * @date 2026-11-27
 *
 * SPDX-License-Identifier: Apache-2.0
 * 初始化序列移植自 ArtInChip H070A23 驱动，按 ESP32-P4 的两条数据通道调整。
 */
#pragma once

#include <stddef.h>

#include "esp_lcd_mipi.h"

#define BSP_PANEL_NAME          "H070A23 (7.0 inch / 1024x600)"

#define LCD_FREQ_MHZ            40
#define LCD_H_RES               1024
#define LCD_V_RES               600
#define LCD_HSYNC               24
#define LCD_HBP                 136
#define LCD_HFP                 160
#define LCD_VSYNC               2
#define LCD_VBP                 21
#define LCD_VFP                 12

/* ESP32-P4: 2 data lanes at 750 Mbps per lane for initial board testing. */
#define BIT_RATE_MBPS           750
#define LCD_NUM_FB              2
#define PANEL_MIPI_COLOR_BITS   24

/* Touch controller selection is independent of the panel. */
#define BSP_TOUCH_X_MAX         LCD_H_RES
#define BSP_TOUCH_Y_MAX         LCD_V_RES
#define BSP_TOUCH_SWAP_XY       0

/** @brief DCS 初始化表，格式为 {命令, 参数, 参数字节数, 命令后延时毫秒数}。 */
static const mipi_panel_init_cmd_t PANEL_MIPI_INIT_CMDS[] = {
    {0xEE, (uint8_t[]) { 0x01 }, 1, 0}, /* Page 0x1 */
    {0xEA, (uint8_t[]) { 0x07 }, 1, 0},
    {0xEB, (uint8_t[]) { 0x12 }, 1, 0},
    {0x05, (uint8_t[]) { 0x12 }, 1, 0},
    {0x0A, (uint8_t[]) { 0x87 }, 1, 0},
    {0x0C, (uint8_t[]) { 0x20 }, 1, 0},
    {0x13, (uint8_t[]) { 0x14 }, 1, 0},
    {0x15, (uint8_t[]) { 0x58 }, 1, 0},
    {0x17, (uint8_t[]) { 0x32 }, 1, 0},
    {0x1D, (uint8_t[]) { 0x33 }, 1, 0},
    {0x21, (uint8_t[]) { 0x01 }, 1, 0},
    {0x28, (uint8_t[]) { 0x23 }, 1, 0},
    {0x29, (uint8_t[]) { 0x23 }, 1, 0},
    {0x2A, (uint8_t[]) { 0x03 }, 1, 0},
    {0x2F, (uint8_t[]) { 0xF3 }, 1, 0},

    {0xEE, (uint8_t[]) { 0x02 }, 1, 0}, /* Page 0x2 */
    {0x39, (uint8_t[]) { 0xB0 }, 1, 0},
    {0x00, (uint8_t[]) { 0x00 }, 1, 0},
    {0x01, (uint8_t[]) { 0x11 }, 1, 0},
    {0x02, (uint8_t[]) { 0x18 }, 1, 0},
    {0x03, (uint8_t[]) { 0x0D }, 1, 0},
    {0x04, (uint8_t[]) { 0x15 }, 1, 0},
    {0x05, (uint8_t[]) { 0x36 }, 1, 0},
    {0x06, (uint8_t[]) { 0x0E }, 1, 0},
    {0x07, (uint8_t[]) { 0x10 }, 1, 0},
    {0x08, (uint8_t[]) { 0x11 }, 1, 0},
    {0x09, (uint8_t[]) { 0x0F }, 1, 0},
    {0x0A, (uint8_t[]) { 0x12 }, 1, 0},
    {0x0B, (uint8_t[]) { 0x5A }, 1, 0},
    {0x0C, (uint8_t[]) { 0x13 }, 1, 0},
    {0x0D, (uint8_t[]) { 0x18 }, 1, 0},
    {0x0E, (uint8_t[]) { 0x3A }, 1, 0},
    {0x0F, (uint8_t[]) { 0x3D }, 1, 0},
    {0x10, (uint8_t[]) { 0x3F }, 1, 0},
    {0x20, (uint8_t[]) { 0x00 }, 1, 0},
    {0x21, (uint8_t[]) { 0x11 }, 1, 0},
    {0x22, (uint8_t[]) { 0x18 }, 1, 0},
    {0x23, (uint8_t[]) { 0x0D }, 1, 0},
    {0x24, (uint8_t[]) { 0x15 }, 1, 0},
    {0x25, (uint8_t[]) { 0x36 }, 1, 0},
    {0x26, (uint8_t[]) { 0x0E }, 1, 0},
    {0x27, (uint8_t[]) { 0x10 }, 1, 0},
    {0x28, (uint8_t[]) { 0x11 }, 1, 0},
    {0x29, (uint8_t[]) { 0x0F }, 1, 0},
    {0x2A, (uint8_t[]) { 0x12 }, 1, 0},
    {0x2B, (uint8_t[]) { 0x5A }, 1, 0},
    {0x2C, (uint8_t[]) { 0x13 }, 1, 0},
    {0x2D, (uint8_t[]) { 0x18 }, 1, 0},
    {0x2E, (uint8_t[]) { 0x3A }, 1, 0},
    {0x2F, (uint8_t[]) { 0x3D }, 1, 0},
    {0x30, (uint8_t[]) { 0x3F }, 1, 0},

    {0xEE, (uint8_t[]) { 0x03 }, 1, 0}, /* Page 0x3 */
    {0x0F, (uint8_t[]) { 0xB9 }, 1, 0},
    {0x10, (uint8_t[]) { 0x00 }, 1, 0},

    {0xEE, (uint8_t[]) { 0x04 }, 1, 0}, /* Page 0x4 */
    {0x00, (uint8_t[]) { 0x05 }, 1, 0},
    {0x01, (uint8_t[]) { 0x01 }, 1, 0},
    {0x02, (uint8_t[]) { 0x2C }, 1, 0},
    {0x03, (uint8_t[]) { 0x04 }, 1, 0},
    {0x04, (uint8_t[]) { 0x00 }, 1, 0},
    {0x06, (uint8_t[]) { 0x06 }, 1, 0},
    {0x07, (uint8_t[]) { 0x05 }, 1, 0},
    {0x08, (uint8_t[]) { 0x15 }, 1, 0},
    {0x09, (uint8_t[]) { 0x20 }, 1, 0},
    {0x0A, (uint8_t[]) { 0x0A }, 1, 0},
    {0x0B, (uint8_t[]) { 0x00 }, 1, 0},
    {0x0F, (uint8_t[]) { 0x0A }, 1, 0},
    {0x19, (uint8_t[]) { 0xCC }, 1, 0},
    {0x1A, (uint8_t[]) { 0xCC }, 1, 0},
    {0x20, (uint8_t[]) { 0x40 }, 1, 0},
    {0x23, (uint8_t[]) { 0x38 }, 1, 0},
    {0x24, (uint8_t[]) { 0x08 }, 1, 0},
    {0x25, (uint8_t[]) { 0x02 }, 1, 0},
    {0x29, (uint8_t[]) { 0x00 }, 1, 0},
    {0x30, (uint8_t[]) { 0x1D }, 1, 0},
    {0x31, (uint8_t[]) { 0x1D }, 1, 0},
    {0x37, (uint8_t[]) { 0x22 }, 1, 0},
    {0x40, (uint8_t[]) { 0x80 }, 1, 0},
    {0x41, (uint8_t[]) { 0x55 }, 1, 0},

    {0xEE, (uint8_t[]) { 0x05 }, 1, 0}, /* Page 0x5 */
    {0x00, (uint8_t[]) { 0x01 }, 1, 0},
    {0x01, (uint8_t[]) { 0x05 }, 1, 0},
    {0x02, (uint8_t[]) { 0x45 }, 1, 0},
    {0x03, (uint8_t[]) { 0x05 }, 1, 0},
    {0x07, (uint8_t[]) { 0xBD }, 1, 0},
    {0x08, (uint8_t[]) { 0xC1 }, 1, 0},
    {0x09, (uint8_t[]) { 0x44 }, 1, 0},
    {0x10, (uint8_t[]) { 0x03 }, 1, 0},
    {0x11, (uint8_t[]) { 0x07 }, 1, 0},
    {0x12, (uint8_t[]) { 0x45 }, 1, 0},
    {0x13, (uint8_t[]) { 0x05 }, 1, 0},
    {0x19, (uint8_t[]) { 0xBB }, 1, 0},
    {0x1A, (uint8_t[]) { 0x74 }, 1, 0},
    {0x30, (uint8_t[]) { 0x01 }, 1, 0},
    {0x31, (uint8_t[]) { 0x01 }, 1, 0},
    {0x32, (uint8_t[]) { 0x00 }, 1, 0},
    {0x33, (uint8_t[]) { 0x14 }, 1, 0},
    {0x34, (uint8_t[]) { 0x14 }, 1, 0},
    {0x35, (uint8_t[]) { 0x78 }, 1, 0},
    {0x36, (uint8_t[]) { 0x01 }, 1, 0},
    {0x37, (uint8_t[]) { 0x01 }, 1, 0},
    {0x38, (uint8_t[]) { 0x00 }, 1, 0},
    {0x39, (uint8_t[]) { 0x14 }, 1, 0},
    {0x3A, (uint8_t[]) { 0x14 }, 1, 0},
    {0x40, (uint8_t[]) { 0xEE }, 1, 0},
    {0x41, (uint8_t[]) { 0x44 }, 1, 0},
    {0x43, (uint8_t[]) { 0x13 }, 1, 0},
    {0x44, (uint8_t[]) { 0x01 }, 1, 0},
    {0x45, (uint8_t[]) { 0x81 }, 1, 0},
    {0x46, (uint8_t[]) { 0x06 }, 1, 0},
    {0x47, (uint8_t[]) { 0x00 }, 1, 0},

    {0xEE, (uint8_t[]) { 0x06 }, 1, 0}, /* Page 0x6 */
    {0x00, (uint8_t[]) { 0x01 }, 1, 0},
    {0x02, (uint8_t[]) { 0x45 }, 1, 0},
    {0x06, (uint8_t[]) { 0xCD }, 1, 0},
    {0x08, (uint8_t[]) { 0x67 }, 1, 0},
    {0x09, (uint8_t[]) { 0x45 }, 1, 0},
    {0x0A, (uint8_t[]) { 0x23 }, 1, 0},
    {0x0B, (uint8_t[]) { 0x01 }, 1, 0},

    {0xEE, (uint8_t[]) { 0x07 }, 1, 0}, /* Page 0x7 */
    {0x00, (uint8_t[]) { 0x01 }, 1, 0},
    {0x01, (uint8_t[]) { 0x05 }, 1, 0},
    {0x02, (uint8_t[]) { 0x0C }, 1, 0},
    {0x03, (uint8_t[]) { 0x0D }, 1, 0},
    {0x04, (uint8_t[]) { 0x3C }, 1, 0},
    {0x05, (uint8_t[]) { 0x21 }, 1, 0},
    {0x06, (uint8_t[]) { 0x20 }, 1, 0},
    {0x07, (uint8_t[]) { 0x12 }, 1, 0},
    {0x08, (uint8_t[]) { 0x10 }, 1, 0},
    {0x09, (uint8_t[]) { 0x16 }, 1, 0},
    {0x0A, (uint8_t[]) { 0x14 }, 1, 0},
    {0x0B, (uint8_t[]) { 0x3C }, 1, 0},
    {0x0C, (uint8_t[]) { 0x3C }, 1, 0},
    {0x0D, (uint8_t[]) { 0x3C }, 1, 0},
    {0x0E, (uint8_t[]) { 0x3C }, 1, 0},
    {0x0F, (uint8_t[]) { 0x3C }, 1, 0},
    {0x10, (uint8_t[]) { 0x3C }, 1, 0},
    {0x11, (uint8_t[]) { 0x3C }, 1, 0},
    {0x12, (uint8_t[]) { 0x3C }, 1, 0},
    {0x13, (uint8_t[]) { 0x3C }, 1, 0},
    {0x14, (uint8_t[]) { 0x3C }, 1, 0},
    {0x15, (uint8_t[]) { 0x3C }, 1, 0},
    {0x20, (uint8_t[]) { 0x00 }, 1, 0},
    {0x21, (uint8_t[]) { 0x04 }, 1, 0},
    {0x22, (uint8_t[]) { 0x0C }, 1, 0},
    {0x23, (uint8_t[]) { 0x0D }, 1, 0},
    {0x24, (uint8_t[]) { 0x3C }, 1, 0},
    {0x25, (uint8_t[]) { 0x21 }, 1, 0},
    {0x26, (uint8_t[]) { 0x20 }, 1, 0},
    {0x27, (uint8_t[]) { 0x13 }, 1, 0},
    {0x28, (uint8_t[]) { 0x11 }, 1, 0},
    {0x29, (uint8_t[]) { 0x17 }, 1, 0},
    {0x2A, (uint8_t[]) { 0x15 }, 1, 0},
    {0x2B, (uint8_t[]) { 0x3C }, 1, 0},
    {0x2C, (uint8_t[]) { 0x3C }, 1, 0},
    {0x2D, (uint8_t[]) { 0x3C }, 1, 0},
    {0x2E, (uint8_t[]) { 0x3C }, 1, 0},
    {0x2F, (uint8_t[]) { 0x3C }, 1, 0},
    {0x30, (uint8_t[]) { 0x3C }, 1, 0},
    {0x31, (uint8_t[]) { 0x3C }, 1, 0},
    {0x32, (uint8_t[]) { 0x3C }, 1, 0},
    {0x33, (uint8_t[]) { 0x3C }, 1, 0},
    {0x34, (uint8_t[]) { 0x3C }, 1, 0},
    {0x35, (uint8_t[]) { 0x3C }, 1, 0},

    {0xEE, (uint8_t[]) { 0x08 }, 1, 0}, /* Page 0x8 */
    {0x10, (uint8_t[]) { 0x02 }, 1, 0}, /* 0x02: two data lanes */
    {0x12, (uint8_t[]) { 0xDA }, 1, 0},
    {0x13, (uint8_t[]) { 0x1C }, 1, 0},
    {0x18, (uint8_t[]) { 0x30 }, 1, 0},
    {0x41, (uint8_t[]) { 0x80 }, 1, 0},

    {0xEE, (uint8_t[]) { 0x0F }, 1, 0}, /* Page 0xF */
    {0x00, (uint8_t[]) { 0x01 }, 1, 0},

    {0xEE, (uint8_t[]) { 0x00 }, 1, 0}, /* Page 0x0 */
    {0xEA, (uint8_t[]) { 0x00 }, 1, 0},
    {0xEB, (uint8_t[]) { 0x00 }, 1, 0},
    {0x36, (uint8_t[]) { 0x00 }, 1, 0},
    {0x11, NULL, 0, 200}, /* Sleep Out */
    {0x29, NULL, 0, 200}, /* Display On */
};

#define PANEL_MIPI_INIT_CMDS_SIZE (sizeof(PANEL_MIPI_INIT_CMDS) / sizeof(mipi_panel_init_cmd_t))
