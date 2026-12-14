/**
 * @file panel_h070a32.h
 * @brief 定义 H070A32 的 RGB 时序和触摸坐标范围。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-12-10
 */
#pragma once

#define BSP_PANEL_NAME          "H070A32 (7.0 inch / 800x480)"

/* RGB 时序沿用 H050A29。 */
#define LCD_PIXEL_CLOCK_HZ      (22 * 1000 * 1000)
#define LCD_H_RES               800
#define LCD_V_RES               480
#define LCD_HSYNC               20
#define LCD_HBP                 90
#define LCD_HFP                 90
#define LCD_VSYNC               8
#define LCD_VBP                 8
#define LCD_VFP                 20

#define LCD_NUM_FB              2
#define LCD_PCLK_ACTIVE_NEG     true

#define BSP_TOUCH_X_MAX         800
#define BSP_TOUCH_Y_MAX         480
#define BSP_TOUCH_SWAP_XY       0
