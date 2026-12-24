#!/usr/bin/env python3
"""Run allocation and initialization fault checks on the host C compiler."""

import argparse
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]

CHECKS = r"""
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef int esp_err_t;
typedef void *esp_lcd_panel_handle_t;
typedef void *esp_lcd_touch_handle_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_ERR_NOT_SUPPORTED 262
#define ESP_ERR_INVALID_ARG 258
#define ESP_ERR_TIMEOUT 263
#define ESP_ERR_NOT_FOUND 261
#define ESP_ERR_INVALID_STATE 259
#define ESP_ERR_NVS_NO_FREE_PAGES 0x110d
#define ESP_ERR_NVS_NEW_VERSION_FOUND 0x1110
#define ESP_LOGI(tag, ...) ((void)(tag))
#define ESP_LOGW(tag, ...) ((void)(tag))
#define ESP_LOGE(tag, ...) ((void)(tag))
#define ESP_RETURN_ON_ERROR(x, tag, ...) do { esp_err_t e_ = (x); if (e_) return e_; } while (0)
#define ESP_RETURN_VOID_ON_ERROR(x, tag, ...) do { if ((x) != ESP_OK) return; } while (0)
#define ESP_RETURN_ON_FALSE(x, e, tag, ...) do { if (!(x)) return (e); } while (0)
#define ESP_GOTO_ON_ERROR(x, label, tag, ...) do { esp_err_t e_ = (x); if (e_) { ret=e_; goto label; } } while (0)
#define ESP_ERROR_CHECK_WITHOUT_ABORT(x) ((void)(x))
#define ESP_ERROR_CHECK(x) assert((x) == ESP_OK)
static void passed(const char *name) { printf("PASS %s\n", name); }
"""

TOUCH_STUB = r"""
#define GPIO_NUM_NC -1
#define BSP_CTP_INT 52
#define BSP_I2C0_SDA 27
#define BSP_I2C0_SCL 26
#define BSP_TOUCH_X_MAX 800
#define BSP_TOUCH_Y_MAX 480
#define BSP_TOUCH_SWAP_XY 0
#define I2C_CLK_SRC_DEFAULT 0
#define I2C_NUM_0 0
#define pdMS_TO_TICKS(x) (x)
#define pdTICKS_TO_MS(x) (x)
typedef unsigned TickType_t;
typedef void *i2c_master_bus_handle_t;
typedef void *esp_lcd_panel_io_handle_t;
typedef struct { int clk_source, sda_io_num, scl_io_num, i2c_port, glitch_ignore_cnt;
                 struct { bool enable_internal_pullup; } flags; } i2c_master_bus_config_t;
typedef struct { int dev_addr, scl_speed_hz; } esp_lcd_panel_io_i2c_config_t;
typedef struct { int dev_addr; } esp_lcd_touch_io_gt911_config_t;
typedef esp_lcd_touch_io_gt911_config_t esp_lcd_touch_io_axs15260d_config_t;
typedef struct { int x_max, y_max, rst_gpio_num, int_gpio_num; struct { int reset, interrupt; } levels;
                 struct { bool swap_xy; } flags; void *driver_data; } esp_lcd_touch_config_t;
#define ESP_LCD_TOUCH_IO_I2C_GT911_CONFIG() ((esp_lcd_panel_io_i2c_config_t){0x5d, 400000})
#define ESP_LCD_TOUCH_IO_I2C_AXS15260D_CONFIG() ((esp_lcd_panel_io_i2c_config_t){0x3b, 400000})
#define ESP_LCD_TOUCH_IO_I2C_ST7123_CONFIG() ((esp_lcd_panel_io_i2c_config_t){0x55, 100000})
static int bus_err, rst_err, io_err, driver_err, del_err, probe_err;
static int bus_creates, driver_calls, io_creates, io_deletes, bus_deletes, probes, rst_gpio;
static int rst_calls, int_releases;
static char i2c_bus, touch_io, touch_dev;
static esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *cfg, i2c_master_bus_handle_t *out)
{
    assert(cfg->i2c_port == I2C_NUM_0);
    ++bus_creates;
    if (!bus_err) *out = &i2c_bus;
    return bus_err;
}
static esp_err_t i2c_del_master_bus(i2c_master_bus_handle_t bus)
{
    assert(bus == &i2c_bus);
    ++bus_deletes;
    return ESP_OK;
}
static esp_err_t bsp_touch_set_reset(int level) { (void)level; ++rst_calls; return rst_err; }
static esp_err_t bsp_touch_set_int(int level) { assert(level == 0); return ESP_OK; }
static esp_err_t bsp_touch_release_int(void) { ++int_releases; return ESP_OK; }
static void vTaskDelay(unsigned ticks) { assert(ticks); }
static unsigned xTaskGetTickCount(void) { return 0; }
static void xTaskDelayUntil(unsigned *last, unsigned ticks) { assert(*last == 0 && ticks); }
static const char *esp_err_to_name(esp_err_t err) { (void)err; return "mock error"; }
static esp_err_t i2c_master_probe(i2c_master_bus_handle_t bus, int addr, int timeout)
{
    assert(bus == &i2c_bus && addr == 0x55 && timeout > 0);
    ++probes;
    return probe_err;
}
static esp_err_t esp_lcd_new_panel_io_i2c(i2c_master_bus_handle_t bus,
                                         esp_lcd_panel_io_i2c_config_t *cfg, esp_lcd_panel_io_handle_t *out)
{
    assert(bus == &i2c_bus && (cfg->scl_speed_hz == 100000 || cfg->scl_speed_hz == 400000));
    ++io_creates;
    if (!io_err) *out = &touch_io;
    return io_err;
}
static esp_err_t esp_lcd_panel_io_del(esp_lcd_panel_io_handle_t io)
{
    assert(io == &touch_io && bus_deletes == 0);
    ++io_deletes;
    return del_err;
}
static esp_err_t new_touch(esp_lcd_panel_io_handle_t io, esp_lcd_touch_config_t *cfg, esp_lcd_touch_handle_t *out)
{
    assert(io == &touch_io && cfg->int_gpio_num == BSP_CTP_INT);
    ++driver_calls;
    rst_gpio = cfg->rst_gpio_num;
    if (!driver_err) *out = &touch_dev;
    return driver_err;
}
#define esp_lcd_touch_new_i2c_gt911 new_touch
#define esp_lcd_touch_new_i2c_axs15260d new_touch
#define esp_lcd_touch_new_i2c_st7123 new_touch
"""

