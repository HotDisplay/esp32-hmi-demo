# HOTLCD ESP32 HMI Demo

**ESP32-P4 / ESP32-S3 · ESP-IDF · LVGL · MIPI DSI · RGB LCD**

*One framework. Multiple displays. Faster development.*

[![ESP32-P4](https://img.shields.io/badge/ESP32-P4-E7352C)](https://www.espressif.com/en/products/socs/esp32-p4)
[![ESP32-S3](https://img.shields.io/badge/ESP32-S3-E7352C)](https://www.espressif.com/en/products/socs/esp32-s3)
[![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v6.0-0078D4)](https://github.com/espressif/esp-idf)
[![LVGL](https://img.shields.io/badge/GUI-LVGL-168A72)](https://github.com/lvgl/lvgl)
![MIPI DSI](https://img.shields.io/badge/Display-MIPI%20DSI-465D85)
![RGB LCD](https://img.shields.io/badge/Display-RGB%20LCD-465D85)
[![GitHub stars](https://img.shields.io/github/stars/HotDisplay/esp32-hmi-demo?style=flat)](https://github.com/HotDisplay/esp32-hmi-demo/stargazers)

**English** | [简体中文](README_CN.md)

HOTLCD ESP32 HMI Demo is a configurable display evaluation and HMI development project built with ESP-IDF and LVGL. It helps developers bring up RGB and MIPI DSI LCDs, evaluate touchscreen and board peripherals, and use a working graphical application as the starting point for their own embedded HMI products.

| ESP32 platforms | LCD configurations | Touch controllers | Display interfaces |
| :---: | :---: | :---: | :---: |
| **2** | **14** | **3** | **2** |

[Quick Start](#quick-start) · [Supported Hardware](#supported-hardware) · [HMI Applications](#hmi-applications) · [Development Guide](#development-guide) · [HOTLCD Website](https://cn.display-lcd.com)

<!-- Add verified photos of the hardware running the demo and a short demo GIF here when available. -->

## Key Features

- **Multi-platform support:** ESP32-S3 with RGB LCD; ESP32-P4 with RGB LCD or MIPI DSI.
- **Configurable displays:** 14 selectable panel configurations, including landscape, portrait and circular LCDs.
- **Interactive LVGL HMI:** display testing, touch drawing and board peripheral demonstrations.
- **Touch support:** GT911, AXS15260D and ST7123 (in-cell).
- **Display evaluation:** solid colors, grayscale, color bars, checkerboard and optional custom test images; native LCD test mode without LVGL.
- **Backlight control:** PWM brightness adjustment.
- **Peripheral demos:** Wi-Fi, Ethernet, SD card and CSI camera, depending on the board.
- **Flexible configuration:** select the board, display and touch controller independently through `menuconfig`.

## Supported Hardware

### Development boards

| Board | SoC | Display interface | Other peripherals |
| --- | --- | --- | --- |
| HTM-H050A29-ESP-A01_V0 | ESP32-S3 | 16-bit RGB | Native Wi-Fi, touch |
| ESP32P4-DEMO-A02_V0 | ESP32-P4 | 16-bit RGB, MIPI DSI | ESP32-C6 Wi-Fi, Ethernet, SD card, CSI camera, touch |

Board pin definitions are in [`components/bsp/boards/`](components/bsp/boards/).

### LCD panels

| Interface | Model | Resolution |
| --- | --- | --- |
| RGB | H021A04 | 540 × 540 |
| RGB | H034A04 (round) | 800 × 800 |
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

> These are selectable software configurations, not a guarantee that every board/panel combination is electrically compatible or hardware-validated. Check the FPC pinout, power requirements and any required adapter before connecting a display. A panel selection configures the driver parameters only.

## HMI Applications

With native LCD test mode disabled, the firmware opens the HMI launcher. Select a card to open its page and use `Back` to return.

| Application | Description |
| --- | --- |
| Display Test | Automatic or manual test patterns and optional images, pause/resume and PWM brightness control |
| Touch | Draw raw touch traces, inspect X/Y coordinates and clear the canvas |
| Wi-Fi | Scan networks, connect/disconnect, inspect IP and signal strength |
| Ethernet | Link status, IP address, gateway and netmask; DHCP |
| SD Card | Mount status, capacity and root directory listing |
| CSI Camera | Detect and preview supported cameras, pause/resume/restart (DEMO-A02 with CSI enabled) |
| System Info | Board, chip, firmware, ESP-IDF version, resolution and memory information |
| USB Device | Placeholder; not implemented |
| USB Host | Placeholder; not implemented |
| About | HOTLCD branding, product information, website, email, firmware version and copyright |

The current UI uses English fonts; non-Latin SSIDs and similar text may not render completely. Peripheral availability depends on the selected board and configuration.

## Quick Start

Use the [isolated build profiles](profiles/README.md) for repeatable S3 RGB, P4 RGB and P4 MIPI builds in HMI or native LCD test mode.

### 1. Prerequisites

- Install and activate **ESP-IDF v6.0**.
- Use a supported board with PSRAM and at least 8 MB flash, and connect a compatible display.
- Internet access is required to download components for the first build.
- Configure flash and PSRAM size, type and frequency to match the actual hardware.
- If a test image is present in `main/images/`, install Pillow in the active ESP-IDF Python environment:

```bash
python -m pip install Pillow
```

### 2. Clone, configure, build and flash

```bash
git clone https://github.com/HotDisplay/esp32-hmi-demo.git
cd esp32-hmi-demo
idf.py set-target esp32p4
idf.py menuconfig
idf.py build
idf.py -p COM3 flash monitor
```

For ESP32-S3 use `idf.py set-target esp32s3` instead. Replace `COM3` with your actual serial port. Exit the monitor with `Ctrl+]`. Changing the target regenerates `sdkconfig`; check the board, panel and touch options again.

### 3. Select board, display and touch controller

In `idf.py menuconfig`:

| Menu | Setting |
| --- | --- |
| `BSP Board Selection → Board Select` | Actual board |
| `Display Selection → Display Interface` | RGB or MIPI DSI |
| `Display Selection → RGB LCD Panel / MIPI DSI LCD Panel` | LCD model |
| `Touch Selection → Enable Touch Panel` | Enable when present (disabled by default) |
| `Touch Selection → Touch Controller` | GT911, AXS15260D or ST7123 (in-cell) |
| `Display Test Demo → Run native LCD test instead of LVGL` | Enable native test, or leave disabled for HMI |

Display and touch selections are independent. For example, H028A29 may use GT911 or AXS15260D. ST7123 uses the board touch I²C bus (address `0x55`, 100 kHz), the BSP touch RST (active low) and INT (falling edge).

After flashing, verify `Board`, `Panel` and `Screen` in the boot log.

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

## Peripheral Configuration

### Wi-Fi

ESP32-S3 uses native Wi-Fi. ESP32-P4 uses the board's ESP32-C6 via `esp_wifi_remote 1.5.1` and `esp_hosted 2.12.3`. Both use standard `esp_wifi_*` APIs without a separate Wi-Fi demo switch.

Wi-Fi starts on the first visit to the Wi-Fi page and attempts to connect to the default network configured via `ESP_WIFI_SSID` and `ESP_WIFI_PASS` in [`components/wifi/wifi_init.c`](components/wifi/wifi_init.c). Do not commit real network credentials to a public repository.

To change networks, select `Disconnect`, `Scan`, a network, enter its password and select `Connect`. Enter the SSID manually for hidden networks; leave the password empty for open networks. The demo supports 2.4 GHz open networks and WPA2/WPA3 Personal. The connection stays active after leaving the page. GUI-entered credentials are session-only; reboot restores the code defaults.

#### ESP32-P4 and ESP32-C6 setup

The C6 requires matching **Hosted 2.12.3 SDIO firmware**. DEMO-A02 defaults to SDMMC Slot 1, 4-bit, 20 MHz.

| Signal | P4 (BSP_SD2) | C6 |
| --- | --- | --- |
| CLK | GPIO47 | GPIO19 |
| CMD | GPIO46 | GPIO18 |
| D0 / D1 | GPIO48 / GPIO49 | GPIO20 / GPIO21 |
| D2 / D3 | GPIO50 / GPIO51 | GPIO22 / GPIO23 |
| Reset | I/O expander P00 | EN |

See `Component config → ESP-Hosted` and [`sdkconfig.defaults.esp32p4`](sdkconfig.defaults.esp32p4). The supplied patch implements reset via P00; keep Hosted host deep sleep disabled.

Build the P4 project first to download dependencies. Then, from the project root in the active ESP-IDF terminal:

```powershell
python tools/build_c6_hosted.py
cd build/c6_hosted_2_12_3
idf.py -B out -p COM7 flash
cd ../..
```

Replace `COM7` with the C6 serial port and put the C6 into download mode. The script builds for 4 MB C6 flash. For a separate flashing tool, flash `build/c6_hosted_2_12_3/out/esp_hosted_2.12.3_esp32c6_sdio_stream.bin` at `0x0`. If matching firmware is already installed, the C6 need not be reflashed; flash the P4 from the project root.

### Ethernet

On supported boards, connect the Ethernet cable and inspect link status and DHCP-assigned IP information on the Ethernet page.

### CSI camera (ESP32P4-DEMO-A02_V0)

Supports **SC2336 / OV5647** camera modules used with the official EV Board. Enable `CSI Camera Demo → Enable CSI camera preview`; PSRAM is required. DEMO-A02 shares I2C0 between camera and touch (**SDA GPIO27, SCL GPIO26**). Connect power and differential signals according to the camera module pinout.

The page detects the camera automatically. `Pause` freezes preview, `Resume` resumes, `Restart` stops and redetects the camera, and `Back` releases camera resources. Detection or capture errors appear on the page and in `CSI_CAMERA` serial logs.

### SD card

DEMO-A02 uses BSP_SD1 / SDMMC Slot 0, separate from C6 Slot 1. Enable SD initialization, insert a FAT-formatted card and reboot. `sdcard_init()` is called by `main/main.c` at startup and mounts `/sdcard`. The SD Card page only queries mount status and files. The current S3 board has no defined SD card pins.

## Development Guide

| Path | Purpose |
| --- | --- |
| [`main/main.c`](main/main.c) | Application startup and peripheral initialization |
| [`components/bsp/boards/`](components/bsp/boards/) | Board pin definitions |
| [`components/panel/panels/`](components/panel/panels/) | LCD resolution, timing and MIPI initialization commands (`rgb/`, `dsi/`) |
| [`components/display/`](components/display/), [`components/touch/`](components/touch/) | Display and touch drivers |
| [`components/gui/app/`](components/gui/app/) | Page navigation |
| [`components/gui/ui/`](components/gui/ui/) | Pages, theme and widgets |
| [`components/gui/service/`](components/gui/service/) | Wi-Fi, camera, network and storage services |
| [`components/gui/lv_init.c`](components/gui/lv_init.c) | LVGL display and touch integration |
| `components/wifi/`, `ethernet/`, `sdcard/` | Peripheral initialization |
| [`main/CMakeLists.txt`](main/CMakeLists.txt) | Test image generation and partition flashing |
| [`cmake/patches/`](cmake/patches/) | LVGL, C6 reset and ST7123 compatibility patches |

To add a panel, create its parameter header under `components/panel/panels/` and update `components/panel/panel.h` and `components/display/Kconfig.projbuild`. Touch selection remains independent.

To add a page, implement the UI in `components/gui/ui/`, wrap hardware operations in `service/`, and update `app/`, `ui/ui_launcher.c` and `components/gui/CMakeLists.txt`.

The project uses the ESP Component Registry's `esp_lvgl_port`, with dependency versions pinned in `dependencies.lock`. Use `lvgl_port_lock(0)` and `lvgl_port_unlock()` when calling LVGL from other tasks. During builds, Git applies compatibility patches to source copies under `build/`; review `cmake/patches/` when upgrading dependencies.

## Troubleshooting & Support

- **Build fails:** verify ESP-IDF version, component downloads, Pillow (when an image is present), target and memory settings.
- **No display:** check boot log board/panel/resolution, interface selection, FPC, supply and adapter compatibility.
- **No touch:** confirm that touch is enabled and the selected controller matches the actual hardware.
- **P4 Wi-Fi unavailable:** verify the matching C6 Hosted firmware and SDIO configuration.

For technical questions or reproducible bugs, use [GitHub Issues](https://github.com/HotDisplay/esp32-hmi-demo/issues). Include the board, panel, target, ESP-IDF version, configuration, steps to reproduce and relevant serial logs. Remove passwords and other sensitive information before posting.

## About HOTLCD

HOTLCD (深圳市鑫洪泰电子科技有限公司) provides LCD displays and display module solutions. Contact us for product specifications, evaluation hardware and customization inquiries.

[Product Website](https://cn.display-lcd.com) · [GitHub](https://github.com/HotDisplay) · [lcd@hotlcd.com](mailto:lcd@hotlcd.com)

No repository-wide license file was present when this documentation was prepared. Public source access does not itself grant a general redistribution or commercial-use license; contact HOTLCD for applicable terms.
