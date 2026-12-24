# 隔离构建预设

[English](README.md)

下表用于编译回归。板、屏、触摸组合均待实物验证。

| 预设 | 回归编号 | 板型 / 屏幕 / 触摸 | Flash / PSRAM | 显示配置 |
|---|---|---|---|---|
| `s3-rgb` | SH / SN | ESP32-S3 HTM-H050A29-ESP-A01_V0 / RGB H050A29 / GT911 | 8 MB，Octal 120 MHz | RGB565，10 行 Bounce Buffer |
| `p4-rgb` | RH / RN | ESP32-P4 ESP32P4-DEMO-A02_V0 / RGB H070A32 / GT911 | 16 MB，HEX 200 MHz | RGB565，CSI 与 PPA 开启，20 行 Bounce Buffer |
| `p4-mipi` | MH / MN | ESP32-P4 ESP32P4-DEMO-A02_V0 / DSI H028A29 / AXS15260D | 16 MB，HEX 200 MHz | RGB888，CSI 与 PPA 开启 |

P4 沿用 Hosted C6 SDIO（Slot 1、4 位、20 MHz、关闭主机省电）、板载 SD 卡和以太网支持及适用补丁。S3 使用原生 Wi-Fi。生成的 Flash 启动参数分别为 S3 DOUT/80 MHz、P4 DIO/80 MHz，实际地址和镜像参数见各组 `flasher_args.json`。

## 使用方法

先激活 ESP-IDF 6.0 和对应 Python 环境。带测试图片时，在该环境安装 Pillow。

```powershell
python tools/build_profile.py --list
python tools/build_profile.py --profile s3-rgb --mode hmi --output ../hotlcd-s3-hmi
python tools/build_profile.py --profile p4-rgb --mode native --output ../hotlcd-p4-native
python tools/build_profile.py --all --output ../hotlcd-regression
```

单个预设默认 HMI。Native 上电直接运行原生 LCD 验屏。`--configure-only` 仅运行配置和解析校验。默认启用共享编译缓存，可用 `--no-ccache` 关闭。验证失败时返回非零。

默认使用 `../esp32-hmi-workspace/builds`。重复执行同一命令复用隔离组，只同步有变化的输入，并按清单删除内容仍与记录匹配的过期输入。符合规则的新源码在暂存前即可参与构建。如果目标、预设身份、ESP-IDF 安装位置或编译器版本变化，为受影响的组指定新的 `--output`。

各组独立维护 `sdkconfig`、依赖锁、组件目录和 CMake 缓存。组目录保留 `reconfigure.log`、`build.log`、`size.log`、`result.json`、`source-inputs.json`。回归根目录有 `summary-<编号>.json`，`--all` 生成 `summary.json`。组内 `b/` 保存固件、分区表、图片资源和烧录参数。

Windows 下建议使用较短的输出路径。组件归档中的深层目录可能在解包时触发 Windows 路径长度限制。

## 配置、依赖及容量

ESP-IDF 依次加载公共 defaults、目标 defaults，再加载工具生成的预设和模式值。工具在编译前比对生成配置和请求值，以发现 Kconfig 回退。板型和主控能力仍由 Kconfig 约束。CMake 校验 PSRAM 与屏参，现有补丁机制校验 Hosted 选项及组件版本。

`locks/esp32s3.lock` 和 `locks/esp32p4.lock` 用于预设构建。工具核对实际解析的版本、哈希、组件路径及文件完整性。组内缺少的组件可由 IDF 下载，或通过 `--component-cache PATH` 从匹配的只读组件树复制。共享下载与编译缓存位于 `../esp32-hmi-workspace/cache`。

容量按实际镜像大小、生成的二进制分区表和 Flash 地址检查。占用达到 90% 时提醒，给日常构建变化预留约 10% 的评审余量。超容量或布局不合法时构建入口返回失败。现有 P4 Bootloader 基线仅余 16 字节，修改启动日志或工具链后要重新检查。

## 自定义构建和新增预设

