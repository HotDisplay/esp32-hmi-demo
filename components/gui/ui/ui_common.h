/**
 * @file ui_common.h
 * @brief 功能页的共用导航栏、卡片、按钮和内容区域。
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

/* 创建带顶部标题栏 + 返回按钮的 screen，返回 screen 对象。
 * back_cb 为返回按钮点击回调（通常由应用层传入"回主菜单"的回调）。 */
lv_obj_t *ui_common_create_screen(const char *title, lv_event_cb_t back_cb);

/**
 * @brief 创建带滚动内容区的页面；圆屏导航和内容均位于安全矩形内。
 * @param content 接收采用纵向 Flex 布局的内容容器，由页面管理其生命周期。
 * @return 页面根对象，可用于加载以及放置全屏测试覆盖层。
 */
lv_obj_t *ui_common_create_page(const char *title, lv_event_cb_t back_cb, lv_obj_t **content);

/** @brief 为已有容器应用浅色卡片样式，保留其布局配置。 */
void ui_common_style_panel(lv_obj_t *panel);

/** @brief 创建随内容增高的透明 Flex 容器。 */
lv_obj_t *ui_common_create_flow(lv_obj_t *parent, lv_flex_flow_t flow, int32_t gap);

/** @brief 添加信息卡片使用的浅色图标。 */
lv_obj_t *ui_common_add_card_icon(lv_obj_t *parent, const char *symbol);

/** @brief 创建包含图标和标题、内容纵向排列的信息卡片。 */
lv_obj_t *ui_common_create_info_card(lv_obj_t *parent, const char *symbol, const char *title);

/**
 * @brief 创建带主操作或次要操作样式的按钮。
 *
 * @param[in] parent 按钮的父对象。
 * @param[in] primary true 使用青蓝填充，false 使用浅底描边。
 */
lv_obj_t *ui_common_create_button(lv_obj_t *parent, bool primary);

/**
 * @brief 添加可自动换行的文字卡片。
 *
 * @return 卡片内的标签，调用方可更新状态文字。
 */
lv_obj_t *ui_common_add_text_card(lv_obj_t *parent, const char *text);

/** @brief 在页面中央显示说明或错误提示卡片。 */
void ui_common_add_placeholder(lv_obj_t *scr, const char *text);

#ifdef __cplusplus
}
#endif
