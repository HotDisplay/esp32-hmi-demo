/**
 * @file ui_launcher_art.c
 * @brief 绘制浅色首页的正视验屏模组、网格和触摸轨迹。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-12-10
 */
#include "ui_launcher_art.h"
#include "ui_theme.h"

#include <stdint.h>

static void draw_card_grid(lv_layer_t *layer, const lv_area_t *card, lv_color_t accent)
{
    const int32_t step = 16;
    const int32_t left = card->x1 + lv_area_get_width(card) / 2;
    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = accent;
    line.opa = LV_OPA_10;

    for (int32_t x = left; x < card->x2 - 7; x += step) {
        line.p1 = (lv_point_precise_t) { x, card->y1 + 5 };
        line.p2 = (lv_point_precise_t) { x, card->y2 - 5 };
        lv_draw_line(layer, &line);
    }
    for (int32_t y = card->y1 + step; y < card->y2 - 7; y += step) {
        line.p1 = (lv_point_precise_t) { left, y };
        line.p2 = (lv_point_precise_t) { card->x2 - 5, y };
        lv_draw_line(layer, &line);
    }
}

static void draw_frame(lv_layer_t *layer, const lv_area_t *area, uint32_t background, uint32_t border)
{
    lv_draw_rect_dsc_t frame;
    lv_draw_rect_dsc_init(&frame);
    frame.bg_color = lv_color_hex(background);
    frame.border_width = 1;
    frame.border_color = lv_color_hex(border);
    frame.radius = 9;
    lv_draw_rect(layer, &frame, area);
}

/** @brief 绘制正视模组，上方彩条，下方灰阶。 */
static void draw_display(lv_layer_t *layer, const lv_area_t *area)
{
    static const uint32_t colors[] = { 0xEBEBEA, 0xE7CE59, 0x56D2CF, 0x69CF83, 0xB985CC, 0xDA6A69, 0x587FCA };
    static const uint32_t grays[] = { 0x111B24, 0x3D4851, 0x626C74, 0x879199, 0xACB4B9, 0xCDD2D6, 0xEEF0F0 };
    const int32_t inset = lv_area_get_width(area) >= 190 ? 8 : 6;
    const int32_t width = lv_area_get_width(area) - 2 * inset;
    const int32_t x = area->x1 + inset;
    const int32_t top = area->y1 + inset;
    const int32_t bottom = area->y2 - inset;
    const int32_t split = top + (bottom - top + 1) * 4 / 5;
    const int32_t count = sizeof(colors) / sizeof(colors[0]);
    const lv_area_t bezel = { area->x1 - 5, area->y1 - 5, area->x2 + 5, area->y2 + 5 };
    draw_frame(layer, &bezel, 0xE2F3FA, 0xB4D3E2);
    draw_frame(layer, area, 0x142B39, 0x46788C);

    lv_draw_rect_dsc_t bar;
    lv_draw_rect_dsc_init(&bar);
    for (int32_t i = 0; i < count; ++i) {
        lv_area_t band = { x + i * width / count, top, x + (i + 1) * width / count - 1, split - 1 };
        bar.bg_color = lv_color_hex(colors[i]);
        lv_draw_rect(layer, &bar, &band);
        band.y1 = split;
        band.y2 = bottom;
        bar.bg_color = lv_color_hex(grays[i]);
        lv_draw_rect(layer, &bar, &band);
    }

    int32_t center = area->x1 + lv_area_get_width(area) / 2;
    lv_area_t mark = { center - 11, area->y2 - 4, center + 11, area->y2 - 3 };
    bar.bg_color = lv_color_hex(0xA7BFCA);
    bar.radius = 1;
    lv_draw_rect(layer, &bar, &mark);
}