TOUCH_TEST = r"""
static void init_case(void)
{
    bus_err = rst_err = io_err = driver_err = del_err = probe_err = ESP_OK;
    bus_creates = driver_calls = io_creates = io_deletes = bus_deletes = probes = 0;
    rst_calls = int_releases = 0;
    rst_gpio = -99;
}
int main(void)
{
    esp_lcd_touch_handle_t out = &touch_dev;
#ifdef BASELINE_PROBE
    rst_err = ESP_ERR_TIMEOUT;
    assert(touch_init(&out) == ESP_OK && driver_calls == 1 && rst_gpio == 0);
    passed("baseline.P4-GT911 reset=263 driver-called with GPIO0");
#elif !defined(CONFIG_DISPLAY_USE_TOUCHPAD)
    assert(touch_init(&out) == ESP_OK && !out && !bus_creates && !rst_calls);
    passed("disabled.ESP_OK handle=NULL no bus");
#else
    init_case();
    rst_err = ESP_ERR_TIMEOUT;
    assert(touch_init(&out) == rst_err && !out && !driver_calls && !io_creates && bus_deletes == 1);
#if CONFIG_BSP_TOUCH_GT911
    assert(int_releases == 1);
#endif
    passed("reset.263 handle=NULL driver/IO not called bus released");
    init_case();
    rst_err = ESP_ERR_NOT_SUPPORTED;
    assert(touch_init(&out) == rst_err && !out && !driver_calls && bus_deletes == 1);
    passed("reset-unsupported.262 handle=NULL no driver");
    init_case();
    bus_err = ESP_ERR_INVALID_STATE;
    assert(touch_init(&out) == bus_err && !out && !bus_deletes && !driver_calls && !rst_calls);
    passed("bus-create.259 existing bus not touched");
    init_case();
    io_err = ESP_ERR_TIMEOUT;
    assert(touch_init(&out) == io_err && !out && bus_deletes == 1 && !io_deletes && !driver_calls);
    passed("io-create.263 bus released no IO delete");
    init_case();
    driver_err = ESP_ERR_NOT_FOUND;
    assert(touch_init(&out) == driver_err && !out && driver_calls == 1 && rst_gpio == GPIO_NUM_NC);
    assert(io_deletes == 1 && bus_deletes == 1);
    passed("driver-create.261 IO then bus released");
    init_case();
    driver_err = ESP_ERR_NOT_FOUND;
    del_err = ESP_ERR_INVALID_STATE;
    assert(touch_init(&out) == driver_err && !out && io_deletes == 1 && !bus_deletes);
    passed("io-cleanup.259 root=261 bus retained");
#ifdef CONFIG_BSP_TOUCH_ST7123
    init_case();
    probe_err = ESP_ERR_NOT_FOUND;
    assert(touch_init(&out) == probe_err && !out && probes == 5 && !driver_calls && !io_creates && bus_deletes == 1);
    passed("probe.261 all four post-reset probes failed");
#endif
    init_case();
    assert(touch_init(&out) == ESP_OK && out == &touch_dev && rst_gpio == GPIO_NUM_NC);
    assert(!io_deletes && !bus_deletes);
    passed("success.ESP_OK handle and bus retained");
#endif
}
"""

