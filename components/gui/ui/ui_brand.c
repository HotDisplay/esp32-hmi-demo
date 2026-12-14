/**
 * @file ui_brand.c
 * @brief 为浅色 HMI 界面创建透明 HOTHMI 图标与字标。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-10-19
 */
#include "ui_brand.h"
#include "ui_brand_assets.h"

lv_obj_t *ui_brand_create_logo(lv_obj_t *parent)
{
    lv_obj_t *brand = lv_image_create(parent);
    lv_obj_clear_flag(brand, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_image_set_src(brand, &ui_logo_compact);
    lv_obj_set_size(brand, 128, 37);
    lv_image_set_inner_align(brand, LV_IMAGE_ALIGN_CONTAIN);
    lv_image_set_antialias(brand, true);
    return brand;
}
