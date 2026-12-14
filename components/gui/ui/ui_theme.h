/**
 * @file ui_theme.h
 * @brief HMI 界面的共享配色、字体选择及主题初始化接口。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-10-17
 *
 * 正文使用 Montserrat 14；首页优先使用已启用的 20 / 28 字号，未启用时回退到正文。
 */
#pragma once

#include "lvgl.h"

/* 首页与功能页共用的浅色配色。 */
#define UI_COLOR_BG          lv_color_hex(0xF6F9FC)   /* 页面背景 */
#define UI_COLOR_CARD        lv_color_hex(0xFFFFFF)   /* 卡片与面板 */
#define UI_COLOR_PRIMARY     lv_color_hex(0x076686)   /* 主操作按钮与链接文字 */
#define UI_COLOR_TEXT        lv_color_hex(0x132C3D)   /* 主文字 */
#define UI_COLOR_TEXT_MUTED  lv_color_hex(0x526B7B)   /* 次要文字 */
#define UI_COLOR_BORDER      lv_color_hex(0xD6E3EC)   /* 卡片边框和分隔线 */
#define UI_COLOR_SECONDARY   lv_color_hex(0xEDF5FA)   /* 次要按钮底色 */
#define UI_COLOR_TOUCH_BG    lv_color_hex(0xF4FAF6)   /* 浅绿触摸画布 */
#define UI_COLOR_TOUCH_INK   lv_color_hex(0x28654E)   /* 深绿触摸轨迹 */
#define UI_COLOR_ACCENT      lv_color_hex(0x1FC2F4)   /* 公司标识青蓝色 */
#define UI_COLOR_BRAND_GREEN lv_color_hex(0xA3D416)   /* 公司标识黄绿色 */
#define UI_COLOR_BRAND_PAPER lv_color_hex(0xFFFFFF)   /* 品牌栏背景 */
#define UI_COLOR_BRAND_INK   lv_color_hex(0x263442)   /* 品牌栏文字 */

/* 浅色首页配色。 */
#define UI_COLOR_HOME_BG            UI_COLOR_BG
#define UI_COLOR_HOME_CARD          UI_COLOR_CARD
#define UI_COLOR_HOME_TEXT          UI_COLOR_TEXT
#define UI_COLOR_HOME_MUTED         UI_COLOR_TEXT_MUTED
#define UI_COLOR_HOME_LINE          UI_COLOR_BORDER
#define UI_COLOR_HOME_TEST          lv_color_hex(0xF3FAFD)
#define UI_COLOR_HOME_TEST_BORDER   lv_color_hex(0xB7D8E7)
#define UI_COLOR_HOME_TEST_ACCENT   UI_COLOR_PRIMARY
#define UI_COLOR_HOME_TOUCH         UI_COLOR_TOUCH_BG
#define UI_COLOR_HOME_TOUCH_BORDER  lv_color_hex(0xC5DFD5)
#define UI_COLOR_HOME_TOUCH_ACCENT  UI_COLOR_TOUCH_INK
#define UI_COLOR_HOME_TOOLS_ACCENT  lv_color_hex(0x416984)

/* 正文字体保持 14 号，首页标题按配置选择较大的字号。 */
#define UI_FONT_NORMAL       (&lv_font_montserrat_14)

#if LV_FONT_MONTSERRAT_28
#define UI_FONT_HEADING      (&lv_font_montserrat_28)
#else
#define UI_FONT_HEADING      UI_FONT_NORMAL
#endif

#if LV_FONT_MONTSERRAT_20
#define UI_FONT_CARD         (&lv_font_montserrat_20)
#else
#define UI_FONT_CARD         UI_FONT_NORMAL
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 为默认显示器配置浅色 LVGL 主题。 */
void ui_theme_init(void);

#ifdef __cplusplus
}
#endif
