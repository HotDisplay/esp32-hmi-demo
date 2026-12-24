/**
 * @file panel_h040a30.h
 * @brief 定义 H040A30 的 RGB 时序和触摸坐标范围。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 */
#pragma once

#define BSP_PANEL_NAME          "H040A30 (4.0 inch / 480x800)"

/* 暂用 H048A02 的消隐参数和 PCLK 极性，29 MHz 对应约 60 Hz。 */
#define LCD_PIXEL_CLOCK_HZ      (29 * 1000 * 1000)
#define LCD_H_RES               480
#define LCD_V_RES               800
#define LCD_HSYNC               8
#define LCD_HBP                 40
#define LCD_HFP                 40
#define LCD_VSYNC               8
#define LCD_VBP                 20
#define LCD_VFP                 20

#define LCD_NUM_FB              2
#define LCD_PCLK_ACTIVE_NEG     false

#define BSP_TOUCH_X_MAX         LCD_H_RES
#define BSP_TOUCH_Y_MAX         LCD_V_RES
#define BSP_TOUCH_SWAP_XY       0