APP_STUB = r"""
#define CONFIG_SOC_EMAC_SUPPORTED 1
static int nvs_first, nvs_final, erase_err, nvs_calls, erases;
static int bsp_err, display_err, touch_err, sd_err, lv_err, eth_err, bl_err;
static int displays, touches, lvs, lights, networks;
static int demos, lock_fails, locked, native_runs;
static char panel_data, touch_data;
static esp_err_t nvs_flash_init(void) { return nvs_calls++ ? nvs_final : nvs_first; }
static esp_err_t nvs_flash_erase(void) { ++erases; return erase_err; }
static esp_err_t esp_netif_init(void) { return ESP_OK; }
static esp_err_t esp_event_loop_create_default(void) { return ESP_OK; }
static const char *bsp_board_name(void) { return "test board"; }
static const char *panel_get_name(void) { return "test panel"; }
static uint16_t panel_get_width(void) { return 800; }
static uint16_t panel_get_height(void) { return 480; }
static const char *esp_err_to_name(esp_err_t err) { (void)err; return "mock error"; }
static esp_err_t bsp_init(void) { return bsp_err; }
static esp_err_t display_init(esp_lcd_panel_handle_t *panel)
{
    ++displays;
    if (!display_err) *panel = &panel_data;
    return display_err;
}
static esp_err_t touch_init(esp_lcd_touch_handle_t *touch)
{
    ++touches;
    if (!touch_err) *touch = &touch_data;
    return touch_err;
}
static esp_err_t sdcard_init(void) { return sd_err; }
static esp_err_t lvgl_init(esp_lcd_panel_handle_t panel, esp_lcd_touch_handle_t touch)
{
    assert(panel == &panel_data && touch == (touch_err ? NULL : &touch_data));
    ++lvs;
    return lv_err;
}
static bool lvgl_port_lock(int timeout) {
    assert(timeout == 0 && !locked);
    return locked = !lock_fails;
}
static void lvgl_port_unlock(void) { assert(locked); locked = 0; }
static void app_hmi_demo(void) { assert(locked && !lights && lvs == 1); ++demos; }
static esp_err_t bsp_backlight_enable(void) { assert(!locked && demos == 1); ++lights; return bl_err; }
static esp_err_t ethernet_init(void) { ++networks; return eth_err; }
#if CONFIG_DISPLAY_TEST_DEMO
static esp_err_t display_test_run(esp_lcd_panel_handle_t panel) {
    assert(panel == &panel_data);
    ++native_runs;
    return ESP_OK;
}
#endif
"""

