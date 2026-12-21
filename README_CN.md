# HOTLCD ESP32 HMI Demo

**ESP32-P4 / ESP32-S3 · ESP-IDF · LVGL · MIPI DSI · RGB LCD**

*一套框架，多种显示屏，更高效的开发体验。*

[![ESP32-P4](https://img.shields.io/badge/ESP32-P4-E7352C)](https://www.espressif.com/en/products/socs/esp32-p4)
[![ESP32-S3](https://img.shields.io/badge/ESP32-S3-E7352C)](https://www.espressif.com/en/products/socs/esp32-s3)
[![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v6.0-0078D4)](https://github.com/espressif/esp-idf)
[![LVGL](https://img.shields.io/badge/GUI-LVGL-168A72)](https://github.com/lvgl/lvgl)
![MIPI DSI](https://img.shields.io/badge/Display-MIPI%20DSI-465D85)
![RGB LCD](https://img.shields.io/badge/Display-RGB%20LCD-465D85)
[![GitHub stars](https://img.shields.io/github/stars/HotDisplay/esp32-hmi-demo?style=flat)](https://github.com/HotDisplay/esp32-hmi-demo/stargazers)

[English](README.md) | **简体中文**

HOTLCD ESP32 HMI Demo 是基于 ESP-IDF 和 LVGL 的可配置显示屏评估与 HMI 开发工程，帮助开发者快速点亮 RGB / MIPI DSI 显示屏，评估触摸及板载外设，并在现有图形应用基础上开发自己的嵌入式 HMI 产品。

| ESP32 平台 | LCD 屏幕配置 | 触摸控制器 | 显示接口 |
| :---: | :---: | :---: | :---: |
| **2** | **14** | **3** | **2** |

[快速开始](#快速开始) · [支持的硬件](#支持的硬件) · [HMI 功能](#hmi-功能) · [二次开发指南](#二次开发指南) · [HOTLCD 官网](https://cn.display-lcd.com)

<!-- 后续可在此添加经过实物验证的运行照片及演示 GIF。 -->

## 核心特性

- **多平台支持：** ESP32-S3 RGB LCD，以及 ESP32-P4 RGB LCD / MIPI DSI。
- **多屏幕适配：** 14 种可选屏幕配置，涵盖横屏、竖屏和圆屏。
- **LVGL HMI：** 提供显示测试、触摸画线及板载外设交互演示。
- **触摸支持：** GT911、AXS15260D、ST7123（In-cell）。
- **显示评估：** 纯色、灰阶、彩条、棋盘格、自定义测试图片及不依赖 LVGL 的原生 LCD 测试模式。
- **背光控制：** PWM 亮度调节。
- **外设演示：** Wi-Fi、以太网、SD 卡、CSI 摄像头，具体取决于板型。
- **灵活配置：** 通过 `menuconfig` 独立选择板型、显示屏和触摸控制器。

## 支持的硬件

### 开发板

| 板型 | 主控 | 显示接口 | 其他外设 |
| --- | --- | --- | --- |
| HTM-H050A29-ESP-A01_V0 | ESP32-S3 | RGB 16-bit | 原生 Wi-Fi、触摸 |
| ESP32P4-DEMO-A02_V0 | ESP32-P4 | RGB 16-bit、MIPI DSI | C6 Wi-Fi、以太网、SD 卡、CSI 摄像头、触摸 |

引脚定义位于 [`components/bsp/boards/`](components/bsp/boards/)。

### LCD 屏幕型号

| 接口 | 型号 | 分辨率 |
| --- | --- | --- |
| RGB | H021A04 | 540 × 540 |
| RGB | H034A04（圆屏） | 800 × 800 |
| RGB | H048A02 | 480 × 1120 |
| RGB | H050A29 | 800 × 480 |
| RGB | H070A32 | 800 × 480 |
| RGB | H070B26 | 1024 × 600 |
| MIPI DSI | H028A29 | 540 × 540 |
| MIPI DSI | H035B16 | 640 × 480 |
| MIPI DSI | H043A8 | 480 × 800 |
| MIPI DSI | H050A11 | 480 × 854 |
| MIPI DSI | H055A01 | 720 × 1280 |
| MIPI DSI | H055A05 | 720 × 1280 |
| MIPI DSI | H070A23 | 1024 × 600 |
| MIPI DSI | H070A27 | 1080 × 1080 |

> 上表为软件可选配置，不代表所有板型与屏幕的组合均兼容或已经过实物验证。连接前请核对 FPC 引脚、电源及所需转接板；菜单中的屏幕选项仅负责选择驱动参数。

## HMI 功能

关闭原生 LCD 测试后，启动进入功能菜单。点击卡片进入页面，点击 `Back` 返回。

| 页面 | 使用说明 |
| --- | --- |
| Display Test | 自动循环或手动切换测试图案和可选图片，支持暂停、继续及 PWM 亮度调节 |
| Touch | 画线及 X/Y 坐标显示；`Clear` 清空，保留真实采样轨迹，不做曲线平滑 |
| Wi-Fi | 扫描、连接和断开无线网络，查看 IP、信号强度 |
| Ethernet | 链路状态、IP、网关和掩码，支持 DHCP |
| SD Card | 挂载状态、容量和根目录文件列表 |
| CSI Camera | 自动检测及预览摄像头，暂停、恢复及重新检测（DEMO-A02，需启用 CSI） |
| System Info | 板型、芯片、固件、IDF 版本、分辨率和内存信息 |
| USB Device | 页面占位，尚未实现 |
| USB Host | 页面占位，尚未实现 |
| About | 公司标识、业务简介、官网、邮箱、固件版本和版权信息 |

当前界面使用英文字体，中文 SSID 等内容可能无法完整显示。外设可用性取决于板型及配置。

## 快速开始

通过[隔离构建预设](profiles/README_CN.md)可复现 S3 RGB、P4 RGB 和 P4 MIPI 的 HMI 或原生验屏构建。

### 1. 准备环境

- 安装并激活 **ESP-IDF v6.0** 开发环境。
- 使用带 PSRAM、Flash 容量至少 8 MB 的对应板型，连接匹配的显示屏。
- 首次编译需要联网下载组件；Flash / PSRAM 容量、类型和频率应与实际硬件一致。
- `main/images/` 中有测试图片时，在 ESP-IDF Python 环境安装 Pillow：

```bash
python -m pip install Pillow
```

### 2. 下载、配置、编译及烧录

```bash
git clone https://github.com/HotDisplay/esp32-hmi-demo.git
cd esp32-hmi-demo
idf.py set-target esp32p4
idf.py menuconfig
idf.py build
idf.py -p COM3 flash monitor
```

ESP32-S3 板将目标设置为 `idf.py set-target esp32s3`。将 `COM3` 替换为实际串口；退出监视器使用 `Ctrl+]`。切换目标芯片会重新生成 `sdkconfig`，需要重新确认板型、屏幕和触摸配置。

### 3. 选择板型、屏幕和触摸

在 `idf.py menuconfig` 中设置：

| 菜单 | 配置内容 |
| --- | --- |
| `BSP Board Selection → Board Select` | 选择实际板型 |
| `Display Selection → Display Interface` | 选择 RGB 或 MIPI DSI |
| `Display Selection → RGB LCD Panel / MIPI DSI LCD Panel` | 选择屏幕型号 |
| `Touch Selection → Enable Touch Panel` | 有触摸时启用，默认关闭 |
| `Touch Selection → Touch Controller` | 选择 GT911、AXS15260D 或 ST7123 (In-cell) |
| `Display Test Demo → Run native LCD test instead of LVGL` | 开启时运行原生 LCD 测试；关闭时运行 HMI |

显示屏和触摸驱动分别选择。例如 H028A29 可搭配 GT911 或 AXS15260D，切换屏幕型号不会自动切换触摸驱动。ST7123 使用板级触摸 I²C 总线（地址 `0x55`，时钟 100 kHz），复位和中断分别接 BSP 的触摸 RST（低有效）和 INT（下降沿触发）。烧录后可从开机日志的 `Board`、`Panel`、`Screen` 确认配置。

## 显示屏测试

### LVGL 模式

首页 `Display Test` 使用 LVGL 显示测试画面，与 RGB / MIPI 的现有刷新同步机制共用显示通道。点击 `Start Test` 自动循环，或点击 `Manual Test` 手动测试；测试期间隐藏界面和性能统计。轻点测试画面暂停并显示控制栏，再次轻点隐藏控制栏并保持暂停。

| 控件 | 功能 |
| --- | --- |
| `Prev` / `Next` | 切换上一项 / 下一项，保持手动停留 |
| `Play` | 隐藏控制栏并恢复每秒自动循环 |
| `Hide` | 隐藏控制栏，保持暂停 |
| `Stop` | 结束测试并回到控制页 |
| `Brightness` | PWM 亮度调节（0–100%），调整值保留到本次运行结束 |

RGB 模式进入测试页时将图片预加载到 PSRAM，内存不足时跳过图片并打印日志。

### 原生 LCD 模式

启用 `Display Test Demo → Run native LCD test instead of LVGL`，从启动直接进入原生测试，不启动 HMI 或触摸。GUI 自动模式和原生模式按相同顺序循环，每个画面显示 **1 秒**：

**红 → 绿 → 蓝 → 白 → 16 级灰阶 → 16 色彩条 → 黑白棋盘格 → 图片（可选）**

灰阶和彩条在横屏上显示竖条，在竖屏上显示横条。灰阶从黑到白；彩条包含 RGB 基色、青／品红／黄及橙、紫等过渡色，并保留黑白灰。棋盘格为 32×32 像素的黑白正方形，边缘不足一格时裁切。手动控制仅用于 GUI，原生模式保持自动循环。

### 自定义测试图片

在 [`main/images/`](main/images/) 中放置一张 `test.png`、`test.jpg`、`test.jpeg` 或 `test.bmp`，仅保留一张。建议使用与屏幕相同的分辨率，尺寸不同时会拉伸到全屏；未放图片时自动跳过。

```bash
python -m pip install Pillow
idf.py build flash
```

添加、更换、删除图片或切换屏幕后，需重新编译并完整烧录，以更新 `lcd_image` 图片分区。只烧录应用 bin 不会更新图片。关闭原生测试选项后恢复 HMI。

## 外设配置

### 无线网络

S3 使用内置 Wi-Fi；P4 通过 `esp_wifi_remote 1.5.1` 和 `esp_hosted 2.12.3` 使用板载 C6。应用统一调用标准 `esp_wifi_*` API，无需单独启用 Wi-Fi Demo 开关。

首次进入 Wi-Fi 页面时启动无线服务，尝试连接 [`components/wifi/wifi_init.c`](components/wifi/wifi_init.c) 中 `ESP_WIFI_SSID` / `ESP_WIFI_PASS` 定义的默认网络。请勿将真实网络凭据提交至公开仓库。

切换网络时，先点击 `Disconnect`，再点击 `Scan`，选择网络、输入密码后点击 `Connect`。隐藏网络可直接填写 SSID；开放网络的密码留空。支持 2.4 GHz 开放网络及 WPA2 / WPA3 Personal。退出页面后保持连接；GUI 输入的网络信息仅在本次运行中使用，重启后恢复代码中的默认网络。

#### P4 与 C6 配置

C6 需烧录与 P4 配套的 **Hosted 2.12.3 SDIO 固件**。DEMO-A02 默认使用 SDMMC Slot 1、4-bit、20 MHz：

| 信号 | P4 引脚（BSP_SD2） | C6 引脚 |
| --- | --- | --- |
| CLK | GPIO47 | GPIO19 |
| CMD | GPIO46 | GPIO18 |
| D0 / D1 | GPIO48 / GPIO49 | GPIO20 / GPIO21 |
| D2 / D3 | GPIO50 / GPIO51 | GPIO22 / GPIO23 |
| 复位 | IO 扩展器 P00 | EN |

配置入口为 `Component config → ESP-Hosted`，默认值位于 [`sdkconfig.defaults.esp32p4`](sdkconfig.defaults.esp32p4)。P00 复位由工程附带的组件补丁支持，需保持 Hosted 主机深睡眠功能关闭。

在已激活的 ESP-IDF 终端中，先完成 P4 工程编译以下载依赖，再从工程根目录生成并烧录 C6 固件：

```powershell
python tools/build_c6_hosted.py
cd build/c6_hosted_2_12_3
idf.py -B out -p COM7 flash
cd ../..
```

将 `COM7` 替换为 C6 的串口，并将 C6 置于下载模式。脚本按 C6 的 4 MB Flash 配置构建。使用独立烧录工具时，可将 `build/c6_hosted_2_12_3/out/esp_hosted_2.12.3_esp32c6_sdio_stream.bin` 从地址 `0x0` 烧录。已有配套固件时无需重复烧录 C6，回到工程根目录烧录 P4 即可。

### 以太网

在支持的板型上连接网线，通过 Ethernet 页面查看链路状态及 DHCP 获取的 IP 信息。

### CSI 摄像头（ESP32P4-DEMO-A02_V0）

DEMO-A02 支持官方 EV Board 配套的 **SC2336 / OV5647** 摄像头，进入页面后自动检测型号。在 `CSI Camera Demo → Enable CSI camera preview` 中启用，需要 PSRAM。

DEMO-A02 的摄像头与触摸共用 I2C0：**SDA = GPIO27，SCL = GPIO26**。摄像头接到板上的 CSI 接口，供电和差分线按模块定义连接。

`Pause` 冻结预览，`Resume` 恢复，`Restart` 停止当前会话并重新检测摄像头，`Back` 返回主页并释放摄像头资源。未检测到摄像头或采集超时时，页面显示错误，串口 `CSI_CAMERA` 日志提供具体信息。

### SD 卡

DEMO-A02 使用 BSP_SD1 / SDMMC Slot 0，挂载目录为 `/sdcard`，与 C6 的 Slot 1 分开。启用 SD 卡初始化，插入 FAT 格式的 SD 卡并重启。`main/main.c` 在启动时调用 `sdcard_init()` 挂载 SD 卡，SD Card 页面只查询挂载状态和文件。当前 S3 板型未定义 SD 卡引脚，不提供该功能。

## 二次开发指南

| 目录 / 文件 | 用途 |
| --- | --- |
| [`main/main.c`](main/main.c) | 应用启动和外设初始化顺序 |
| [`components/bsp/boards/`](components/bsp/boards/) | 板型引脚定义 |
| [`components/panel/panels/`](components/panel/panels/) | 屏幕分辨率、时序及 MIPI 初始化命令（`rgb/`、`dsi/`） |
| [`components/display/`](components/display/)、[`components/touch/`](components/touch/) | 显示和触摸驱动 |
| [`components/gui/app/`](components/gui/app/) | 页面导航 |
| [`components/gui/ui/`](components/gui/ui/) | 页面、主题和控件 |
| [`components/gui/service/`](components/gui/service/) | Wi-Fi、摄像头、网络、存储等服务 |
| [`components/gui/lv_init.c`](components/gui/lv_init.c) | LVGL 显示与触摸接入 |
| `components/wifi/`、`ethernet/`、`sdcard/` | 外设初始化 |
| [`main/CMakeLists.txt`](main/CMakeLists.txt) | 显示测试图片生成和分区烧录 |
| [`cmake/patches/`](cmake/patches/) | LVGL、C6 复位和 ST7123 的兼容补丁 |

新增屏幕时，在 `components/panel/panels/` 添加参数文件，并更新 `components/panel/panel.h` 和 `components/display/Kconfig.projbuild` 中的选择项。屏幕参数不绑定触摸芯片。

新增页面时，在 `components/gui/ui/` 实现界面，在 `service/` 封装硬件操作，并更新 `app/`、`ui/ui_launcher.c` 和 `components/gui/CMakeLists.txt`。

LVGL 使用 Registry 的 `esp_lvgl_port`，依赖版本由 `dependencies.lock` 固定。其他任务调用 LVGL API 时使用 `lvgl_port_lock(0)` / `lvgl_port_unlock()`。编译时通过 Git 将适用的补丁应用到 `build/` 下的源码副本。升级相关依赖时，请核对 `cmake/patches/` 中的改动。

## 常见问题及技术支持

- **编译失败：** 核对 ESP-IDF 版本、组件下载情况、Pillow（有测试图片时）、目标芯片及内存配置。
- **屏幕不亮：** 核对启动日志中的板型、屏幕、分辨率及显示接口，检查 FPC、电源和转接板的兼容性。
- **触摸无响应：** 检查触摸是否启用及控制器型号是否与实物一致。
- **P4 Wi-Fi 不可用：** 核对配套 C6 Hosted 固件和 SDIO 配置。

技术问题或可复现 BUG 可通过 [GitHub Issues](https://github.com/HotDisplay/esp32-hmi-demo/issues) 反馈，请附板型、屏幕型号、目标芯片、ESP-IDF 版本、配置、复现步骤及相关串口日志，提交前移除密码等敏感信息。

## 关于 HOTLCD

深圳市鑫洪泰电子科技有限公司 · HOTLCD，提供 LCD 显示屏及显示模组方案。产品规格书、评估硬件及定制需求可通过以下渠道联系。

[产品官网](https://cn.display-lcd.com) · [GitHub](https://github.com/HotDisplay) · [lcd@hotlcd.com](mailto:lcd@hotlcd.com)

整理本说明时，仓库尚无统一的 LICENSE 文件。公开源码本身不代表授予通用再分发或商业使用许可，适用授权条款请联系 HOTLCD 确认。
