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

单个预设默认 HMI。Native 上电直接运行原生 LCD 验屏。`--configure-only` 运行配置和解析校验。`--ccache` 将编译缓存放在本次输出根目录下。参数、配置或构建出错时返回非零，回归中一组失败后其余组合仍继续执行。

每次指定工程外的新输出目录。工具从磁盘复制 `main/`、`components/`、`cmake/` 中的构建输入、根目录 defaults 和分区表及图片转换工具。目录内符合规则的新源码在暂存之前也会参与构建。新增其他类型的构建输入时显式扩展复制规则。请按 SDK 构建输入审查这些目录中的文件。

各组独立生成 `sdkconfig`、依赖锁、组件目录和 CMake 缓存。组目录保留 `reconfigure.log`、`build.log`、`size.log`、`result.json`、`source-inputs.json`，回归根目录有 `summary.json`。组内 `b/` 放应用、Bootloader、分区表、独立图片固件 `display_test_image.bin` 和烧录参数清单。工具只生成产物。

Windows 下建议使用较短的输出路径。组件归档中的深层目录可能在解包时触发 Windows 路径长度限制。

## 配置、依赖及容量

ESP-IDF 依次加载公共 defaults、目标 defaults，再加载工具生成的预设和模式值。工具在编译前比对生成配置和请求值，以发现 Kconfig 回退。板型和主控能力仍由 Kconfig 约束。CMake 校验 PSRAM 与屏参，现有补丁机制校验 Hosted 选项及组件版本。

`locks/esp32s3.lock` 和 `locks/esp32p4.lock` 用于预设构建。工具将对应锁复制到隔离组，对重新解析施加版本约束，再核对实际解析版本、哈希、组件路径及文件完整性。原工程的 `dependencies.lock` 仍用于标准 IDF 流程。组件可由 IDF 下载，也可通过 `--component-cache PATH` 提供已有的只读组件目录，默认优先复用原工程 `managed_components` 中哈希匹配的包。组件下载缓存和编译缓存均位于本次输出目录下。

容量按实际镜像大小、生成的二进制分区表和 Flash 地址检查。占用达到 90% 时提醒，给日常构建变化预留约 10% 的评审余量。超容量或布局不合法时构建入口返回失败。现有 P4 Bootloader 基线仅余 16 字节，修改启动日志或工具链后要重新检查。

## 自定义构建和新增预设

可在开发副本中继续使用 `idf.py set-target`、`idf.py menuconfig`、`idf.py build`。也可进入已配置的隔离组目录，用同一 IDF 环境执行 `idf.py -B b menuconfig` 做临时自定义。下一次预设构建将从独立 defaults 开始。

新增硬件预设时复制一个 JSON，设置唯一的编号前缀，更新主控、说明和实际需要的 `CONFIG_` 差异值。HMI 或 Native 由命令行选择。依赖集合相同时沿用目标锁。若需要不同集合，单独生成并审核锁文件，再在 JSON 的 `lock` 字段指定 `locks/` 下不含后缀的文件名。两种模式都要复核有效配置、依赖与容量。H048A02 分辨率仍待核实。

## 新增开发板

1. 在 [BSP boards](../components/bsp/boards/) 新建板头。根据板卡接线填写 `BSP_HAS_*`、引脚和总线资源。触摸直连复位用 `BSP_CTP_RST`，通过扩展器控制则用 `BSP_IOEXP_CTP_RST`。有 SD 卡时填写实际槽位、总线宽度和引脚。以太网仅在板上确有可用 PHY 接线时声明。
2. 在 [BSP Kconfig](../components/bsp/Kconfig.projbuild) 添加板型选项及目标约束，在 [BSP 选择头](../components/bsp/bsp.h) 关联新板头。按实际需要启用 IDF 外设选项。只有新增硬件确实需要时才增加外设依赖或板专用初始化。Hosted 模组需核对传输方式、引脚和复位钩子。
3. 使用现有流程添加 JSON 预设并验证 HMI 与 Native。现有 Launcher 和详情页读取板级接口及构建选项。初始化、链路、挂载和摄像头预览状态由驱动或服务报告。编译通过后安排对应实物回归。

## 新增显示屏与屏幕信息

BSP 管理板级引脚、能力、供电、复位和背光。Panel 管理型号、分辨率、显示时序、MIPI 指令和触摸坐标。新增屏幕时，按接口在 `components/panel/panels/rgb/` 或 `panels/dsi/` 添加参数头，在 `components/display/Kconfig.projbuild` 添加选项，再将该选项关联到 `components/panel/panel.h`。沿用 `panel_<型号小写>.h` 和现有 Kconfig 命名，图片转换由 CMake 使用选中的参数头。

查询屏幕信息时包含 `panel_info.h`。将 `bsp_panel_name()`、`bsp_get_screen_width()`、`bsp_get_screen_height()` 分别替换为 `panel_get_name()`、`panel_get_width()`、`panel_get_height()`。如需时序、帧缓冲数量或触摸坐标，显式包含 `panel.h`。仅实现文件使用 Panel 时声明 `PRIV_REQUIRES panel`，对外头文件也包含 Panel 头时声明 `REQUIRES panel`。

如果原调用方通过 `bsp.h` 或 `display.h` 获得 RGB LCD 或触摸驱动声明，请直接包含对应的 ESP-IDF 或触摸驱动头，并声明相应组件依赖。
