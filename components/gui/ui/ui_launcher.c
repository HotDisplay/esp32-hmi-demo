/**
 * @file ui_launcher.c
 * @brief HOTHMI 浅色首页、验屏与触摸主入口及功能分组。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-10-19
 */
#include "ui_launcher.h"

#include <string.h>

#include "app_hmi_demo.h"
#include "bsp.h"
#include "panel_info.h"
#include "sdkconfig.h"
#include "ui_brand.h"
#include "ui_launcher_art.h"
#include "ui_theme.h"

typedef struct {
    const char *title;
    const char *subtitle;
    const char *symbol;
} launcher_item_t;

#if CONFIG_GUI_CSI_CAMERA
#define LAUNCHER_CAMERA_TEXT   "CSI live preview"
#else
#define LAUNCHER_CAMERA_TEXT   (BSP_HAS_CSI_CAMERA ? "Disabled" : "Unsupported")
#endif
#if CONFIG_DISPLAY_USE_TOUCHPAD
#define LAUNCHER_TOUCH_TEXT    "Draw & verify input"
#else
#define LAUNCHER_TOUCH_TEXT    (BSP_HAS_TOUCH_I2C ? "Disabled" : "Unsupported")
#endif

static const launcher_item_t s_items[APP_SCREEN_COUNT] = {
    [APP_SCREEN_DISPLAY_TEST] = { "Display Test", "Colors, grayscale & backlight", LV_SYMBOL_IMAGE },
    [APP_SCREEN_TOUCH]       = { "Touch", LAUNCHER_TOUCH_TEXT, LV_SYMBOL_EDIT },
    [APP_SCREEN_WIFI]        = { "Wi-Fi", BSP_WIFI_ENABLED ? "Scan & join" :
                                (BSP_HAS_NATIVE_WIFI || BSP_HAS_HOSTED_SDIO_WIFI ? "Disabled" : "Unsupported"), LV_SYMBOL_WIFI },
    [APP_SCREEN_ETHERNET]    = { "Ethernet", BSP_ETHERNET_ENABLED ? "Link & IP address" :
                                (BSP_HAS_ETHERNET ? "Disabled" : "Unsupported"), LV_SYMBOL_SHUFFLE },
    [APP_SCREEN_USB]         = { "USB Device", "Placeholder", LV_SYMBOL_USB },
    [APP_SCREEN_USB_HOST]    = { "USB Host", "Placeholder", LV_SYMBOL_KEYBOARD },
    [APP_SCREEN_SDCARD]      = { "SD Card", BSP_HAS_SD_CARD ? "Files & storage" : "Unsupported", LV_SYMBOL_SD_CARD },
    [APP_SCREEN_CAMERA]      = { "Camera", LAUNCHER_CAMERA_TEXT, LV_SYMBOL_VIDEO },
    [APP_SCREEN_SYSINFO]     = { "System", "Device info", LV_SYMBOL_SETTINGS },
    [APP_SCREEN_ABOUT]       = { "About", "Company info", LV_SYMBOL_HOME },
};

static lv_obj_t *create_container(lv_obj_t *parent)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

static lv_obj_t *create_label(lv_obj_t *parent, const char *text, lv_color_t color, const lv_font_t *font)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, color, 0);
    lv_obj_set_style_text_font(label, font, 0);
    return label;
}

static void limit_label(lv_obj_t *label, int32_t width, const lv_font_t *font)
{
    lv_obj_set_width(label, width);
    lv_obj_set_height(label, lv_font_get_line_height(font));
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
}

static lv_obj_t *create_block(lv_obj_t *parent, int32_t width, int32_t height, lv_color_t color)
{
    lv_obj_t *block = create_container(parent);
    lv_obj_set_size(block, width, height);
    lv_obj_set_style_bg_color(block, color, 0);
    lv_obj_set_style_bg_opa(block, LV_OPA_COVER, 0);
    return block;
}

static void create_icon(lv_obj_t *parent, const char *symbol, lv_color_t accent, int32_t size)
{
    lv_obj_t *icon = create_block(parent, size, size, lv_color_mix(accent, UI_COLOR_HOME_CARD, LV_OPA_10));
    lv_obj_set_style_radius(icon, 8, 0);
    lv_obj_set_style_border_width(icon, 1, 0);
    lv_obj_set_style_border_color(icon, lv_color_mix(accent, UI_COLOR_HOME_LINE, LV_OPA_10), 0);
    lv_obj_t *glyph = create_label(icon, symbol, accent, size >= 40 ? UI_FONT_CARD : UI_FONT_NORMAL);
    lv_obj_center(glyph);
}

