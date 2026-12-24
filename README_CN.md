# HOTLCD ESP32 HMI Demo

**ESP32-P4 / ESP32-S3 · ESP-IDF · LVGL · MIPI DSI · RGB LCD**

[![ESP32-P4](https://img.shields.io/badge/ESP32-P4-E7352C)](https://www.espressif.com/en/products/socs/esp32-p4)
[![ESP32-S3](https://img.shields.io/badge/ESP32-S3-E7352C)](https://www.espressif.com/en/products/socs/esp32-s3)
[![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v6.0-0078D4)](https://github.com/espressif/esp-idf)
[![LVGL](https://img.shields.io/badge/GUI-LVGL-168A72)](https://github.com/lvgl/lvgl)
![MIPI DSI](https://img.shields.io/badge/Display-MIPI%20DSI-465D85)
![RGB LCD](https://img.shields.io/badge/Display-RGB%20LCD-465D85)
[![GitHub stars](https://img.shields.io/github/stars/HotDisplay/esp32-hmi-demo?style=flat)](https://github.com/HotDisplay/esp32-hmi-demo/stargazers)

[English](README.md) | **简体中文**

HOTLCD ESP32 HMI Demo 是基于 ESP-IDF 和 LVGL 的可配置显示屏评估与 HMI 开发工程，帮助开发者快速点亮 RGB / MIPI DSI 显示屏，评估触摸及板载外设，并在现有图形应用基础上开发自己的嵌入式 HMI 产品。

[快速开始](#快速开始) · [支持的硬件](#支持的硬件) · [显示屏测试](#显示屏测试) · [HMI 功能](#hmi-功能) · [开发自己的应用](#开发自己的应用) · [常见问题](#常见问题及技术支持)

## 选择你的使用方式

| 我想做什么 | 推荐方式 |
| --- | --- |
| 快速点亮屏幕、检查颜色和图片 | 原生 LCD 验屏模式（无需运行 LVGL 或触摸） |
| 评估触摸、背光、网络、存储、摄像头 | 官方 LVGL HMI Demo |
| 开发自己的产品 UI | 复用现有 BSP、Display、Touch 和 LVGL 初始化接口，使用最小应用示例 |
| 使用预设硬件快速构建或回归验证 | 隔离构建预设（可选） |

当前支持 ESP32-S3 的 RGB 并口，以及 ESP32-P4 的 RGB 并口和 MIPI DSI。触摸驱动可独立选择 GT911、AXS15260D 或 ST7123（In-cell）。外设功能取决于板型、构建配置与实际连接。

## 快速开始

普通客户直接使用 ESP-IDF 的 `idf.py` 即可；不需要安装额外构建工具，也不需要使用隔离工作区。

### 1. 准备环境

- 安装并激活 **ESP-IDF v6.0.0** 及配套工具链、Python、CMake 和 Ninja。该版本与工程的 P4 显示补丁匹配。参阅 [Espressif 安装指南](https://docs.espressif.com/projects/esp-idf/zh_CN/v6.0/esp32p4/get-started/)。
- 安装 Git，用于克隆和应用构建补丁。首次构建可能需要下载组件。请使用板上的烧录口和支持数据传输的 USB 线。
- 仓库自带测试图片。保留或替换图片时，在已激活的 ESP-IDF Python 环境安装 Pillow。

```bash
python -m pip install Pillow
```

### 2. 下载、配置、编译及烧录

```bash
git clone https://github.com/HotDisplay/esp32-hmi-demo.git
cd esp32-hmi-demo
idf.py --version
idf.py set-target esp32p4
idf.py menuconfig
idf.py build
idf.py -p COM3 flash monitor
```

ESP32-S3 板将目标设置为 `idf.py set-target esp32s3`。将 `COM3` 替换为主控板的串口，例如 Linux 上的 `/dev/ttyUSB0`。烧录前关闭占用该串口的其他终端。退出监视器使用 `Ctrl+]`。切换目标芯片会重新生成 `sdkconfig`，需要重新确认板型、屏幕和触摸配置。

### 3. 选择板型、屏幕和触摸

在 `idf.py menuconfig` 中设置：

| 菜单 | 配置内容 |
| --- | --- |
| `BSP Board Selection → Board Select` | 选择实际板型 |
| `Display Selection → Display Interface` | 选择 RGB 或 MIPI DSI |
| `Display Selection → RGB refresh strategy` | RGB 时选择刷新策略，见下表 |
| `Display Selection → RGB LCD Panel / MIPI DSI LCD Panel` | 选择屏幕型号 |
| `Touch Selection → Enable Touch Panel` | 有触摸时启用，默认关闭 |
| `Touch Selection → Touch Controller` | 选择 GT911、AXS15260D 或 ST7123 (In-cell) |
| `Display Test Demo → Run native LCD test instead of LVGL` | 开启时运行原生 LCD 测试；关闭时运行 HMI |

请按实际装配的触摸芯片选择驱动，切换屏幕型号时需单独核对触摸选项。烧录后从启动日志的 `Board`、`Panel` 和 `Screen` 核对配置。

### 4. RGB 刷新策略（仅 RGB 接口）

| 模式 | 适用情况 |
| --- | --- |
| `Bounce buffer (10 lines)` | S3 及未启用 CSI 的 P4 RGB 默认值 |
| `Bounce buffer (20 lines, ESP32-P4)` | P4 RGB 启用 CSI 时的默认值，原生模式也适用 |
| `Direct DMA (diagnostic, no bounce buffer)` | 0 行，仅用于诊断。要求 P4 RGB HMI、启用 CSI、ESP-IDF 6.0.0 及 esp_lvgl_port 2.9.0 |

切换 Camera 配置后请核对已保存的刷新策略。MIPI DSI 不使用该选项。首次点屏建议保持预设值，不随意修改 DMA、时序或缓存相关参数。

### 5. 可选：使用参考硬件预设

在主工程根目录执行（需先激活 ESP-IDF 环境）：

```bash
python tools/build_profile.py --list
python tools/build_profile.py --profile s3-rgb --mode hmi
```

| 预设 | 参考硬件组合 | HMI / Native 目录编号 |
| --- | --- | --- |
| `s3-rgb` | S3 / H050A29 / GT911 | SH / SN |
| `p4-rgb` | P4 / H070A32 / GT911 | RH / RN |
| `p4-mipi` | P4 / H028A29 / AXS15260D | MH / MN |

将 `--mode hmi` 改为 `--mode native` 即可构建原生验屏固件。上述为软件回归组合，不表示全部已完成实物验收。默认复用主工程同级的 `esp32-hmi-workspace/builds/<编号>/`，各组独立保存配置、依赖与构建产物，并共享编译缓存。

例如 SH 构建成功后，进入该组目录烧录（按实际串口替换 COM3）：

```bash
cd ../esp32-hmi-workspace/builds/SH
idf.py -B b -p COM3 flash monitor
```

其他组合使用对应编号。预设构建不修改主工程的 sdkconfig；不要在同一预设组长期手工修改配置，下一次预设构建可能恢复预设值。更多选项见 [隔离构建预设](profiles/README_CN.md)。

## 支持的硬件

### 开发板

| 板型 | 主控 | 显示接口 | 其他外设 |
| --- | --- | --- | --- |
| HTM-H050A29-ESP-A01_V0 | ESP32-S3 | RGB 16-bit | 原生 Wi-Fi、触摸 |
| ESP32P4-DEMO-A02_V0 | ESP32-P4 | RGB 16-bit、MIPI DSI | C6 Wi-Fi、以太网、SD 卡、CSI 摄像头、触摸 |

显示缓冲区需要 PSRAM。参考默认配置为 S3 的 8 MB Flash 和八线 PSRAM，以及 P4 的 16 MB Flash 和 HEX PSRAM。Flash 容量、PSRAM 类型和速率需要与实际硬件匹配。板级定义位于 [`components/bsp/boards/`](components/bsp/boards/)。

### LCD 屏幕型号

| 接口 | 型号 | 分辨率 |
| --- | --- | --- |
| RGB | H021A04 | 540 × 540 |
| RGB | H034A04（圆屏） | 800 × 800 |
| RGB | H040A30 | 480 × 800 |
| RGB | H048A02 | 源码配置 480 × 960；菜单标注 480 × 1120 |
| RGB | H050A29 | 800 × 480 |
| RGB | H070A32 | 800 × 480 |
| RGB | H070B26 | 1024 × 600 |
| MIPI DSI | H028A29 | 540 × 540 |
| MIPI DSI | H035B16 | 640 × 480 |
| MIPI DSI | H043A8 | 480 × 800 |
| MIPI DSI | H050A11 | 480 × 854 |
| MIPI DSI | H050A23 | 800 × 480 |
| MIPI DSI | H055A01 | 720 × 1280 |
| MIPI DSI | H055A05 | 720 × 1280 |
| MIPI DSI | H070A23 | 1024 × 600 |
| MIPI DSI | H070A27 | 1080 × 1080 |

当前源码提供 **7 款 RGB、9 款 MIPI DSI** 屏参。H048A02 使用前需确认实物有效显示区和触摸映射。H040A30、H050A23 均有可选屏参。接屏前请根据板卡资料核对模组版本、FPC 引脚、电源和转接板。

上文参考预设提供代表性组合的编译验证记录。具体装配的实物兼容性和测试覆盖范围，请向 HOTLCD 确认。

## 显示屏测试

### LVGL 模式

打开 `Display Test` 后，点击 `Start Test` 自动循环，或点击 `Manual Test` 手动测试；测试期间隐藏界面和性能统计。轻点测试画面暂停并显示控制栏，再次轻点隐藏控制栏并保持暂停。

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

## HMI 功能

关闭原生 LCD 测试后，启动进入功能菜单。点击卡片进入页面，点击 `Back` 返回。

| 页面 | 使用说明 |
| --- | --- |
| Display Test | 自动循环或手动切换测试图案和可选图片，支持暂停、继续及 PWM 亮度调节 |
| Touch | 画线及 X/Y 坐标显示；点击 `Clear` 清空画布 |
| Wi-Fi | 扫描、连接和断开无线网络，查看 IP、信号强度 |
| Ethernet | 链路状态、IP、网关和掩码，支持 DHCP |
| SD Card | 挂载状态、容量和根目录文件列表 |
| Camera (CSI) | 自动检测及预览摄像头，暂停、恢复及重新检测（DEMO-A02，需启用 CSI） |
| System（系统信息） | 板型、芯片、固件、IDF 版本、分辨率和内存信息 |
| USB Device | 页面占位，尚未实现 |
| USB Host | 页面占位，尚未实现 |
| About | 公司标识、业务简介、官网、邮箱、固件版本和版权信息 |

当前界面使用英文字体，中文 SSID 等内容可能无法完整显示。外设可用性取决于板型及配置。

## 开发自己的应用

### 最小 LVGL 应用

在客户工程副本中，用 [最小 LVGL 示例](main/examples/minimal_lvgl.c) 替换 `main/main.c`。保留 HMI 构建配置，工程只保留一个 `app_main()`。见 [示例说明](main/examples/README.md)。

1. 启动时调用一次 `bsp_init()` 和 `display_init()`。任一步失败时停止启动。
2. 按需调用 `touch_init()`。失败时传空触摸句柄，继续仅显示。将句柄传给 `lvgl_init(panel, touch)` 并检查返回值。应用持有驱动句柄，LVGL 借用期间需保持其有效。
3. 使用 `lvgl_port_lock(0)` 取得锁后创建 UI，完成后调用 `lvgl_port_unlock()`。示例使用 `panel_info.h` 显示屏名和分辨率。取锁失败时停止 UI 启动。
4. 创建 UI 后调用 `bsp_backlight_enable()` 并检查结果。首帧传输为异步过程。初始化失败后先重启再尝试。

示例将外设启动留给应用。需要时请参考 [官方入口](main/main.c) 的初始化顺序。GUI 组件仍编译 Demo 和服务源码。P4 的 Hosted 代码可能早于 `app_main()` 执行。示例已通过 S3 RGB、P4 MIPI 的目标对象编译，替换入口后的完整固件链接和实物测试待验证。

### 工程目录

| 目录 / 文件 | 用途 |
| --- | --- |
| [`main/main.c`](main/main.c) | 应用启动和外设初始化顺序 |
| [`components/bsp/boards/`](components/bsp/boards/) | 板型引脚、硬件能力、复位与供电接线 |
| [`components/panel/panel_info.h`](components/panel/panel_info.h) | 屏幕型号及分辨率查询 |
| [`components/display/display_format.h`](components/display/display_format.h) | 像素字节数与双 Framebuffer 参数契约 |
| [`main/examples/`](main/examples/) | 客户最小 LVGL 应用示例 |
| [`components/panel/panels/`](components/panel/panels/) | 屏幕分辨率、时序及 MIPI 初始化命令（`rgb/`、`dsi/`） |
| [`components/display/`](components/display/)、[`components/touch/`](components/touch/) | 显示和触摸驱动 |
| [`components/gui/app/`](components/gui/app/) | 页面导航 |
| [`components/gui/ui/`](components/gui/ui/) | 页面、主题和控件 |
| [`components/gui/service/`](components/gui/service/) | Wi-Fi、摄像头、网络、存储等服务 |
| [`components/gui/lv_init.c`](components/gui/lv_init.c) | LVGL 显示与触摸接入 |
| `components/wifi/`、`ethernet/`、`sdcard/` | 外设初始化 |
| [`main/CMakeLists.txt`](main/CMakeLists.txt) | 显示测试图片生成和分区烧录 |
| [`cmake/patches/`](cmake/patches/) | LVGL、C6 复位和 ST7123 的兼容补丁 |

### 适配新硬件与修改界面

新增屏幕时，在 `components/panel/panels/` 添加参数文件，并更新 `components/panel/panel.h` 和 `components/display/Kconfig.projbuild` 中的选择项。屏幕参数不绑定触摸芯片。新增板型时，按实际硬件定义 `BSP_HAS_*`、引脚和总线，再更新 [BSP Kconfig](components/bsp/Kconfig.projbuild) 和 [板型选择](components/bsp/bsp.h)。新用到的 ESP-IDF 或托管组件应在相应组件的 CMakeLists.txt 或 idf_component.yml 中声明。详见[新增开发板](profiles/README_CN.md#新增开发板)及[新增显示屏](profiles/README_CN.md#新增显示屏与屏幕信息)。

屏幕信息查询使用 `panel_info.h` 中的 `panel_get_name()`、`panel_get_width()`、`panel_get_height()`。确实需要时序参数的源码显式包含 `panel.h`；不要通过 BSP 隐式获取屏参。

新增页面时，在 `components/gui/ui/` 实现界面，在 `service/` 封装硬件操作，并更新 `app/`、`ui/ui_launcher.c` 和 `components/gui/CMakeLists.txt`。

LVGL 使用 Registry 的 `esp_lvgl_port`，版本约束和锁文件见各组件的 manifest、根目录锁文件和 `profiles/locks/`。其他任务调用 LVGL API 时使用 `lvgl_port_lock(0)` / `lvgl_port_unlock()`。编译时通过 Git 将适用的补丁应用到 `build/` 下的源码副本。升级相关依赖时，请核对 `cmake/patches/` 中的改动。

## 外设配置

### 无线网络

S3 使用内置 Wi-Fi；P4 通过 `esp_wifi_remote 1.5.1` 和 `esp_hosted 2.12.3` 使用板载 C6。应用统一调用标准 `esp_wifi_*` API，无需单独启用 Wi-Fi Demo 开关。

首次进入 Wi-Fi 页面时启动无线服务，尝试连接 [`components/wifi/wifi_init.c`](components/wifi/wifi_init.c) 中 `ESP_WIFI_SSID` / `ESP_WIFI_PASS` 定义的默认网络。请勿将真实网络凭据提交至公开仓库。

切换网络时，先点击 `Disconnect`，再点击 `Scan`，选择网络、输入密码后点击 `Connect`。隐藏网络可直接填写 SSID；开放网络的密码留空。支持 2.4 GHz 开放网络及 WPA2 / WPA3 Personal。退出页面后保持连接；GUI 输入的网络信息仅在本次运行中使用，重启后恢复代码中的默认网络。

#### P4 与 C6 配置

C6 需烧录与 P4 配套的 **Hosted 2.12.3 SDIO 固件**。DEMO-A02 默认使用 SDMMC Slot 1、4-bit、20 MHz。

配置入口为 `Component config → ESP-Hosted`，默认值位于 [`sdkconfig.defaults.esp32p4`](sdkconfig.defaults.esp32p4)。P00 复位由工程附带的组件补丁支持，需保持 Hosted 主机省电功能关闭。

在已激活的 ESP-IDF 终端中，先完成 P4 工程编译以下载依赖，再从工程根目录生成并烧录 C6 固件：

```powershell
python tools/build_c6_hosted.py
cd build/c6_hosted_2_12_3
idf.py -B out -p COM7 flash
cd ../..
```

将 `COM7` 替换为 C6 的串口，并将 C6 置于下载模式。脚本按 C6 的 4 MB Flash 配置构建。重新烧录前请向 HOTLCD 核实套件的 C6 硬件及已安装固件。使用独立烧录工具时，可将 `build/c6_hosted_2_12_3/out/esp_hosted_2.12.3_esp32c6_sdio_stream.bin` 从地址 `0x0` 烧录。已有配套固件时无需重复烧录 C6，回到工程根目录烧录 P4 即可。

### 以太网

在启用内部 Ethernet MAC 的 DEMO-A02 上连接网线，通过 Ethernet 页面查看链路状态及 DHCP 获取的 IP 信息。

### CSI 摄像头（ESP32P4-DEMO-A02_V0）

摄像头驱动包含 **SC2336 / OV5647** 支持，这两种传感器可见于 Espressif 评估套件。在 `CSI Camera Demo → Enable CSI camera preview` 中启用，需要 PSRAM。

接线前请按模组资料核对 CSI 排线、引脚与供电。

进入页面后自动检测摄像头。`Pause` 冻结预览，`Resume` 恢复，`Restart` 停止当前会话并重新检测摄像头，`Back` 返回主页并请求释放摄像头资源。未检测到摄像头或采集超时时，页面显示错误，串口 `CSI_CAMERA` 日志提供具体信息。

### SD 卡

DEMO-A02 使用 SDMMC Slot 0，挂载目录为 `/sdcard`，与 C6 的 Slot 1 分开。插入 FAT 格式的 SD 卡并重启。`main/main.c` 在启动时调用 `sdcard_init()` 挂载 SD 卡，SD Card 页面只查询挂载状态和文件。当前 S3 板型未定义 SD 卡引脚，不提供该功能。SD 卡缺失或挂载失败时，应用继续启动。

## 常见问题及技术支持

- **编译失败：** 核对 ESP-IDF 版本、组件下载情况、Pillow（有测试图片时）、目标芯片及内存配置。
- **屏幕不亮：** 核对启动日志中的板型、屏幕、分辨率及显示接口，检查 FPC、电源和转接板的兼容性。
- **有背光但没有图像：** 先启用原生验屏排除 LVGL 应用问题，检查完整启动日志及显示初始化返回值。
- **触摸无响应：** 检查触摸是否启用及控制器型号是否与实物一致。
- **切换配置后编译变慢：** `sdkconfig.h` 变化可能触发大量重编译；可启用 `idf.py --ccache build`，或复用参考硬件预设。
- **P4 Wi-Fi 不可用：** 核对配套 C6 Hosted 固件和 SDIO 配置。

技术问题或可复现 BUG 可通过 [GitHub Issues](https://github.com/HotDisplay/esp32-hmi-demo/issues) 反馈，请附板型、屏幕型号、目标芯片、ESP-IDF 版本、配置、复现步骤及相关串口日志，提交前移除密码等敏感信息。

## 关于 HOTLCD

深圳市鑫洪泰电子科技有限公司 · HOTLCD，提供 LCD 显示屏及显示模组方案。产品规格书、评估硬件及定制需求可通过以下渠道联系。

[产品官网](https://cn.display-lcd.com) · [GitHub](https://github.com/HotDisplay) · [lcd@hotlcd.com](mailto:lcd@hotlcd.com)

有关仓库整体使用、再分发或商业授权条款，请联系 HOTLCD。第三方组件的适用声明见各组件。
