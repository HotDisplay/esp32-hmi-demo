/**
 * @file ui_brand.h
 * @brief 创建首页和 About 共用的透明 HOTHMI 标识。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-10-19
 */
#pragma once
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 创建适用于浅色背景的透明 HOTHMI 标识。
 *
 * @param[in] parent 标识的父对象。
 * @return 创建的标识图像。
 */
lv_obj_t *ui_brand_create_logo(lv_obj_t *parent);

#ifdef __cplusplus
}
#endif
