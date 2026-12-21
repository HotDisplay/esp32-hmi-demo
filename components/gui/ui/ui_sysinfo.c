/**
 * @file ui_sysinfo.c
 * @brief 展示硬件、显示、内存与固件信息，定期刷新运行状态。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-12-10
 */
#include "ui_sysinfo.h"
#include "ui_common.h"
#include "ui_theme.h"
#include "svc_sysinfo.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { KIB = 1024, MIB = 1024 * KIB };

typedef struct {
    lv_obj_t *value;
    lv_obj_t *bar;
    size_t total;
} heap_meter_t;

typedef struct {
    heap_meter_t internal_heap;
    heap_meter_t psram_heap;
    lv_obj_t *uptime;
    lv_timer_t *timer;
} sysinfo_ui_t;

static lv_obj_t *add_field(lv_obj_t *parent, const char *name, const char *text)
{
    lv_obj_t *row = ui_common_create_flow(parent, LV_FLEX_FLOW_ROW, 8);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_t *label = lv_label_create(row);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_MUTED, 0);
    lv_label_set_text(label, name);

    lv_obj_t *value = lv_label_create(row);
    lv_obj_set_width(value, 0);
    lv_obj_set_flex_grow(value, 1);
    lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_color(value, UI_COLOR_TEXT, 0);
    lv_label_set_text(value, text);
    return value;
}

static void add_model(lv_obj_t *card, const char *model)
{
    lv_obj_t *label = lv_label_create(card);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_style_text_font(label, UI_FONT_HEADING, 0);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT, 0);
    lv_label_set_text(label, model);

    lv_obj_t *line = lv_obj_create(card);
    lv_obj_remove_style_all(line);
    lv_obj_clear_flag(line, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(line, LV_PCT(100), 1);
    lv_obj_set_style_bg_color(line, UI_COLOR_BORDER, 0);
    lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
}

