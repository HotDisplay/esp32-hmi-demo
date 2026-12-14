/**
 * @file ui_common.c
 * @brief 实现功能页导航和新页面共用的自适应滚动内容区。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-10-19
 */
#include "ui_common.h"
#include "ui_theme.h"
#include "sdkconfig.h"

static lv_obj_t *create_screen_root(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_radius(scr, 0, 0);
    lv_obj_set_style_text_font(scr, UI_FONT_NORMAL, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
    return scr;
}

void ui_common_style_panel(lv_obj_t *panel)
{
    lv_obj_set_style_bg_color(panel, UI_COLOR_CARD, 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(panel, 1, 0);
    lv_obj_set_style_border_color(panel, UI_COLOR_BORDER, 0);
    lv_obj_set_style_radius(panel, 12, 0);
}

lv_obj_t *ui_common_create_flow(lv_obj_t *parent, lv_flex_flow_t flow, int32_t gap)
{
    lv_obj_t *group = lv_obj_create(parent);
    lv_obj_remove_style_all(group);
    lv_obj_clear_flag(group, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(group, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(group, flow);
    lv_obj_set_style_pad_gap(group, gap, 0);
    return group;
}

lv_obj_t *ui_common_add_card_icon(lv_obj_t *parent, const char *symbol)
{
    lv_obj_t *icon = lv_obj_create(parent);
    lv_obj_remove_style_all(icon);
    lv_obj_clear_flag(icon, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(icon, 29, 29);
    lv_obj_set_style_bg_color(icon, UI_COLOR_SECONDARY, 0);
    lv_obj_set_style_bg_opa(icon, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(icon, 7, 0);

    lv_obj_t *glyph = lv_label_create(icon);
    lv_label_set_text(glyph, symbol);
    lv_obj_set_style_text_color(glyph, UI_COLOR_PRIMARY, 0);
    lv_obj_center(glyph);
    return icon;
}

lv_obj_t *ui_common_create_info_card(lv_obj_t *parent, const char *symbol, const char *title)
{
    lv_obj_t *card = ui_common_create_flow(parent, LV_FLEX_FLOW_COLUMN, 6);
    ui_common_style_panel(card);
    lv_obj_set_style_pad_all(card, 15, 0);

    lv_obj_t *heading = ui_common_create_flow(card, LV_FLEX_FLOW_ROW, 10);
    lv_obj_set_flex_align(heading, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_common_add_card_icon(heading, symbol);

    lv_obj_t *label = lv_label_create(heading);
    lv_obj_set_width(label, 0);
    lv_obj_set_flex_grow(label, 1);
    lv_obj_set_style_text_font(label, UI_FONT_CARD, 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT, 0);
    lv_label_set_text(label, title);
    return card;
}

lv_obj_t *ui_common_create_button(lv_obj_t *parent, bool primary)
{
    lv_obj_t *button = lv_button_create(parent);
    /* 背景与文字同时切换，避免默认过渡在双态颜色之间降低对比度。 */
    lv_obj_remove_style_all(button);
    lv_color_t bg = primary ? UI_COLOR_PRIMARY : UI_COLOR_SECONDARY;
    lv_color_t pressed = primary ? lv_color_mix(UI_COLOR_TEXT, bg, LV_OPA_20)
                                 : lv_color_mix(UI_COLOR_PRIMARY, bg, LV_OPA_10);
    lv_obj_set_style_bg_color(button, bg, 0);
    lv_obj_set_style_bg_opa(button, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(button, pressed, LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(button, UI_COLOR_BG, LV_STATE_DISABLED);
    lv_obj_set_style_text_color(button, primary ? UI_COLOR_CARD : UI_COLOR_PRIMARY, 0);
    lv_obj_set_style_text_color(button, UI_COLOR_TEXT_MUTED, LV_STATE_DISABLED);
    lv_obj_set_style_border_width(button, primary ? 0 : 1, 0);
    lv_obj_set_style_border_width(button, 1, LV_STATE_DISABLED);
    lv_obj_set_style_border_color(button, UI_COLOR_BORDER, 0);
    lv_obj_set_style_radius(button, 8, 0);
    lv_obj_set_style_outline_width(button, 2, LV_STATE_FOCUS_KEY);
    lv_obj_set_style_outline_color(button, UI_COLOR_PRIMARY, LV_STATE_FOCUS_KEY);
    return button;
}

static void add_bar_accent(lv_obj_t *bar, int32_t x, int32_t width, lv_color_t color)
{
    lv_obj_t *line = lv_obj_create(bar);
    lv_obj_remove_style_all(line);
    lv_obj_clear_flag(line, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(line, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_set_size(line, width, 2);
    lv_obj_set_style_bg_color(line, color, 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    lv_obj_align(line, LV_ALIGN_BOTTOM_LEFT, x, 0);
}

static lv_obj_t *create_bar(lv_obj_t *parent, const char *title, lv_event_cb_t back_cb)
{
    lv_obj_t *bar = lv_obj_create(parent);
    lv_obj_remove_style_all(bar);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(bar, LV_PCT(100), 48);
    lv_obj_set_style_bg_color(bar, UI_COLOR_CARD, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(bar, UI_COLOR_BORDER, 0);
    lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(bar, 12, 0);
    lv_obj_set_style_pad_hor(bar, 12, 0);

    lv_obj_t *back = ui_common_create_button(bar, false);
    lv_obj_set_size(back, 72, 34);
    lv_obj_set_style_pad_column(back, 5, 0);
    lv_obj_set_flex_flow(back, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(back, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *back_icon = lv_label_create(back);
    lv_label_set_text(back_icon, LV_SYMBOL_LEFT);
    lv_obj_t *back_lbl = lv_label_create(back);
    lv_label_set_text(back_lbl, "Back");
    if (back_cb) {
        lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, NULL);
    }

    lv_obj_t *title_lbl = lv_label_create(bar);
    lv_label_set_text(title_lbl, title);
    lv_obj_set_width(title_lbl, 0);
    lv_obj_set_flex_grow(title_lbl, 1);
    lv_label_set_long_mode(title_lbl, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_color(title_lbl, UI_COLOR_TEXT, 0);
    lv_obj_set_style_text_font(title_lbl, UI_FONT_CARD, 0);

    add_bar_accent(bar, 0, 34, UI_COLOR_BRAND_GREEN);
    add_bar_accent(bar, 34, 48, UI_COLOR_ACCENT);
    return bar;
}

lv_obj_t *ui_common_create_screen(const char *title, lv_event_cb_t back_cb)
{
    lv_obj_t *scr = create_screen_root();
    create_bar(scr, title, back_cb);
    return scr;
}

lv_obj_t *ui_common_create_page(const char *title, lv_event_cb_t back_cb, lv_obj_t **content)
{
    lv_obj_t *scr = create_screen_root();

    lv_obj_t *frame = lv_obj_create(scr);
    lv_obj_remove_style_all(frame);
    lv_obj_clear_flag(frame, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
#if CONFIG_BSP_PANEL_RGB_H034A04
    lv_obj_set_size(frame, LV_PCT(70), LV_PCT(70));
#else
    lv_obj_set_size(frame, LV_PCT(100), LV_PCT(100));
#endif
    lv_obj_center(frame);
    lv_obj_set_style_pad_all(frame, 16, 0);
    lv_obj_set_style_pad_row(frame, 12, 0);
    lv_obj_set_flex_flow(frame, LV_FLEX_FLOW_COLUMN);
    lv_obj_t *bar = create_bar(frame, title, back_cb);
    lv_obj_set_height(bar, 40);

    *content = lv_obj_create(frame);
    lv_obj_remove_style_all(*content);
    lv_obj_set_width(*content, LV_PCT(100));
    lv_obj_set_height(*content, 0);
    lv_obj_set_flex_grow(*content, 1);
    lv_obj_set_flex_flow(*content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(*content, 14, 0);
    lv_obj_set_style_pad_right(*content, 4, 0);
    lv_obj_set_scroll_dir(*content, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(*content, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_bg_color(*content, UI_COLOR_BORDER, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(*content, 3, LV_PART_SCROLLBAR);
    return scr;
}

lv_obj_t *ui_common_add_text_card(lv_obj_t *parent, const char *text)
{
    lv_obj_t *panel = lv_obj_create(parent);
    lv_obj_set_size(panel, LV_PCT(100), LV_SIZE_CONTENT);
    ui_common_style_panel(panel);
    lv_obj_set_style_pad_all(panel, 16, 0);
    lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *label = lv_label_create(panel);
    lv_obj_set_width(label, LV_PCT(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT, 0);
    lv_obj_set_style_text_line_space(label, 6, 0);
    return label;
}

void ui_common_add_placeholder(lv_obj_t *scr, const char *text)
{
    lv_obj_t *label = ui_common_add_text_card(scr, text);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_MUTED, 0);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_t *panel = lv_obj_get_parent(label);
    lv_obj_set_width(panel, LV_PCT(70));
    lv_obj_set_style_max_width(panel, 520, 0);
    lv_obj_align(panel, LV_ALIGN_CENTER, 0, 20);
}
