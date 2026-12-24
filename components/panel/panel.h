/**
 * @file panel.h
 * @brief 按配置选择 RGB 或 MIPI DSI 屏参及初始化序列。
 *
 * @copyright Copyright (c) 2026 Hot Display Technology Co.,Ltd
 * @author Lee
 * @date 2026-11-27
 */
#pragma once

#include <stdbool.h>

#include "sdkconfig.h"
#ifdef CONFIG_BSP_PANEL_RGB_H021A04
#include "panel_h021a04.h"
#elif CONFIG_BSP_PANEL_RGB_H034A04
#include "panel_h034a04.h"
#elif CONFIG_BSP_PANEL_RGB_H040A30
#include "panel_h040a30.h"
#elif CONFIG_BSP_PANEL_RGB_H048A02
#include "panel_h048a02.h"
#elif CONFIG_BSP_PANEL_RGB_H050A29
#include "panel_h050a29.h"
#elif CONFIG_BSP_PANEL_RGB_H070A32
#include "panel_h070a32.h"
#elif CONFIG_BSP_PANEL_RGB_H070B26
#include "panel_h070b26.h"

#elif CONFIG_BSP_PANEL_MIPI_H028A29
#include "panel_h028a29.h"
#elif CONFIG_BSP_PANEL_MIPI_H035B16
#include "panel_h035b16.h"
#elif CONFIG_BSP_PANEL_MIPI_H043A8
#include "panel_h043a8.h"
#elif CONFIG_BSP_PANEL_MIPI_H050A11
#include "panel_h050a11.h"
#elif CONFIG_BSP_PANEL_MIPI_H050A23
#include "panel_h050a23.h"
#elif CONFIG_BSP_PANEL_MIPI_H055A01
#include "panel_h055a01.h"
#elif CONFIG_BSP_PANEL_MIPI_H055A05
#include "panel_h055a05.h"
#elif CONFIG_BSP_PANEL_MIPI_H070A23
#include "panel_h070a23.h"
#elif CONFIG_BSP_PANEL_MIPI_H070A27
#include "panel_h070a27.h"
#else
#error "No panel selected! Run: idf.py menuconfig -> Display Selection"
#endif