APP_TEST = r"""
static void init_case(void)
{
    nvs_first = nvs_final = erase_err = bsp_err = display_err = touch_err = sd_err = lv_err = eth_err = bl_err = 0;
    nvs_calls = erases = displays = touches = lvs = lights = networks = 0;
    demos = lock_fails = locked = native_runs = 0;
}
int main(void)
{
    init_case();
#if CONFIG_DISPLAY_TEST_DEMO
    app_main();
    assert(displays == 1 && native_runs == 1 && !touches && !lvs && !demos && !lights && !networks);
    passed("native startup skips LVGL and HMI");
#else
    nvs_first = ESP_ERR_INVALID_STATE;
    app_main();
    assert(nvs_calls == 1 && !erases && !displays);
    passed("nvs-other.259 startup stops no erase");
    init_case();
    nvs_first = ESP_ERR_NVS_NO_FREE_PAGES;
    nvs_final = ESP_ERR_TIMEOUT;
    app_main();
    assert(nvs_calls == 2 && erases == 1 && !displays);
    passed("nvs-retry.263 one permitted erase then startup stops");
    init_case();
    nvs_first = ESP_ERR_NVS_NEW_VERSION_FOUND;
    erase_err = ESP_ERR_TIMEOUT;
    app_main();
    assert(nvs_calls == 1 && erases == 1 && !displays);
    passed("nvs-erase.263 no retry after erase failure");
    init_case();
    bsp_err = ESP_ERR_TIMEOUT;
    app_main();
    assert(!displays && !lights);
    passed("bsp.263 no display or backlight");
    init_case();
    display_err = ESP_FAIL;
    app_main();
    assert(displays == 1 && !touches && !lights);
    passed("display.-1 no touch or backlight");
    init_case();
    touch_err = ESP_ERR_NOT_FOUND;
    sd_err = ESP_ERR_TIMEOUT;
    eth_err = ESP_ERR_INVALID_STATE;
    app_main();
    assert(touches == 1 && lvs == 1 && demos == 1 && lights == 1 && networks == 1);
    passed("optional.touch=261 SD=263 Ethernet=259 HMI and backlight started");
    init_case();
    lv_err = ESP_FAIL;
    app_main();
    assert(lvs == 1 && !demos && !lights);
    passed("lvgl.-1 backlight not called");
    init_case();
    lock_fails = 1;
    app_main();
    assert(lvs == 1 && !locked && !demos && !lights && !networks);
    passed("HMI-lock.263 port context kept, no HMI or backlight");
    init_case();
    bl_err = ESP_ERR_TIMEOUT;
    app_main();
    assert(lights == 1 && !networks);
    passed("backlight.263 startup reports failure");
#endif
}
"""

LV_STUB = r"""
#define CONFIG_DISPLAY_INTERFACE_RGB 1
#define CONFIG_DISPLAY_RGB_BOUNCE_LINES 10
#define CONFIG_DISPLAY_USE_TOUCHPAD 1
#define LV_COLOR_FORMAT_RGB565 1
#define LV_COLOR_FORMAT_RGB888 2
#define DISPLAY_RGB565 1
#define DISPLAY_FRAMEBUFFER_COUNT 2
#define DISPLAY_FRAME_PIXELS(width, height) ((size_t)(width) * (height))
#define LCD_H_RES 800
#define LCD_V_RES 480
#define LCD_NUM_FB 2
typedef char lv_display_t;
typedef struct { int task_priority, task_stack, task_max_sleep_ms, timer_period_ms; } lvgl_port_cfg_t;
#define ESP_LVGL_PORT_INIT_CONFIG() ((lvgl_port_cfg_t){0})
typedef struct { void *panel_handle; int buffer_size, double_buffer, hres, vres, color_format;
                 struct { bool buff_spiram, direct_mode; } flags; } lvgl_port_display_cfg_t;
typedef struct { struct { bool bb_mode, avoid_tearing; } flags; } lvgl_port_display_rgb_cfg_t;
static char disp;
static int port_err, display_fails, touch_fails, deinit, add_touch;
static esp_err_t lvgl_port_init(lvgl_port_cfg_t *cfg)
{
    assert(cfg->task_priority == 10 && cfg->task_stack == 12 * 1024 && cfg->timer_period_ms == 2);
    return port_err;
}
static esp_err_t lvgl_port_deinit(void) { ++deinit; return ESP_OK; }
static lv_display_t *lvgl_port_add_disp_rgb(const lvgl_port_display_cfg_t *cfg, const lvgl_port_display_rgb_cfg_t *rgb)
{
    assert(cfg->double_buffer && cfg->flags.direct_mode && rgb->flags.avoid_tearing);
    return display_fails ? NULL : &disp;
}
static void *gui_touch_add(lv_display_t *display, esp_lcd_touch_handle_t touch)
{
    assert(display == &disp && touch);
    ++add_touch;
    return touch_fails ? NULL : &disp;
}
"""
LV_TEST = r"""
int main(void)
{
    port_err = ESP_ERR_TIMEOUT;
    assert(lvgl_init(&disp, NULL) == port_err && !deinit);
    passed("port-init.263 original error");
    port_err = ESP_OK;
    display_fails = 1;
    assert(lvgl_init(&disp, &disp) == ESP_FAIL && deinit == 1 && !add_touch);
    passed("display-registration.-1 port deinit no HMI");
    deinit = 0;
    display_fails = 0;
    assert(lvgl_init(&disp, NULL) == ESP_OK && !deinit && !add_touch);
    passed("display-only init requires neither HMI nor the application lock");
    touch_fails = 1;
    assert(lvgl_init(&disp, &disp) == ESP_OK && add_touch == 1 && !deinit);
    passed("touch-registration.ESP_OK LVGL initialized without input");
}
"""


