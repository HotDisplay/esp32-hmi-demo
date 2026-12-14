/**
 * @file ui_about.c
 * @brief 展示公司标识、产品与定制业务、官网二维码和联系方式。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-12-10
 */
#include "ui_about.h"
#include "ui_common.h"
#include "ui_brand.h"
#include "ui_theme.h"

LV_IMAGE_DECLARE(ui_about_website_qr);

static lv_obj_t *add_text(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    lv_label_set_text(label, text);
    return label;
}

static void add_company(lv_obj_t *body, bool wide)
{
    lv_obj_t *card = ui_common_create_flow(body, wide ? LV_FLEX_FLOW_ROW : LV_FLEX_FLOW_COLUMN, wide ? 22 : 12);
    ui_common_style_panel(card);
    lv_obj_set_style_bg_color(card, UI_COLOR_HOME_TEST, 0);
    lv_obj_set_style_border_color(card, UI_COLOR_HOME_TEST_BORDER, 0);
    lv_obj_set_style_pad_all(card, 19, 0);
    ui_brand_create_logo(card);
    if (wide) {
        lv_obj_set_style_min_height(card, 124, 0);
        lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_t *line = lv_obj_create(card);
        lv_obj_remove_style_all(line);
        lv_obj_clear_flag(line, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(line, 1, 74);
        lv_obj_set_style_bg_color(line, UI_COLOR_HOME_TEST_BORDER, 0);
        lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
    }

    lv_obj_t *intro = ui_common_create_flow(card, LV_FLEX_FLOW_COLUMN, 7);
    if (wide) {
        lv_obj_set_width(intro, 0);
        lv_obj_set_flex_grow(intro, 1);
    }
    lv_obj_t *name = add_text(intro, "Hot Display Technology Co.,Ltd",
                              wide ? UI_FONT_HEADING : UI_FONT_CARD, UI_COLOR_TEXT);
    lv_obj_set_width(name, LV_PCT(100));
    lv_obj_t *description = add_text(intro, "Industrial display and touch solutions",
                                     UI_FONT_NORMAL, UI_COLOR_TEXT_MUTED);
    lv_obj_set_width(description, LV_PCT(100));
    add_text(intro, "Founded in 2004", UI_FONT_NORMAL, UI_COLOR_PRIMARY);
}

static void add_product(lv_obj_t *card, const char *symbol, const char *name,
                        const char *detail, bool separator)
{
    lv_obj_t *row = ui_common_create_flow(card, LV_FLEX_FLOW_ROW, 10);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    if (separator) {
        lv_obj_set_style_border_side(row, LV_BORDER_SIDE_TOP, 0);
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_border_color(row, UI_COLOR_BORDER, 0);
        lv_obj_set_style_pad_top(row, 7, 0);
    }
    ui_common_add_card_icon(row, symbol);
    lv_obj_t *labels = ui_common_create_flow(row, LV_FLEX_FLOW_COLUMN, 3);
    lv_obj_set_width(labels, 0);
    lv_obj_set_flex_grow(labels, 1);
    lv_obj_set_width(add_text(labels, name, UI_FONT_NORMAL, UI_COLOR_TEXT), LV_PCT(100));
    lv_obj_set_width(add_text(labels, detail, UI_FONT_NORMAL, UI_COLOR_TEXT_MUTED), LV_PCT(100));
}

static void add_contact(lv_obj_t *parent, const char *name, const char *value)
{
    lv_obj_t *item = ui_common_create_flow(parent, LV_FLEX_FLOW_COLUMN, 3);
    add_text(item, name, UI_FONT_NORMAL, UI_COLOR_TEXT_MUTED);
    lv_obj_set_width(add_text(item, value, UI_FONT_NORMAL, UI_COLOR_PRIMARY), LV_PCT(100));
}

static void add_website(lv_obj_t *card, bool stack)
{
    lv_obj_t *row = ui_common_create_flow(card, stack ? LV_FLEX_FLOW_COLUMN : LV_FLEX_FLOW_ROW, 9);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *qr_box = ui_common_create_flow(row, LV_FLEX_FLOW_COLUMN, 2);
    lv_obj_set_width(qr_box, ui_about_website_qr.header.w);
    lv_obj_set_flex_align(qr_box, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *qr = lv_image_create(qr_box);
    lv_image_set_src(qr, &ui_about_website_qr);
    add_text(qr_box, "Scan to visit", UI_FONT_NORMAL, UI_COLOR_TEXT_MUTED);

    lv_obj_t *contacts = ui_common_create_flow(row, LV_FLEX_FLOW_COLUMN, 16);
    if (!stack) {
        lv_obj_set_width(contacts, 0);
        lv_obj_set_flex_grow(contacts, 1);
    }
    add_contact(contacts, "Website", "cn.display-lcd.com");
    add_contact(contacts, "Sales", "lcd@hotlcd.com");
    add_contact(contacts, "Technical support", "display@hotlcd.com");
}

lv_obj_t *ui_about_create(lv_event_cb_t back_cb)
{
    lv_obj_t *body;
    lv_obj_t *scr = ui_common_create_page("About", back_cb, &body);
    lv_obj_update_layout(body);
    int32_t width = lv_obj_get_content_width(body);
    bool wide = width >= 730;
    add_company(body, wide);
    lv_obj_t *details = wide ? ui_common_create_flow(body, LV_FLEX_FLOW_ROW, 14) : body;
    lv_obj_t *products = ui_common_create_info_card(details, LV_SYMBOL_LIST, "Products & customization");
    lv_obj_t *contact = ui_common_create_info_card(details, LV_SYMBOL_ENVELOPE, "Website & contact");
    if (wide) {
        lv_obj_t *cards[] = { products, contact };
        for (uint32_t i = 0; i < sizeof(cards) / sizeof(cards[0]); ++i) {
            lv_obj_set_width(cards[i], 0);
            lv_obj_set_flex_grow(cards[i], 1);
            lv_obj_set_style_min_height(cards[i], 218, 0);
        }
        lv_obj_set_style_pad_bottom(contact, 3, 0);
        lv_obj_set_style_pad_row(contact, 3, 0);
    }
    lv_obj_set_style_pad_row(products, 11, 0);
    add_product(products, LV_SYMBOL_IMAGE, "Industrial TFT LCD", "Standard and custom display modules", false);
    add_product(products, LV_SYMBOL_EDIT, "Touch panels", "Capacitive touch and custom cover glass", true);
    add_product(products, LV_SYMBOL_SETTINGS, "HMI modules", "Display, touch and control boards", true);

    add_website(contact, width < 360);

    lv_obj_t *footer = ui_common_create_flow(body, wide ? LV_FLEX_FLOW_ROW : LV_FLEX_FLOW_COLUMN, 6);
    if (wide) {
        lv_obj_set_flex_align(footer, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    }
    add_text(footer, "ESP32 HMI Demo  /  Author: Lee", UI_FONT_NORMAL, UI_COLOR_TEXT_MUTED);
    lv_obj_t *copyright = add_text(footer, "Copyright (c) 2026 Hot Display Technology Co.,Ltd",
                                   UI_FONT_NORMAL, UI_COLOR_TEXT_MUTED);
    if (!wide) lv_obj_set_width(copyright, LV_PCT(100));
    lv_obj_set_style_pad_bottom(footer, 3, 0);
    return scr;
}