static lv_obj_t *create_card(lv_obj_t *parent, app_screen_id_t id, lv_event_cb_t cb, lv_color_t accent,
                             lv_color_t background, int32_t radius)
{
    lv_obj_t *card = lv_btn_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(card, background, 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, UI_COLOR_HOME_LINE, 0);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_radius(card, radius, 0);
    lv_obj_set_style_bg_color(card, lv_color_mix(accent, background, LV_OPA_20), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(card, accent, LV_STATE_PRESSED);
    lv_obj_set_style_outline_color(card, accent, LV_STATE_FOCUS_KEY);
    lv_obj_set_style_outline_width(card, 2, LV_STATE_FOCUS_KEY);
    if (cb) {
        lv_obj_add_event_cb(card, cb, LV_EVENT_CLICKED, (void *)(intptr_t)id);
    }
    return card;
}

static void create_header(lv_obj_t *parent, int32_t width, int32_t height, int32_t usable_width, bool compact)
{
    lv_obj_t *header = create_container(parent);
    lv_obj_set_size(header, LV_PCT(100), compact ? 46 : 58);
    lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(header, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *brand = create_container(header);
    lv_obj_set_size(brand, LV_SIZE_CONTENT, LV_PCT(100));
    lv_obj_set_flex_flow(brand, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(brand, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(brand, 12, 0);
    lv_obj_t *logo = ui_brand_create_logo(brand);
    lv_obj_set_size(logo, compact ? 105 : 120, compact ? 30 : 35);
    if (usable_width >= 500) {
        create_block(brand, 1, 15, UI_COLOR_HOME_LINE);
        create_label(brand, "HMI Demo", UI_COLOR_HOME_TEXT, UI_FONT_NORMAL);
    }

    lv_obj_t *device = create_container(header);
    lv_obj_set_size(device, LV_SIZE_CONTENT, LV_PCT(100));
    lv_obj_set_flex_flow(device, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(device, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(device, compact ? 8 : 12, 0);
#if defined(CONFIG_IDF_TARGET_ESP32P4)
    const char *chip = "ESP32-P4";
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
    const char *chip = "ESP32-S3";
#else
    const char *chip = CONFIG_IDF_TARGET;
#endif
    create_label(device, chip, UI_COLOR_HOME_TEXT, UI_FONT_NORMAL);
    if (usable_width >= 650) {
        const char *panel = panel_get_name();
        create_block(device, 1, 14, UI_COLOR_HOME_LINE);
        lv_obj_t *model = create_label(device, "", UI_COLOR_HOME_MUTED, UI_FONT_NORMAL);
        lv_label_set_text_fmt(model, "%.*s", (int)strcspn(panel, " "), panel);
        lv_obj_t *resolution = create_label(device, "", UI_COLOR_HOME_MUTED, UI_FONT_NORMAL);
        lv_label_set_text_fmt(resolution, "%ld x %ld", (long)width, (long)height);
    }

    lv_obj_t *divider = create_block(header, LV_PCT(100), 1, UI_COLOR_HOME_LINE);
    lv_obj_add_flag(divider, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(divider, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_t *green = create_block(header, 45, 2, UI_COLOR_BRAND_GREEN);
    lv_obj_add_flag(green, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(green, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_t *cyan = create_block(header, 70, 2, UI_COLOR_ACCENT);
    lv_obj_add_flag(cyan, LV_OBJ_FLAG_IGNORE_LAYOUT);
    lv_obj_align(cyan, LV_ALIGN_BOTTOM_LEFT, 45, 0);
    lv_obj_set_style_bg_grad_color(cyan, UI_COLOR_HOME_BG, 0);
    lv_obj_set_style_bg_grad_dir(cyan, LV_GRAD_DIR_HOR, 0);
}

/** @brief 创建整块可点击的主入口，宽屏时在文字右侧绘制静态插图。 */
static void create_feature(lv_obj_t *parent, app_screen_id_t id, lv_event_cb_t cb,
                           int32_t width, int32_t height, bool illustrated, bool compact)
{
    bool display_test = id == APP_SCREEN_DISPLAY_TEST;
    const launcher_item_t *item = &s_items[id];
    lv_color_t accent = display_test ? UI_COLOR_HOME_TEST_ACCENT : UI_COLOR_HOME_TOUCH_ACCENT;
    lv_color_t background = display_test ? UI_COLOR_HOME_TEST : UI_COLOR_HOME_TOUCH;
    lv_obj_t *card = create_card(parent, id, cb, accent, background, 14);
    int32_t pad = illustrated ? (compact ? 15 : 22) : 12;
    lv_obj_set_size(card, width, height);
    lv_obj_set_style_pad_all(card, pad, 0);
    lv_obj_set_style_pad_row(card, compact ? 5 : 6, 0);
    lv_obj_set_style_border_color(card, display_test ? UI_COLOR_HOME_TEST_BORDER : UI_COLOR_HOME_TOUCH_BORDER, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);

    create_icon(card, item->symbol, accent, compact ? 27 : 31);
    int32_t text_width = illustrated ? width * 55 / 100 - pad : width - 2 * pad - 2;
    const lv_font_t *title_font = illustrated ? UI_FONT_HEADING : UI_FONT_CARD;
    lv_obj_t *title = create_label(card, item->title, UI_COLOR_HOME_TEXT, title_font);
    limit_label(title, text_width, title_font);
    const char *subtitle = display_test && width < 380 ? "Patterns & backlight" : item->subtitle;
    lv_obj_t *description = create_label(card, subtitle, UI_COLOR_HOME_MUTED, UI_FONT_NORMAL);
    limit_label(description, text_width, UI_FONT_NORMAL);

    if (illustrated) {
        lv_obj_t *action = create_block(card, LV_SIZE_CONTENT, compact ? 29 : 34,
                                        display_test ? accent : UI_COLOR_HOME_CARD);
        lv_obj_set_style_radius(action, 7, 0);
        lv_obj_set_style_pad_hor(action, 9, 0);
        lv_obj_set_style_pad_column(action, 7, 0);
        lv_obj_set_style_border_width(action, display_test ? 0 : 1, 0);
        lv_obj_set_style_border_color(action, lv_color_mix(accent, UI_COLOR_HOME_TOUCH_BORDER, LV_OPA_20), 0);
        lv_obj_set_flex_flow(action, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(action, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_color_t action_text = display_test ? UI_COLOR_HOME_CARD : accent;
        create_label(action, display_test ? "Open test" : "Open", action_text, UI_FONT_NORMAL);
        create_label(action, LV_SYMBOL_RIGHT, action_text, UI_FONT_NORMAL);
        ui_launcher_art_attach(card, display_test);
    } else {
        lv_obj_t *arrow = create_label(card, LV_SYMBOL_RIGHT, accent, UI_FONT_NORMAL);
        lv_obj_add_flag(arrow, LV_OBJ_FLAG_IGNORE_LAYOUT);
        lv_obj_align(arrow, LV_ALIGN_TOP_RIGHT, 0, 5);
    }
}

static void create_tile(lv_obj_t *parent, app_screen_id_t id, lv_event_cb_t cb,
                        int32_t width, bool compact, lv_color_t accent)
{
    const launcher_item_t *item = &s_items[id];
    lv_obj_t *card = create_card(parent, id, cb, accent, UI_COLOR_HOME_CARD, 10);
    lv_obj_set_size(card, width, compact ? 69 : 85);
    lv_obj_set_style_pad_all(card, compact ? 8 : 11, 0);
    lv_obj_set_style_pad_column(card, compact ? 7 : 10, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    create_icon(card, item->symbol, accent, compact ? 32 : 40);

    lv_obj_t *text = create_container(card);
    lv_obj_set_size(text, 0, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(text, 1);
    lv_obj_set_flex_flow(text, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(text, 4, 0);
    const lv_font_t *title_font = compact ? UI_FONT_NORMAL : UI_FONT_CARD;
    lv_obj_t *title = create_label(text, item->title, UI_COLOR_HOME_TEXT, title_font);
    limit_label(title, LV_PCT(100), title_font);
    lv_obj_t *subtitle = create_label(text, item->subtitle, UI_COLOR_HOME_MUTED, UI_FONT_NORMAL);
    limit_label(subtitle, LV_PCT(100), UI_FONT_NORMAL);
    create_label(card, LV_SYMBOL_RIGHT, UI_COLOR_HOME_MUTED, UI_FONT_NORMAL);
}

/** @brief 分组标题辅助导航，卡片随可用宽度换行。 */
static void create_group(lv_obj_t *parent, const char *caption, app_screen_id_t first,
                         app_screen_id_t end, lv_event_cb_t cb, int32_t width,
                         int32_t columns, bool compact, lv_color_t accent)
{
    lv_obj_t *group = create_container(parent);
    lv_obj_set_size(group, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(group, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(group, compact ? 6 : 8, 0);

    lv_obj_t *heading = create_container(group);
    lv_obj_set_size(heading, LV_PCT(100), 18);
    lv_obj_set_flex_flow(heading, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(heading, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(heading, 9, 0);
    create_block(heading, 11, 2, accent);
    create_label(heading, caption, UI_COLOR_HOME_TEXT, UI_FONT_NORMAL);
    lv_obj_t *rule = create_block(heading, 0, 1, UI_COLOR_HOME_LINE);
    lv_obj_set_flex_grow(rule, 1);

    lv_obj_t *grid = create_container(group);
    lv_obj_set_size(grid, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    int32_t gap = compact ? 8 : 12;
    lv_obj_set_style_pad_gap(grid, gap, 0);
    int32_t tile_width = (width - gap * (columns - 1)) / columns;
    for (app_screen_id_t id = first; id < end; ++id) {
        create_tile(grid, id, cb, tile_width, compact, accent);
    }
}

lv_obj_t *ui_launcher_create(lv_event_cb_t card_cb)
{
    lv_display_t *display = lv_display_get_default();
    int32_t width = lv_display_get_horizontal_resolution(display);
    int32_t height = lv_display_get_vertical_resolution(display);
    int32_t content_width = width;
    int32_t content_height = height;
#if defined(CONFIG_BSP_PANEL_RGB_H034A04)
    /* 圆屏继续使用圆内安全矩形。 */
    content_width = width * 70 / 100;
    content_height = height * 70 / 100;
#endif
    bool wide = content_width >= 760 && content_width > content_height;
    bool compact = content_width < 900 || content_height < 550;
    int32_t side_pad = compact ? (content_width < 380 ? 12 : 22) : 32;
    int32_t usable_width = content_width - 2 * side_pad;
    bool tall = height > width && usable_width >= 390 && content_height >= 780;

    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, UI_COLOR_HOME_BG, 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);
    lv_obj_set_style_border_width(screen, 0, 0);
    lv_obj_set_style_text_font(screen, UI_FONT_NORMAL, 0);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *content = create_container(screen);
    lv_obj_set_size(content, content_width, content_height);
    lv_obj_center(content);
    lv_obj_set_style_pad_hor(content, side_pad, 0);
    lv_obj_set_style_pad_top(content, compact ? 13 : 20, 0);
    lv_obj_set_style_pad_bottom(content, compact ? 13 : 20, 0);
    lv_obj_set_style_pad_row(content, compact ? 13 : 18, 0);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
    create_header(content, width, height, usable_width, compact);

    /* 滚动局限在功能区，窄屏和圆屏仍可访问全部入口。 */
    lv_obj_t *viewport = create_container(content);
    lv_obj_set_width(viewport, LV_PCT(100));
    lv_obj_set_height(viewport, 0);
    lv_obj_set_flex_grow(viewport, 1);
    lv_obj_set_flex_flow(viewport, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(viewport, compact ? 12 : 17, 0);
    lv_obj_add_flag(viewport, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(viewport, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(viewport, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_bg_color(viewport, UI_COLOR_HOME_LINE, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(viewport, 3, LV_PART_SCROLLBAR);

    lv_obj_t *features = create_container(viewport);
    lv_obj_set_size(features, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(features, LV_FLEX_FLOW_ROW_WRAP);
    int32_t feature_gap = compact ? 11 : 16;
    lv_obj_set_style_pad_gap(features, feature_gap, 0);
    bool pair = usable_width >= 390 && !tall;
    int32_t shared_width = usable_width - feature_gap;
    int32_t display_width = pair ? shared_width * (wide ? 58 : 50) / 100 : usable_width;
    int32_t touch_width = pair ? shared_width - display_width : usable_width;
    bool illustrated = wide || tall;
    int32_t feature_height = illustrated ? (compact ? 162 : 205) : 111;
    create_feature(features, APP_SCREEN_DISPLAY_TEST, card_cb, display_width, feature_height, illustrated, compact);
    create_feature(features, APP_SCREEN_TOUCH, card_cb, touch_width, feature_height, illustrated, compact);

    int32_t columns = wide ? 4 : (usable_width >= 340 ? 2 : 1);
    create_group(viewport, "Connectivity", APP_SCREEN_WIFI, APP_SCREEN_SDCARD,
                 card_cb, usable_width, columns, compact, UI_COLOR_HOME_TEST_ACCENT);
    create_group(viewport, "Tools & info", APP_SCREEN_SDCARD, APP_SCREEN_COUNT,
                 card_cb, usable_width, columns, compact, UI_COLOR_HOME_TOOLS_ACCENT);
    return screen;
}