static void add_separator(lv_obj_t *value)
{
    lv_obj_t *row = lv_obj_get_parent(value);
    lv_obj_set_style_border_side(row, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(row, 1, 0);
    lv_obj_set_style_border_color(row, UI_COLOR_BORDER, 0);
    lv_obj_set_style_pad_top(row, 8, 0);
}

static heap_meter_t add_heap_meter(lv_obj_t *card, const char *name, size_t total, lv_color_t color)
{
    lv_obj_t *group = ui_common_create_flow(card, LV_FLEX_FLOW_COLUMN, 7);
    lv_obj_t *value = add_field(group, name, "");
    lv_obj_t *bar = lv_bar_create(group);
    lv_obj_set_size(bar, LV_PCT(100), 8);
    lv_obj_set_style_bg_color(bar, UI_COLOR_SECONDARY, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, color, LV_PART_INDICATOR);
    lv_obj_set_style_radius(bar, LV_RADIUS_CIRCLE, LV_PART_MAIN);
    lv_obj_set_style_radius(bar, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
    return (heap_meter_t){ .value = value, .bar = bar, .total = total };
}

static void set_text_if_changed(lv_obj_t *label, const char *text)
{
    if (strcmp(lv_label_get_text(label), text) != 0) lv_label_set_text(label, text);
}

static void update_heap_meter(const heap_meter_t *meter, size_t free_bytes, bool in_mib)
{
    if (meter->total == 0) {
        set_text_if_changed(meter->value, "Unavailable");
        return;
    }

    char text[48];
    if (in_mib) {
        unsigned free_tenths = ((uint64_t)free_bytes * 10 + MIB / 2) / MIB;
        unsigned total_tenths = ((uint64_t)meter->total * 10 + MIB / 2) / MIB;
        snprintf(text, sizeof(text), "%u.%u / %u.%u MiB free",
                 free_tenths / 10, free_tenths % 10, total_tenths / 10, total_tenths % 10);
    } else {
        snprintf(text, sizeof(text), "%u / %u KiB free",
                 (unsigned)(free_bytes / KIB), (unsigned)(meter->total / KIB));
    }
    set_text_if_changed(meter->value, text);
    int32_t percent = free_bytes >= meter->total ? 100 : (uint64_t)free_bytes * 100 / meter->total;
    lv_bar_set_value(meter->bar, percent, LV_ANIM_OFF);
}

static void update_runtime(sysinfo_ui_t *ui)
{
    sysinfo_runtime_t runtime;
    svc_sysinfo_read_runtime(&runtime);
    update_heap_meter(&ui->internal_heap, runtime.internal_heap_free, false);
    update_heap_meter(&ui->psram_heap, runtime.psram_heap_free, true);
    char uptime[24];
    snprintf(uptime, sizeof(uptime), "%02" PRIu64 ":%02u:%02u", runtime.uptime_s / 3600,
             (unsigned)(runtime.uptime_s / 60 % 60), (unsigned)(runtime.uptime_s % 60));
    set_text_if_changed(ui->uptime, uptime);
}

static void refresh_cb(lv_timer_t *timer)
{
    update_runtime(lv_timer_get_user_data(timer));
}

static void delete_cb(lv_event_t *e)
{
    sysinfo_ui_t *ui = lv_event_get_user_data(e);
    if (ui->timer != NULL) lv_timer_delete(ui->timer);
    free(ui);
}

lv_obj_t *ui_sysinfo_create(lv_event_cb_t back_cb)
{
    lv_obj_t *body;
    lv_obj_t *scr = ui_common_create_page("System Info", back_cb, &body);
    sysinfo_ui_t *ui = calloc(1, sizeof(*ui));
    if (ui == NULL) {
        ui_common_add_text_card(body, "System information unavailable");
        return scr;
    }

    /* 使用内容区域的实际宽度，窄屏与圆屏堆叠卡片并沿用纵向滚动。 */
    lv_obj_update_layout(body);
    bool wide = lv_obj_get_content_width(body) >= 660;
    lv_obj_t *top = wide ? ui_common_create_flow(body, LV_FLEX_FLOW_ROW, 14) : body;
    lv_obj_t *bottom = wide ? ui_common_create_flow(body, LV_FLEX_FLOW_ROW, 14) : body;

    sysinfo_t info;
    svc_sysinfo_get(&info);
    lv_obj_t *hardware = ui_common_create_info_card(top, LV_SYMBOL_SETTINGS, "Hardware");
    lv_obj_t *display = ui_common_create_info_card(top, LV_SYMBOL_IMAGE, "Display & touch");
    lv_obj_t *memory = ui_common_create_info_card(bottom, LV_SYMBOL_SD_CARD, "Memory");
    lv_obj_t *firmware = ui_common_create_info_card(bottom, LV_SYMBOL_FILE, "Firmware");
    if (wide) {
        lv_obj_t *cards[] = { hardware, display, memory, firmware };
        for (uint32_t i = 0; i < sizeof(cards) / sizeof(cards[0]); ++i) {
            lv_obj_set_width(cards[i], 0);
            lv_obj_set_flex_grow(cards[i], 1);
            lv_obj_set_style_min_height(cards[i], i < 2 ? 152 : 214, 0);
        }
    }

    char value[48];
    add_model(hardware, info.chip);
    add_field(hardware, "Board", info.board);
    snprintf(value, sizeof(value), "%u %s / %u MHz", (unsigned)info.cpu_cores,
             info.cpu_cores == 1 ? "core" : "cores", (unsigned)info.cpu_mhz);
    add_field(hardware, "CPU", value);

    add_model(display, info.panel);
    snprintf(value, sizeof(value), "%u x %u / %s", (unsigned)info.width, (unsigned)info.height, info.output);
    add_field(display, "Output", value);
    add_field(display, "Touch config", info.touch);

    lv_obj_set_style_pad_row(memory, 16, 0);
    ui->internal_heap = add_heap_meter(memory, "Internal heap", info.internal_heap_size, UI_COLOR_PRIMARY);
    ui->psram_heap = add_heap_meter(memory, "PSRAM heap", info.psram_heap_size, UI_COLOR_TOUCH_INK);
    snprintf(value, sizeof(value), "%u MB", (unsigned)(info.flash_size / MIB));
    add_separator(add_field(memory, "Flash size", info.flash_size ? value : "Unavailable"));

    lv_obj_set_style_pad_row(firmware, 14, 0);
    lv_obj_t *versions = ui_common_create_flow(firmware, LV_FLEX_FLOW_COLUMN, 7);
    add_field(versions, "App version", info.fw_ver[0] ? info.fw_ver : "Unavailable");
    add_separator(add_field(versions, "ESP-IDF", info.idf_ver));
    add_separator(add_field(versions, "Build time", info.build_time[0] ? info.build_time : "Unavailable"));

    ui->uptime = add_field(firmware, "Uptime", "");
    lv_obj_t *uptime = lv_obj_get_parent(ui->uptime);
    lv_obj_set_height(uptime, 40);
    lv_obj_set_style_bg_color(uptime, UI_COLOR_SECONDARY, 0);
    lv_obj_set_style_bg_opa(uptime, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(uptime, 8, 0);
    lv_obj_set_style_pad_hor(uptime, 11, 0);
    lv_obj_set_style_text_font(ui->uptime, UI_FONT_CARD, 0);
    lv_obj_set_style_text_color(ui->uptime, UI_COLOR_PRIMARY, 0);

    update_runtime(ui);
    ui->timer = lv_timer_create(refresh_cb, 1000, ui);
    lv_obj_add_event_cb(scr, delete_cb, LV_EVENT_DELETE, ui);
    return scr;
}