BSP_STUB = r"""
#define BSP_USE_IO_EXPANDER
#define I2C_NUM_1 1
#define I2C_CLK_SRC_DEFAULT 0
#define BSP_I2C1_SDA 53
#define BSP_I2C1_SCL 54
#define BSP_BACKLIGHT_EN -1
#define BSP_BACKLIGHT_PWM 5
#define BSP_BOARD_NAME "P4"
#define LEDC_LOW_SPEED_MODE 0
#define LEDC_TIMER_0 0
#define LEDC_TIMER_10_BIT 10
#define LEDC_AUTO_CLK 0
#define LEDC_CHANNEL_0 0
#define LEDC_INTR_DISABLE 0
#define ESP_IO_EXPANDER_I2C_TCA9555_ADDRESS_010 0x22
typedef void *i2c_master_bus_handle_t;
typedef void *esp_io_expander_handle_t;
typedef struct { int i2c_port, sda_io_num, scl_io_num, clk_source; } i2c_master_bus_config_t;
typedef struct { int speed_mode, timer_num, duty_resolution, freq_hz, clk_cfg; bool deconfigure; } ledc_timer_config_t;
typedef struct { int speed_mode, channel, timer_sel, intr_type, gpio_num, duty; } ledc_channel_config_t;
static const char *TAG = "BSP";
static uint32_t s_backlight_brightness;
static esp_io_expander_handle_t s_io_expander;
static i2c_master_bus_handle_t s_io_expander_i2c_bus;
static char bus, expander;
static int create_error, bus_release_error, timer_error, channel_error;
static int bus_deletes, device_deletes, timer_pauses, timer_deletes, channels;
static const char *esp_err_to_name(esp_err_t err) { (void)err; return "mock error"; }
static esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *cfg, i2c_master_bus_handle_t *out)
{
    assert(cfg->i2c_port == I2C_NUM_1 && cfg->sda_io_num == 53 && cfg->scl_io_num == 54);
    *out = &bus;
    return ESP_OK;
}
static esp_err_t i2c_del_master_bus(i2c_master_bus_handle_t value)
{
    assert(value == &bus);
    ++bus_deletes;
    return bus_release_error;
}
static esp_err_t esp_io_expander_new_i2c_tca95xx_16bit(i2c_master_bus_handle_t b,
                                                       int address, esp_io_expander_handle_t *out)
{
    assert(b == &bus && address == 0x22);
    if (!create_error) *out = &expander;
    return create_error;
}
static esp_err_t esp_io_expander_del(esp_io_expander_handle_t value)
{
    assert(value == &expander && !bus_deletes);
    ++device_deletes;
    return ESP_OK;
}
static esp_err_t ledc_timer_config(const ledc_timer_config_t *cfg)
{
    assert(cfg->freq_hz == 20000 && cfg->duty_resolution == 10);
    if (cfg->deconfigure) {
        assert(timer_pauses == 1);
        ++timer_deletes;
        return ESP_OK;
    }
    return timer_error;
}
static esp_err_t ledc_timer_pause(int mode, int timer)
{
    assert(mode == LEDC_LOW_SPEED_MODE && timer == LEDC_TIMER_0);
    ++timer_pauses;
    return ESP_OK;
}
static esp_err_t ledc_channel_config(const ledc_channel_config_t *cfg)
{
    assert(cfg->duty == 0 && cfg->gpio_num == BSP_BACKLIGHT_PWM);
    ++channels;
    return channel_error;
}
"""

