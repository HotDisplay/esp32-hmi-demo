/**
 * @file ui_launcher_art.h
 * @brief 为首页主卡片挂接正视彩条或触摸轨迹插图。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-12-10
 */
#pragma once

#include "lvgl.h"

/**
 * @brief 用 LVGL 绘图指令装饰主卡片，插图位于卡片右侧。
 *
 * @param[in] card 预留右侧插图空间的卡片。
 * @param[in] display_test true 绘制正视彩条模组，false 绘制触摸采样示意。
 */
void ui_launcher_art_attach(lv_obj_t *card, bool display_test);