/** @brief 绘制平滑的触摸示意线和末端接触环。 */
static void draw_touch(lv_layer_t *layer, const lv_area_t *area)
{
    /* 双峰波形采用 164x140 的参考坐标，每隔三点绘制一个标记。 */
    static const lv_point_t trace[] = {
        { 16, 90 }, { 20, 82 }, { 24, 73 }, { 28, 63 }, { 32, 56 },
        { 36, 51 }, { 40, 49 }, { 44, 52 }, { 48, 58 }, { 51, 67 },
        { 55, 77 }, { 59, 86 }, { 63, 94 }, { 67, 97 }, { 71, 97 },
        { 75, 93 }, { 79, 85 }, { 83, 75 }, { 87, 65 }, { 91, 56 },
        { 95, 50 }, { 99, 47 }, { 103, 50 }, { 107, 56 }, { 111, 65 },
        { 114, 75 }, { 118, 85 }, { 122, 94 }, { 126, 99 }, { 130, 99 },
        { 134, 95 }, { 138, 88 }, { 142, 77 }, { 146, 66 },
    };
    const size_t count = sizeof(trace) / sizeof(trace[0]);
    const int32_t width = lv_area_get_width(area);
    const int32_t height = lv_area_get_height(area);
    lv_point_precise_t points[sizeof(trace) / sizeof(trace[0])];
    for (size_t i = 0; i < count; ++i) {
        points[i].x = area->x1 + trace[i].x * (width - 1) / 163;
        points[i].y = area->y1 + trace[i].y * (height - 1) / 139;
    }
    const int32_t contact_x = (int32_t)points[count - 1].x;
    const int32_t contact_y = (int32_t)points[count - 1].y;
    draw_frame(layer, area, 0xF6FCF8, 0xB9DBCB);

    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = lv_color_hex(0x98C4AE);
    line.opa = LV_OPA_70;
    line.dash_width = 1;
    line.dash_gap = 11;
    for (int32_t x = area->x1 + 11; x <= area->x2 - 9; x += 13) {
        line.p1 = (lv_point_precise_t) { x, area->y1 + 11 };
        line.p2 = (lv_point_precise_t) { x, area->y2 - 10 };
        lv_draw_line(layer, &line);
    }

    line.opa = LV_OPA_40;
    line.dash_width = 2;
    line.dash_gap = 4;
    line.p1 = (lv_point_precise_t) { contact_x, area->y1 + 10 };
    line.p2 = (lv_point_precise_t) { contact_x, area->y2 - 10 };
    lv_draw_line(layer, &line);
    line.p1 = (lv_point_precise_t) { area->x1 + 10, contact_y };
    line.p2 = (lv_point_precise_t) { area->x2 - 10, contact_y };
    lv_draw_line(layer, &line);

    line.color = lv_color_hex(0x278063);
    line.points = points;
    line.point_cnt = (int32_t)count;
    line.dash_width = 0;
    line.dash_gap = 0;
    line.width = 2;
    line.opa = LV_OPA_COVER;
    line.round_start = 1;
    line.round_end = 1;
    /* LVGL 在创建绘图任务时复制点数组。 */
    lv_draw_line(layer, &line);

    lv_draw_rect_dsc_t dot;
    lv_draw_rect_dsc_init(&dot);
    dot.bg_color = lv_color_hex(0x50A788);
    dot.radius = LV_RADIUS_CIRCLE;
    for (size_t i = 0; i < count; i += 3) {
        const int32_t x = (int32_t)points[i].x;
        const int32_t y = (int32_t)points[i].y;
        lv_area_t marker = { x - 1, y - 1, x + 1, y + 1 };
        lv_draw_rect(layer, &dot, &marker);
    }

    lv_area_t ring = { contact_x - 7, contact_y - 7, contact_x + 7, contact_y + 7 };
    dot.bg_color = lv_color_hex(0x9DC955);
    dot.bg_opa = LV_OPA_20;
    dot.border_color = lv_color_hex(0x5B963C);
    dot.border_width = 1;
    lv_draw_rect(layer, &dot, &ring);
}

static void draw_feature_art(lv_event_t *event)
{
    lv_obj_t *card = lv_event_get_target_obj(event);
    lv_layer_t *layer = lv_event_get_layer(event);
    bool display_test = (uintptr_t)lv_event_get_user_data(event) != 0;
    lv_area_t bounds;
    lv_obj_get_coords(card, &bounds);
    int32_t width = lv_area_get_width(&bounds);
    int32_t height = lv_area_get_height(&bounds);
    bool compact = height < 190;
    lv_color_t accent = display_test ? UI_COLOR_HOME_TEST_ACCENT : UI_COLOR_HOME_TOUCH_ACCENT;
    draw_card_grid(layer, &bounds, accent);

    int32_t width_percent = display_test ? (compact ? 37 : 43) : 42;
    int32_t max_width = display_test ? (height - 40) * 7 / 4 : (height - 40) * 7 / 6;
    int32_t art_width = LV_MIN(width * width_percent / 100, max_width);
    int32_t art_height = display_test ? art_width * 4 / 7 : art_width * 6 / 7;
    int32_t right = bounds.x2 - (compact ? 16 : 23);
    int32_t top = bounds.y1 + (height - art_height) / 2;
    lv_area_t art = { right - art_width + 1, top, right, top + art_height - 1 };
    if (display_test) {
        draw_display(layer, &art);
    } else {
        draw_touch(layer, &art);
    }
}

void ui_launcher_art_attach(lv_obj_t *card, bool display_test)
{
    lv_obj_add_event_cb(card, draw_feature_art, LV_EVENT_DRAW_MAIN, (void *)(uintptr_t)display_test);
}
