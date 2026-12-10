/**
 * @file display_test.h
 * @brief 上电原生显示测试入口，仅供主程序按配置启动。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-10-19
 */
#pragma once
#include "esp_err.h"
#include "esp_lcd_panel_ops.h"

/**
 * @brief 独占面板运行上电原生显示测试。
 *
 * 依次显示纯色、灰阶、彩条和棋盘格，有可用图片时在本轮末尾显示。
 * 每幅画面提交完成后停留约 1 秒，首帧刷新完成后开启背光。
 *
 * @param[in] panel 已初始化并配置了双帧缓冲的 RGB 或 MIPI DPI 面板。
 * @return 资源初始化或刷新失败时返回相应的 ESP-IDF 错误码。正常时持续循环。
 */
esp_err_t display_test_run(esp_lcd_panel_handle_t panel);