可在开发副本中继续使用 `idf.py set-target`、`idf.py menuconfig`、`idf.py build`。也可进入已配置的隔离组目录，用同一 IDF 环境执行 `idf.py -B b menuconfig` 做临时自定义。预设或 defaults 变化、有效 sdkconfig 被编辑时，下次预设构建将重新生成配置并保留上次 sdkconfig 副本。

新增硬件预设时复制一个 JSON，设置唯一的编号前缀，更新主控、说明和实际需要的 `CONFIG_` 差异值。HMI 或 Native 由命令行选择。依赖集合相同时沿用目标锁。若需要不同集合，单独生成并审核锁文件，再在 JSON 的 `lock` 字段指定 `locks/` 下不含后缀的文件名。两种模式都要复核有效配置、依赖与容量。H048A02 分辨率仍待核实。

## 新增开发板

1. 在 [BSP boards](../components/bsp/boards/) 新建板头。根据板卡接线填写 `BSP_HAS_*`、引脚和总线资源。触摸直连复位用 `BSP_CTP_RST`，通过扩展器控制则用 `BSP_IOEXP_CTP_RST`。有 SD 卡时填写实际槽位、总线宽度和引脚。以太网仅在板上确有可用 PHY 接线时声明。
2. 在 [BSP Kconfig](../components/bsp/Kconfig.projbuild) 添加板型选项及目标约束，在 [BSP 选择头](../components/bsp/bsp.h) 关联新板头。按实际需要启用 IDF 外设选项。只有新增硬件确实需要时才增加外设依赖或板专用初始化。Hosted 模组需核对传输方式、引脚和复位钩子。
3. 使用现有流程添加 JSON 预设并验证 HMI 与 Native。现有 Launcher 和详情页读取板级接口及构建选项。初始化、链路、挂载和摄像头预览状态由驱动或服务报告。编译通过后安排对应实物回归。

## 新增显示屏与屏幕信息

BSP 管理板级引脚、能力、供电、复位和背光。Panel 管理型号、分辨率、显示时序、MIPI 指令和触摸坐标。新增屏幕时，按接口在 `components/panel/panels/rgb/` 或 `panels/dsi/` 添加参数头，在 `components/display/Kconfig.projbuild` 添加选项，再将该选项关联到 `components/panel/panel.h`。沿用 `panel_<型号小写>.h` 和现有 Kconfig 命名，图片转换由 CMake 使用选中的参数头。

查询屏幕信息时包含 `panel_info.h`。将 `bsp_panel_name()`、`bsp_get_screen_width()`、`bsp_get_screen_height()` 分别替换为 `panel_get_name()`、`panel_get_width()`、`panel_get_height()`。如需时序、帧缓冲数量或触摸坐标，显式包含 `panel.h`。仅实现文件使用 Panel 时声明 `PRIV_REQUIRES panel`，对外头文件也包含 Panel 头时声明 `REQUIRES panel`。

如果原调用方通过 `bsp.h` 或 `display.h` 获得 RGB LCD 或触摸驱动声明，请直接包含对应的 ESP-IDF 或触摸驱动头，并声明相应组件依赖。

## RGB 刷新策略

在 `Display Selection → RGB refresh strategy` 选择刷新策略。10 行和 20 行模式均启用 Bounce Buffer，LVGL 的 `bb_mode` 为真。普通 RGB 默认 10 行，P4 启用 CSI 时默认 20 行，原生验屏也沿用该默认值。P4 预设可显式选定 Bounce Buffer 行数，Camera 配置独立。

Direct DMA 诊断使用 0 行，`bb_mode` 为假。沿用 ESP32-P4、CSI、HMI、ESP-IDF 6.0.0 和 esp_lvgl_port 2.9.0 的限制。既有 `CONFIG_GUI_CSI_CAMERA_RGB_DIRECT_DMA=y` 仍能选中该模式。预设和 sdkconfig defaults 只填写一个模式，预设工具会拒绝 Kconfig 无法满足的请求。CSI、Wi-Fi 并发及 Direct DMA 的显示稳定性仍需实物验证。