BSP_TEST = r"""
static void init_case(void)
{
    create_error = bus_release_error = timer_error = channel_error = 0;
    bus_deletes = device_deletes = timer_pauses = timer_deletes = channels = 0;
    s_io_expander = s_io_expander_i2c_bus = NULL;
}
int main(void)
{
    init_case();
    create_error = ESP_ERR_TIMEOUT;
    assert(bsp_init() == create_error && bus_deletes == 1 && !s_io_expander_i2c_bus && !channels);
    passed("expander.263 bus released PWM not configured");
    init_case();
    create_error = ESP_ERR_TIMEOUT;
    bus_release_error = ESP_ERR_INVALID_STATE;
    assert(bsp_init() == create_error && bus_deletes == 1 && s_io_expander_i2c_bus && !channels);
    passed("expander-cleanup.259 bus retained root=263");
    init_case();
    timer_error = ESP_ERR_INVALID_ARG;
    assert(bsp_init() == timer_error && device_deletes == 1 && bus_deletes == 1 && !channels);
    passed("LEDC-timer.258 expander then bus released");
    init_case();
    channel_error = ESP_ERR_INVALID_ARG;
    assert(bsp_init() == channel_error && channels == 1 && timer_pauses == 1 && timer_deletes == 1);
    assert(device_deletes == 1 && bus_deletes == 1);
    passed("LEDC-channel.258 timer and board resources released");
}
"""


def bsp_functions():
    source = body("components/bsp/bsp.c")
    functions = ("bsp_io_expander_init", "bsp_backlight_init", "bsp_init")
    return "\n".join(re.search(rf"(?ms)^(?:static )?esp_err_t {name}\([^)]*\) \{{.*?^\}}",
                               source)[0] for name in functions)


def body(relative, baseline=None):
    if baseline:
        source = subprocess.check_output(["git", "show", f"{baseline}:{relative}"], cwd=ROOT).decode("utf-8")
    else:
        source = (ROOT / relative).read_text(encoding="utf-8")
    # Use the code under test with API declarations supplied by the host stubs.
    return re.sub(r"(?m)^\s*#include [^\n]+", "", source)


def run(cc, temp, name, flags, source):
    unit = temp / f"{name}.c"
    exe = temp / f"{name}.exe"
    unit.write_text(source, encoding="utf-8")
    cmd = [cc, "-std=gnu11", "-Werror=implicit-function-declaration", *flags, str(unit), "-o", str(exe)]
    print(f"CASE {name} {subprocess.list2cmdline(cmd)}", flush=True)
    subprocess.run(cmd, check=True)
    subprocess.run([str(exe)], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="gcc", help="Host GCC command")
    parser.add_argument("--baseline", help="Reproduce the earlier GPIO0 path using this Git revision")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="hotlcd-init-") as folder:
        temp = Path(folder)
        if args.baseline:
            run(args.cc, temp, "before", ["-DBASELINE_PROBE", "-DCONFIG_DISPLAY_USE_TOUCHPAD",
                                         "-DCONFIG_BSP_TOUCH_GT911"],
                CHECKS + TOUCH_STUB + body("components/touch/touch.c", args.baseline) + TOUCH_TEST)
        touch = CHECKS + TOUCH_STUB + body("components/touch/touch.c") + TOUCH_TEST
        for chip in ("GT911", "AXS15260D", "ST7123"):
            run(args.cc, temp, chip, ["-DCONFIG_DISPLAY_USE_TOUCHPAD", f"-DCONFIG_BSP_TOUCH_{chip}"], touch)
        run(args.cc, temp, "touch-disabled", [], touch)
        run(args.cc, temp, "application", [], CHECKS + APP_STUB + body("main/main.c") + APP_TEST)
        run(args.cc, temp, "native", ["-DCONFIG_DISPLAY_TEST_DEMO=1"],
            CHECKS + APP_STUB + body("main/main.c") + APP_TEST)
        run(args.cc, temp, "lvgl", [], CHECKS + LV_STUB + body("components/gui/lv_init.c") + LV_TEST)
        run(args.cc, temp, "bsp", [], CHECKS + BSP_STUB + bsp_functions() + BSP_TEST)


if __name__ == "__main__":
    main()
