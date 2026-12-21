/**
 * @file ui_ethernet.c
 * @brief 在以太网页面显示链路状态和地址信息。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-12-10
 */
#include "ui_ethernet.h"
#include "ui_common.h"
#include "svc_net.h"
#include "bsp.h"

#include <stdio.h>

/* 定时刷新回调：读链路状态 / IP 并更新 label */
static void refresh_cb(lv_timer_t *timer)
{
    lv_obj_t *lbl = (lv_obj_t *)lv_timer_get_user_data(timer);
    net_status_t st;
    svc_net_get_status(&st);

    char buf[128];
    if (!BSP_HAS_ETHERNET) {
        snprintf(buf, sizeof(buf), "Ethernet is unsupported on this board");
    } else if (!BSP_ETHERNET_ENABLED) {
        snprintf(buf, sizeof(buf), "Ethernet is disabled in this build");
    } else if (st.init_result == ESP_ERR_NOT_FINISHED) {
        snprintf(buf, sizeof(buf), "Starting Ethernet ...");
    } else if (st.init_result != ESP_OK) {
        snprintf(buf, sizeof(buf), "Ethernet startup failed (%s)", esp_err_to_name(st.init_result));
    } else if (!st.link_up) {
        snprintf(buf, sizeof(buf), "Link: Down\n\nCheck network cable");
    } else if (!st.has_ip) {
        snprintf(buf, sizeof(buf), "Link: Up\n\nIP: obtaining ...");
    } else {
        snprintf(buf, sizeof(buf),
                 "Link: Up\n\n"
                 "IP:       %s\n"
                 "Gateway:  %s\n"
                 "Netmask:  %s",
                 st.ip, st.gw, st.netmask);
    }
    lv_label_set_text(lbl, buf);
}

static void delete_cb(lv_event_t *e)
{
    lv_timer_delete((lv_timer_t *)lv_event_get_user_data(e));
}

lv_obj_t *ui_ethernet_create(lv_event_cb_t back_cb)
{
    lv_obj_t *body;
    lv_obj_t *scr = ui_common_create_page("Ethernet", back_cb, &body);
    lv_obj_t *lbl = ui_common_add_text_card(body, "");

    /* 每 1 秒刷新一次。DHCP 异步拿到 IP，故需定时刷新；链路状态也可能变化。 */
    lv_timer_t *timer = lv_timer_create(refresh_cb, 1000, lbl);
    lv_obj_add_event_cb(scr, delete_cb, LV_EVENT_DELETE, timer);
    refresh_cb(timer);   /* 立即刷新一次，避免首屏空白 */

    return scr;
}
