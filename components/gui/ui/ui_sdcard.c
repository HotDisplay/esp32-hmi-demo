/**
 * @file ui_sdcard.c
 * @brief 在 SD Card 页面展示挂载状态、容量和文件列表。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-12-10
 */
#include "ui_sdcard.h"
#include "ui_common.h"
#include "svc_storage.h"

#include <stdio.h>

/* 定时刷新回调：显示后台查询结果，并请求下次更新 */
static void refresh_cb(lv_timer_t *timer)
{
    lv_obj_t *lbl = (lv_obj_t *)lv_timer_get_user_data(timer);

    storage_info_t info;
    storage_filelist_t files;
    bool ready = svc_storage_get_snapshot(&info, &files);
    svc_storage_request_refresh();

    char buf[512];
    if (!ready) {
        snprintf(buf, sizeof(buf), "SD Card: Reading ...");
    } else if (!info.mounted) {
        snprintf(buf, sizeof(buf), "SD Card: Not mounted\n\nInsert SD card");
    } else {
        int off = snprintf(buf, sizeof(buf),
                           "SD Card: Mounted\n"
                           "Total: %llu MB   Free: %llu MB\n\n"
                           "Files:\n",
                           (unsigned long long)(info.total_bytes / 1024 / 1024),
                           (unsigned long long)(info.free_bytes / 1024 / 1024));

        if (files.count == 0) {
            off += snprintf(buf + off, sizeof(buf) - off, "  (empty)");
        }
        for (int i = 0; i < files.count && off < (int)sizeof(buf); i++) {
            off += snprintf(buf + off, sizeof(buf) - off, "  %s\n", files.names[i]);
        }
    }
    lv_label_set_text(lbl, buf);
}

static void delete_cb(lv_event_t *e)
{
    lv_timer_delete((lv_timer_t *)lv_event_get_user_data(e));
}

lv_obj_t *ui_sdcard_create(lv_event_cb_t back_cb)
{
    lv_obj_t *body;
    lv_obj_t *scr = ui_common_create_page("SD Card", back_cb, &body);

    if (svc_storage_init() != ESP_OK) {
        ui_common_add_placeholder(scr, "SD Card: Query task unavailable");
        return scr;
    }

    lv_obj_t *lbl = ui_common_add_text_card(body, "");
    lv_obj_set_style_text_line_space(lbl, 4, 0);

    /* 每 1 秒请求后台查询；页面删除后停止请求。 */
    lv_timer_t *timer = lv_timer_create(refresh_cb, 1000, lbl);
    lv_obj_add_event_cb(scr, delete_cb, LV_EVENT_DELETE, timer);
    refresh_cb(timer);   /* 立即刷新一次 */

    return scr;
}
