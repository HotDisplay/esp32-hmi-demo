# HOTLCD ESP32 HMI Demo

**ESP32-P4 / ESP32-S3 · ESP-IDF · LVGL · MIPI DSI · RGB LCD**

[![ESP32-P4](https://img.shields.io/badge/ESP32-P4-E7352C)](https://www.espressif.com/en/products/socs/esp32-p4)
[![ESP32-S3](https://img.shields.io/badge/ESP32-S3-E7352C)](https://www.espressif.com/en/products/socs/esp32-s3)
[![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v6.0-0078D4)](https://github.com/espressif/esp-idf)
[![LVGL](https://img.shields.io/badge/GUI-LVGL-168A72)](https://github.com/lvgl/lvgl)
![MIPI DSI](https://img.shields.io/badge/Display-MIPI%20DSI-465D85)
![RGB LCD](https://img.shields.io/badge/Display-RGB%20LCD-465D85)
[![GitHub stars](https://img.shields.io/github/stars/HotDisplay/esp32-hmi-demo?style=flat)](https://github.com/HotDisplay/esp32-hmi-demo/stargazers)

**English** | [简体中文](README_CN.md)

HOTLCD ESP32 HMI Demo is a configurable display evaluation and HMI development project built with ESP-IDF and LVGL. It helps developers bring up RGB and MIPI DSI LCDs, evaluate touchscreen and board peripherals, and use a working graphical application as the starting point for their own embedded HMI products.

[Quick Start](#quick-start) · [Supported Hardware](#supported-hardware) · [Display Testing](#display-testing) · [HMI Applications](#hmi-applications) · [Build Your Own Application](#build-your-own-application) · [Troubleshooting](#troubleshooting--support)

## Choose Your Workflow

| Goal | Recommended workflow |
| --- | --- |
| Bring up an LCD and check colors or images | Native LCD test mode (no LVGL or touch runtime) |
| Evaluate touch, backlight, networking, storage and camera | Official LVGL HMI Demo |
| Develop your own product UI | Reuse BSP, display, touch and LVGL initialization with the minimal application example |
| Build a known reference configuration or run regression checks | Isolated build profiles (optional) |

The project supports ESP32-S3 RGB LCD and ESP32-P4 RGB LCD / MIPI DSI. GT911, AXS15260D and ST7123 (in-cell) touch drivers are independently selectable. Peripheral availability depends on the board, build configuration and connected hardware.

## Quick Start

For normal development, use the standard ESP-IDF `idf.py` workflow. The isolated build profiles are optional; no additional build tool or workspace is required.

### 1. Prerequisites

- Install and activate **ESP-IDF v6.0.0** with its toolchain, Python, CMake and Ninja. This release matches the P4 display patch. See the [Espressif setup guide](https://docs.espressif.com/projects/esp-idf/en/v6.0/esp32p4/get-started/).
- Install Git for cloning and build-time patches. The first build may download components. Use the correct programming port and a data-capable cable.
- This checkout includes a test image. Install Pillow in the active ESP-IDF Python environment if you keep or replace it.

```bash
python -m pip install Pillow
```

### 2. Clone, configure, build and flash

```bash
git clone https://github.com/HotDisplay/esp32-hmi-demo.git
cd esp32-hmi-demo
idf.py --version
idf.py set-target esp32p4
idf.py menuconfig
idf.py build
idf.py -p COM3 flash monitor
```

For ESP32-S3 use `idf.py set-target esp32s3` instead. Replace `COM3` with the host board’s serial port, such as `/dev/ttyUSB0` on Linux. Close other monitors using that port. Exit the monitor with `Ctrl+]`. Changing the target regenerates `sdkconfig`; check the board, panel and touch options again.

### 3. Select board, display and touch controller

In `idf.py menuconfig`:

| Menu | Setting |
| --- | --- |
| `BSP Board Selection → Board Select` | Actual board |
| `Display Selection → Display Interface` | RGB or MIPI DSI |
| `Display Selection → RGB refresh strategy` | RGB refresh strategy; see below |
| `Display Selection → RGB LCD Panel / MIPI DSI LCD Panel` | LCD model |
| `Touch Selection → Enable Touch Panel` | Enable when present (disabled by default) |
| `Touch Selection → Touch Controller` | GT911, AXS15260D or ST7123 (in-cell) |
| `Display Test Demo → Run native LCD test instead of LVGL` | Enable native test, or leave disabled for HMI |

Choose the touch driver for the controller actually fitted. Changing the LCD model leaves that selection independent. After flashing, check `Board`, `Panel` and `Screen` in the startup log.

### 4. RGB refresh strategy (RGB only)

| Mode | Intended use |
| --- | --- |
| `Bounce buffer (10 lines)` | Default for S3 and P4 RGB with CSI disabled |
| `Bounce buffer (20 lines, ESP32-P4)` | Default for P4 RGB with CSI enabled, including Native mode |
| `Direct DMA (diagnostic, no bounce buffer)` | 0 lines, diagnostic only. Requires P4 RGB HMI with CSI enabled, ESP-IDF 6.0.0 and esp_lvgl_port 2.9.0 |

Recheck the saved refresh strategy after changing the camera configuration. MIPI DSI does not use this setting. Keep the reference settings for initial bring-up; do not change DMA, timing or cache settings without a reason.

### 5. Optional: build a reference profile

From the project root in an activated ESP-IDF environment:

```bash
python tools/build_profile.py --list
python tools/build_profile.py --profile s3-rgb --mode hmi
```

| Profile | Reference hardware | HMI / Native directory ID |
| --- | --- | --- |
| `s3-rgb` | S3 / H050A29 / GT911 | SH / SN |
| `p4-rgb` | P4 / H070A32 / GT911 | RH / RN |
| `p4-mipi` | P4 / H028A29 / AXS15260D | MH / MN |

Use `--mode native` instead of `--mode hmi` for native LCD testing. These are software regression configurations, not a complete hardware qualification matrix. By default, builds reuse the sibling `esp32-hmi-workspace/builds/<ID>/` directories, with separate configurations, dependencies and build outputs and a shared compiler cache.

For example, after building SH, flash from its group directory (replace COM3 with the actual port):

```bash
cd ../esp32-hmi-workspace/builds/SH
idf.py -B b -p COM3 flash monitor
```

Use the corresponding directory ID for other configurations. Profile builds do not modify the main checkout's sdkconfig. Manual configuration edits in a profile directory may be replaced by the next profile build. See [isolated build profiles](profiles/README.md) for details.

## Supported Hardware

### Development boards

| Board | SoC | Display interface | Other peripherals |
| --- | --- | --- | --- |
| HTM-H050A29-ESP-A01_V0 | ESP32-S3 | 16-bit RGB | Native Wi-Fi, touch |
| ESP32P4-DEMO-A02_V0 | ESP32-P4 | 16-bit RGB, MIPI DSI | ESP32-C6 Wi-Fi, Ethernet, SD card, CSI camera, touch |

The display needs PSRAM. Reference defaults use 8 MB Flash and octal PSRAM on S3, and 16 MB Flash and HEX PSRAM on P4. Match Flash capacity and PSRAM type and speed to the actual board. Board definitions are in [`components/bsp/boards/`](components/bsp/boards/).

### LCD panels

| Interface | Model | Resolution |
| --- | --- | --- |
| RGB | H021A04 | 540 × 540 |
| RGB | H034A04 (round) | 800 × 800 |
| RGB | H040A30 | 480 × 800 |
| RGB | H048A02 | 480 × 960 configured; menu target 480 × 1120 |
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

The current source contains **7 RGB and 9 MIPI DSI profiles**. H048A02 needs confirmation of the physical active area and touch mapping before use. H040A30 and H050A23 have selectable panel parameters. Verify the panel revision, FPC pinout, power and adapter against the board documentation before connecting it.

The reference profiles above have software build evidence. Confirm physical compatibility and hardware test coverage for your specific assembly with HOTLCD.

## Display Testing

### LVGL mode

Open `Display Test` and select `Start Test` for automatic cycling or `Manual Test` for manual operation. The UI and performance overlay are hidden during testing. Tap the test image to pause and show controls; tap again to hide the controls while remaining paused.

| Control | Action |
| --- | --- |
| `Prev` / `Next` | Select the previous/next pattern, staying paused |
| `Play` | Resume automatic cycling every second and hide controls |
| `Hide` | Hide controls without resuming |
| `Stop` | Return to the test control page |
| `Brightness` | Adjust PWM brightness (0–100%), retained for the current session |

RGB mode preloads test images into PSRAM on page entry; if insufficient memory is available, it skips the image and logs a message.

### Native LCD mode

Enable `Display Test Demo → Run native LCD test instead of LVGL` to start the LCD test directly without initializing HMI or touch. Both automatic modes use the same sequence with one second per pattern:

**Red → Green → Blue → White → 16-level grayscale → 16-color bars → Black/white checkerboard → Optional image**

Grayscale and color bars are vertical on landscape displays and horizontal on portrait displays. Grayscale ranges from black to white; the color bars include RGB primaries, cyan, magenta, yellow, intermediate colors, black, white and gray. Checkerboard tiles are 32 × 32 pixels and cropped at the edges. Manual controls are available only in GUI mode.

### Custom test image

Place exactly one `test.png`, `test.jpg`, `test.jpeg` or `test.bmp` in [`main/images/`](main/images/). The image is stretched to the selected resolution if necessary; matching the panel resolution is recommended. With no image, the image test is skipped.

```bash
python -m pip install Pillow
idf.py build flash
```

Adding, replacing or removing an image, or changing the LCD model, requires a rebuild and full flash to update the `lcd_image` partition. Flashing only the application binary does not update it.

## HMI Applications

With native LCD test mode disabled, the firmware opens the HMI launcher. Select a card to open its page and use `Back` to return.

| Application | Description |
| --- | --- |
| Display Test | Automatic or manual test patterns and optional images, pause/resume and PWM brightness control |
| Touch | Draw raw touch traces, read X/Y coordinates and use `Clear` to clear the canvas |
| Wi-Fi | Scan networks, connect/disconnect, inspect IP and signal strength |
| Ethernet | Link status, IP address, gateway and netmask; DHCP |
| SD Card | Mount status, capacity and root directory listing |
| Camera (CSI) | Detect and preview supported cameras, pause/resume/restart (DEMO-A02 with CSI enabled) |
| System (System Info) | Board, chip, firmware, ESP-IDF version, resolution and memory information |
| USB Device | Placeholder; not implemented |
| USB Host | Placeholder; not implemented |
| About | HOTLCD branding, product information, website, email, firmware version and copyright |

The Demo uses English fonts. SSIDs and other text using non-Latin characters may display incompletely. Peripheral availability depends on the selected board and configuration.

## Build Your Own Application

### Minimal LVGL application

Use the [minimal LVGL application](main/examples/minimal_lvgl.c) as `main/main.c` in a customer checkout. Keep the HMI build configuration and use one `app_main()`. See the [example instructions](main/examples/README.md).

1. Call `bsp_init()` and `display_init()` once at startup. Stop if either fails.
2. Call `touch_init()` if needed. On failure use a null touch handle and continue in display-only mode. Pass the handles to `lvgl_init(panel, touch)` and check its result. The app retains the driver handles while LVGL borrows them.
3. Acquire `lvgl_port_lock(0)` before creating the UI and release the lock with `lvgl_port_unlock()`. The sample uses `panel_info.h` to show the name and resolution. Stop UI startup if the lock fails.
4. Check the result of `bsp_backlight_enable()` after UI creation. First-frame transmission is asynchronous. Restart before retrying failed initialization.

The sample leaves peripheral startup to the application. See the [official entry point](main/main.c) for its initialization order. The GUI component still builds the bundled Demo and services. Hosted code on P4 can run before `app_main()`. The example passed S3 RGB and P4 MIPI target object compilation. Full replacement firmware linking and board testing are pending.

### Project layout

| Path | Purpose |
| --- | --- |
| [`main/main.c`](main/main.c) | Application startup and peripheral initialization |
| [`components/bsp/boards/`](components/bsp/boards/) | Board wiring, capabilities, reset and power control |
| [`components/panel/panel_info.h`](components/panel/panel_info.h) | Panel name and resolution queries |
| [`components/display/display_format.h`](components/display/display_format.h) | Pixel size and dual framebuffer contract |
| [`main/examples/`](main/examples/) | Minimal customer LVGL application |
| [`components/panel/panels/`](components/panel/panels/) | LCD resolution, timing and MIPI initialization commands (`rgb/`, `dsi/`) |
| [`components/display/`](components/display/), [`components/touch/`](components/touch/) | Display and touch drivers |
| [`components/gui/app/`](components/gui/app/) | Page navigation |
| [`components/gui/ui/`](components/gui/ui/) | Pages, theme and widgets |
| [`components/gui/service/`](components/gui/service/) | Wi-Fi, camera, network and storage services |
| [`components/gui/lv_init.c`](components/gui/lv_init.c) | LVGL display and touch integration |
| `components/wifi/`, `ethernet/`, `sdcard/` | Peripheral initialization |
| [`main/CMakeLists.txt`](main/CMakeLists.txt) | Test image generation and partition flashing |
| [`cmake/patches/`](cmake/patches/) | LVGL, C6 reset and ST7123 compatibility patches |

### Adapt hardware and extend the UI

To add a panel, create its parameter header under `components/panel/panels/` and update `components/panel/panel.h` and `components/display/Kconfig.projbuild`. Touch selection remains independent. For a new board, define its actual `BSP_HAS_*` capabilities, pins and buses, then update the [BSP Kconfig](components/bsp/Kconfig.projbuild) and [board selection](components/bsp/bsp.h). Declare new ESP-IDF or managed dependencies in the affected component’s CMakeLists.txt or idf_component.yml. See [adding a board](profiles/README.md#adding-a-board) and [adding an LCD panel](profiles/README.md#adding-a-panel-and-querying-its-information) for details.

Use `panel_info.h` for `panel_get_name()`, `panel_get_width()` and `panel_get_height()`. Include `panel.h` explicitly only when timing or other panel parameters are needed; do not rely on BSP to expose them.

To add a page, implement the UI in `components/gui/ui/`, wrap hardware operations in `service/`, and update `app/`, `ui/ui_launcher.c` and `components/gui/CMakeLists.txt`.

The project uses `esp_lvgl_port` from the ESP Component Registry. Version constraints and lock files live in component manifests, the root lock file and `profiles/locks/`. Use `lvgl_port_lock(0)` and `lvgl_port_unlock()` when calling LVGL from other tasks. During builds, Git applies compatibility patches to source copies under `build/`; review `cmake/patches/` when upgrading dependencies.

## Peripheral Configuration

### Wi-Fi

ESP32-S3 uses native Wi-Fi. ESP32-P4 uses the board's ESP32-C6 via `esp_wifi_remote 1.5.1` and `esp_hosted 2.12.3`. Both use standard `esp_wifi_*` APIs without a separate Wi-Fi demo switch.

Wi-Fi starts on the first visit to the Wi-Fi page and attempts to connect to the default network configured via `ESP_WIFI_SSID` and `ESP_WIFI_PASS` in [`components/wifi/wifi_init.c`](components/wifi/wifi_init.c). Do not commit real network credentials to a public repository.

To change networks, select `Disconnect`, `Scan`, a network, enter its password and select `Connect`. Enter the SSID manually for hidden networks; leave the password empty for open networks. The demo supports 2.4 GHz open networks and WPA2/WPA3 Personal. The connection stays active after leaving the page. GUI-entered credentials are session-only; reboot restores the code defaults.

#### ESP32-P4 and ESP32-C6 setup

The C6 requires matching **Hosted 2.12.3 SDIO firmware**. DEMO-A02 defaults to SDMMC Slot 1, 4-bit, 20 MHz.

See `Component config → ESP-Hosted` and [`sdkconfig.defaults.esp32p4`](sdkconfig.defaults.esp32p4). The supplied patch implements reset via P00; keep Hosted host power saving disabled.

Build the P4 project first to download dependencies. Then, from the project root in the active ESP-IDF terminal:

```powershell
python tools/build_c6_hosted.py
cd build/c6_hosted_2_12_3
idf.py -B out -p COM7 flash
cd ../..
```

Replace `COM7` with the C6 serial port and put the C6 into download mode. The script builds for 4 MB C6 flash. Confirm the C6 hardware and installed firmware with HOTLCD for your kit before reflashing. For a separate flashing tool, flash `build/c6_hosted_2_12_3/out/esp_hosted_2.12.3_esp32c6_sdio_stream.bin` at `0x0`. If matching firmware is already installed, the C6 need not be reflashed; flash the P4 from the project root.

### Ethernet

On DEMO-A02 with the internal Ethernet MAC enabled in the build, connect the Ethernet cable and inspect link status and DHCP-assigned IP information on the Ethernet page.

### CSI camera (ESP32P4-DEMO-A02_V0)

The camera driver includes support for **SC2336 / OV5647**, as used on Espressif evaluation kits. Enable `CSI Camera Demo → Enable CSI camera preview`; PSRAM is required. Check the camera cable, pinout and power against the module documentation before connecting it.

The page detects the camera automatically. `Pause` freezes preview, `Resume` resumes, `Restart` stops and redetects the camera, and `Back` returns to the launcher and requests camera cleanup. Detection or capture errors appear on the page and in `CSI_CAMERA` serial logs.

### SD card

DEMO-A02 uses SDMMC Slot 0, separate from C6 Slot 1. Insert a FAT-formatted card and reboot. `sdcard_init()` is called by `main/main.c` at startup and mounts `/sdcard`. The SD Card page only queries mount status and files. The current S3 board has no defined SD card pins. Missing or failed storage is non-fatal to application startup.

## Troubleshooting & Support

- **Build fails:** verify ESP-IDF version, component downloads, Pillow (when an image is present), target and memory settings.
- **No display:** check boot log board/panel/resolution, interface selection, FPC, supply and adapter compatibility.
- **Backlight on but no image:** first try native LCD testing to isolate the LVGL application. Inspect the full startup log and display initialization result.
- **No touch:** confirm that touch is enabled and the selected controller matches the actual hardware.
- **Slow rebuild after configuration changes:** changing `sdkconfig.h` may trigger many compilation tasks. Use `idf.py --ccache build` or reuse a reference profile.
- **P4 Wi-Fi unavailable:** verify the matching C6 Hosted firmware and SDIO configuration.

For technical questions or reproducible bugs, use [GitHub Issues](https://github.com/HotDisplay/esp32-hmi-demo/issues). Include the board, panel, target, ESP-IDF version, configuration, steps to reproduce and relevant serial logs. Remove passwords and other sensitive information before posting.

## About HOTLCD

HOTLCD (深圳市鑫洪泰电子科技有限公司) provides LCD displays and display module solutions. Contact us for product specifications, evaluation hardware and customization inquiries.

[Product Website](https://cn.display-lcd.com) · [GitHub](https://github.com/HotDisplay) · [lcd@hotlcd.com](mailto:lcd@hotlcd.com)

For repository-wide use, redistribution or commercial licensing terms, contact HOTLCD. See third-party components for their applicable notices.
