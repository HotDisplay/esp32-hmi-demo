/**
 * @file ui_theme.c
 * @brief 为 HMI 控件应用浅色 LVGL 主题和品牌强调色。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-12-10
 */
#include "ui_theme.h"

void ui_theme_init(void)
{
#if LV_USE_THEME_DEFAULT
    lv_display_t *display = lv_display_get_default();
    lv_theme_t *theme = lv_theme_default_init(display, UI_COLOR_PRIMARY, UI_COLOR_TOUCH_INK,
                                               false, UI_FONT_NORMAL);
    lv_display_set_theme(display, theme);
#endif
}
