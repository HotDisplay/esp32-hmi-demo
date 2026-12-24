# Isolated build profiles

[简体中文](README_CN.md)

These profiles were used for compile verification. Board and panel compatibility on physical hardware is pending.

| Profile | Regression cases | Board / panel / touch | Flash and PSRAM | Display options |
|---|---|---|---|---|
| `s3-rgb` | SH / SN | ESP32-S3 HTM-H050A29-ESP-A01_V0 / RGB H050A29 / GT911 | 8 MB Flash, octal PSRAM at 120 MHz | RGB565, 10 bounce buffer lines |
| `p4-rgb` | RH / RN | ESP32-P4 ESP32P4-DEMO-A02_V0 / RGB H070A32 / GT911 | 16 MB Flash, HEX PSRAM at 200 MHz | RGB565, CSI and PPA enabled, 20 bounce buffer lines |
| `p4-mipi` | MH / MN | ESP32-P4 ESP32P4-DEMO-A02_V0 / DSI H028A29 / AXS15260D | 16 MB Flash, HEX PSRAM at 200 MHz | RGB888, CSI and PPA enabled |

P4 inherits Hosted C6 SDIO (slot 1, 4-bit, 20 MHz, host power saving off), the board's SD and Ethernet support, and the applicable component patches. S3 uses native Wi-Fi. The flash image settings are DOUT/80 MHz for S3 and DIO/80 MHz for P4. See each build's `flasher_args.json` for actual image settings and offsets.

## Commands

Activate ESP-IDF 6.0 and its Python environment. Install Pillow in that environment if building with a test image.

```powershell
python tools/build_profile.py --list
python tools/build_profile.py --profile s3-rgb --mode hmi --output ../hotlcd-s3-hmi
python tools/build_profile.py --profile p4-rgb --mode native --output ../hotlcd-p4-native
python tools/build_profile.py --all --output ../hotlcd-regression
```

HMI is the single-profile default. Native runs the LCD test at startup in place of the HMI. `--configure-only` checks Kconfig and dependency resolution without compiling. The shared compiler cache is enabled by default. Use `--no-ccache` to disable it. A failed case returns a nonzero exit.

The default output is `../esp32-hmi-workspace/builds`. Re-run the same command to reuse the case. The runner syncs changed inputs and removes stale inputs it previously copied, provided their contents still match its record. New source files participate before staging. Use a fresh `--output` for a case with a different target, profile identity, ESP-IDF installation, or compiler version.

Each case owns its generated `sdkconfig`, component tree, lock and CMake build directory. See `reconfigure.log`, `build.log`, `size.log`, `result.json` and `source-inputs.json` in each case and `summary-<case>.json` (or `summary.json` for `--all`) at the run root. Firmware, bootloader, partition table, `display_test_image.bin` and `flasher_args.json` are under the case's `b/` directory.

On Windows, prefer a short output path. Component archives can contain deeply nested filenames that exceed the Windows path limit during extraction.

## Configuration and dependencies

The order is common defaults, IDF's automatic target defaults, then the generated profile and mode values. The tool checks requested values against the generated config and stops on a Kconfig fallback. Ordinary source changes use the existing CMake build. Changes to defaults, the profile, or an edited sdkconfig trigger fresh configuration and retain a local copy of the previous sdkconfig.

`locks/esp32s3.lock` and `locks/esp32p4.lock` contain the approved component sets. The runner verifies resolved versions, hashes, paths and package integrity. IDF can download missing packages, or seed them from a matching read-only component tree with `--component-cache PATH`. Shared download and compiler caches live under `../esp32-hmi-workspace/cache`.

The capacity check reads generated binary sizes, the binary partition table and flash addresses. A region at or above 90% emits a warning. The 10% headroom is an early review threshold for normal build growth. Overflow or an invalid layout fails the run. P4 bootloader has 16 bytes of headroom in the verified baseline. Log or toolchain changes can consume that space.

## Custom builds and new profiles

Use the normal `idf.py set-target`, `idf.py menuconfig` and `idf.py build` in a developer checkout. For experimentation after configuring a profile, run `idf.py -B b menuconfig` from that isolated case with the same IDF environment. The next profile run restores its profile configuration if the effective sdkconfig was edited.

To add a profile, copy an existing JSON file, assign a unique case prefix, and update the target, description and only the required `CONFIG_` settings. The mode is selected through the CLI. Reuse the target lock if the component set matches. For a deliberately different component set, review a separately generated lock and set the JSON `lock` field to its filename stem under `locks/`. Re-run both modes and compare effective configuration, dependencies and capacity. H048A02 remains pending parameter verification.

## Adding a board

1. Add a header under [BSP boards](../components/bsp/boards/) and describe the actual wiring with `BSP_HAS_*`, pin definitions and bus resources. Use `BSP_CTP_RST` for direct touch reset or `BSP_IOEXP_CTP_RST` for expander-controlled reset. For an SD slot, specify its number, bus width and pins. Declare Ethernet only when the board has PHY wiring.
2. Add the board and target constraint to [BSP Kconfig](../components/bsp/Kconfig.projbuild) and select the header in [bsp.h](../components/bsp/bsp.h). Enable the relevant IDF options and add any required peripheral dependencies or board-specific setup. For Hosted Wi-Fi, check the transport, pins and reset hook.
3. Add a JSON profile as described above and build both HMI and Native. The existing Launcher and feature pages use board interfaces and build options. Drivers and services report startup, link, mount and camera preview status. Follow the builds with regression tests on the board.

## Adding a panel and querying its information

The BSP owns board pins, capabilities, power, reset and backlight. Panel owns the model, resolution, timings, MIPI commands and touch coordinates. Add the parameter header under `components/panel/panels/rgb/` or `panels/dsi/`. Add the option in `components/display/Kconfig.projbuild` and select that header in `components/panel/panel.h`. Follow the existing `panel_<lowercase-model>.h` and Kconfig naming conventions so the image build can locate the selected header.

Include `panel_info.h` to query screen information. Replace `bsp_panel_name()`, `bsp_get_screen_width()` and `bsp_get_screen_height()` with `panel_get_name()`, `panel_get_width()` and `panel_get_height()`, respectively. Include `panel.h` explicitly when you need timings, framebuffer count or touch coordinates. Declare `PRIV_REQUIRES panel` when only implementation files include Panel headers, or `REQUIRES panel` when a public header includes one.

If a caller obtained RGB LCD or touch driver declarations through `bsp.h` or `display.h`, include the corresponding driver header directly and declare its component dependency.
## RGB refresh strategy

Select the strategy in `Display Selection → RGB refresh strategy`. The 10-line and 20-line modes use bounce buffers with LVGL `bb_mode` enabled. RGB defaults to 10 lines, or 20 on ESP32-P4 with CSI, including Native mode. A P4 profile can explicitly select a bounce-buffer size without changing Camera settings.

Direct DMA uses zero bounce lines and disables `bb_mode`. It keeps the existing ESP32-P4, CSI, HMI, ESP-IDF 6.0.0 and esp_lvgl_port 2.9.0 requirements. Existing `CONFIG_GUI_CSI_CAMERA_RGB_DIRECT_DMA=y` settings still select it. In profiles and sdkconfig defaults, request only one choice member. The profile runner rejects requests that Kconfig cannot honor. Display stability with CSI, Wi-Fi and Direct DMA still needs board testing.
