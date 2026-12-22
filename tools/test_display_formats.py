#!/usr/bin/env python
"""Check the converter, native test pixels and image validation on the host."""

import argparse
from pathlib import Path
import struct
import subprocess
import tempfile

from PIL import Image

from convert_test_image import convert

ROOT = Path(__file__).resolve().parents[1]
DISPLAY = ROOT / "components/display"
COLORS = [(255, 0, 0), (0, 255, 0), (0, 0, 255), (255, 255, 255),
          (0, 0, 0), (255, 191, 0), (136, 136, 136)]
RGB565 = bytes.fromhex("00 f8 e0 07 1f 00 ff ff 00 00 e0 fd 51 8c")
BGR888 = bytes.fromhex("00 00 ff 00 ff 00 ff 00 00 ff ff ff 00 00 00 00 bf ff 88 88 88")
PARTITION_STUB = """
#pragma once
#include <stddef.h>
typedef int esp_err_t;
typedef int esp_partition_mmap_handle_t;
typedef struct { size_t size; } esp_partition_t;
#define ESP_OK 0
#define ESP_PARTITION_TYPE_DATA 1
#define ESP_PARTITION_SUBTYPE_ANY 0
#define ESP_PARTITION_MMAP_DATA 0
const esp_partition_t *esp_partition_find_first(int type, int subtype, const char *name);
esp_err_t esp_partition_mmap(const esp_partition_t *, size_t, size_t, int,
                            const void **, esp_partition_mmap_handle_t *);
void esp_partition_munmap(esp_partition_mmap_handle_t);
"""
HARNESS = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "panel.h"
#include "display_format.h"
#include "display_test_resource.h"

static uint8_t blob[24 + 48];
static esp_partition_t partition = {sizeof(blob)};

const esp_partition_t *esp_partition_find_first(int type, int subtype, const char *name)
{
    return &partition;
}
esp_err_t esp_partition_mmap(const esp_partition_t *p, size_t offset, size_t size, int flags,
                            const void **out, esp_partition_mmap_handle_t *handle)
{
    assert(offset == 0 && size == 24 + DISPLAY_FRAME_BYTES(16, 1));
    *out = blob;
    *handle = 1;
    return ESP_OK;
}
void esp_partition_munmap(esp_partition_mmap_handle_t handle) { assert(handle == 1); }
"""
ASSERTIONS = r"""
int main(int argc, char **argv)
{
    const unsigned patterns[] = {DISPLAY_TEST_RED, DISPLAY_TEST_GREEN, DISPLAY_TEST_BLUE,
        DISPLAY_TEST_WHITE, DISPLAY_TEST_CHECKERBOARD, DISPLAY_TEST_COLOR_BARS, DISPLAY_TEST_GRAYSCALE};
    const unsigned columns[] = {0, 0, 0, 0, 0, 2, 8};
    uint16_t frame[24];
    FILE *f = fopen(argv[1], "rb");
    assert(f != NULL);
    assert(fread(blob, 1, sizeof(blob), f) == 24 + DISPLAY_FRAME_BYTES(16, 1));
    fclose(f);
    for (unsigned i = 0; i < 7; i++) {
        fill_pattern(frame, patterns[i]);
        assert(memcmp((const uint8_t *)frame + columns[i] * DISPLAY_PIXEL_BYTES,
                      blob + 24 + i * DISPLAY_PIXEL_BYTES, DISPLAY_PIXEL_BYTES) == 0);
    }
    display_test_image_t image;
    assert(display_test_image_open(&image));
    assert(image.pixel_bytes == DISPLAY_PIXEL_BYTES && image.width == 16 && image.height == 1);
    display_test_image_close(&image);
    for (unsigned offset = 0; offset <= 20; offset += offset == 0 ? 8 : 4) {
        blob[offset] ^= 1;
        assert(!display_test_image_open(&image) && image.pixels == NULL);
        blob[offset] ^= 1;
    }
    memset(blob + 20, 0, 4);
    assert(!display_test_image_open(&image));
    partition.size = 23;
    assert(!display_test_image_open(&image));
}
"""


def verify(path, cc):
    panel = path / "panel.h"
    panel.write_text("#define LCD_H_RES 16\n#define LCD_V_RES 1\n#define PANEL_MIPI_COLOR_BITS 24\n",
                     encoding="utf-8")
    (path / "bsp.h").write_text("#define RGB_LCD_DATA_BITS 16\n", encoding="utf-8")
    (path / "esp_partition.h").write_text(PARTITION_STUB, encoding="utf-8")
    (path / "esp_log.h").write_text("#define ESP_LOGI(...)\n#define ESP_LOGW(...)\n"
                                   "#define esp_err_to_name(x) \"\"\n", encoding="utf-8")
    png = path / "samples.png"
    image = Image.new("RGB", (16, 1))
    image.putdata(COLORS + [(0, 0, 0)] * 9)
    image.save(png)
    native = (ROOT / "main/display_test.c").read_text(encoding="utf-8")
    fill = native[native.index("static void fill_pattern("):native.index("esp_err_t display_test_run(")]
    constraint = next(line for line in native.splitlines() if line.startswith("_Static_assert(LCD_NUM_FB"))
    for interface, fmt, expected in (("RGB", "rgb565", RGB565), ("MIPI", "bgr888", BGR888)):
        pixel_bytes = len(expected) // 7
        output = path / "test.bin"
        convert(panel, png, fmt, output)
        hdr = struct.pack("<8sIIII", b"LCDTEST1", 16, 1, pixel_bytes, 16 * pixel_bytes)
        assert output.read_bytes() == hdr + expected + bytes(9 * pixel_bytes)
        empty = path / "empty.bin"
        convert(panel, None, fmt, empty)
        assert empty.read_bytes() == struct.pack("<8sIIII", b"LCDTEST1", 16, 1, pixel_bytes, 0)
        (path / "sdkconfig.h").write_text(f"#define CONFIG_DISPLAY_INTERFACE_{interface} 1\n",
                                          encoding="utf-8")
        source = path / "probe.c"
        source.write_text(HARNESS + constraint + "\n" + fill + ASSERTIONS, encoding="utf-8")
        flags = [cc, "-std=c11", "-I", str(path), "-I", str(DISPLAY)]
        exe = path / "probe.exe"
        subprocess.run([*flags, "-DLCD_NUM_FB=2", str(source), str(DISPLAY / "display_test_resource.c"),
                        "-o", str(exe)], check=True)
        subprocess.run([str(exe), str(output)], check=True)
        reject = subprocess.run([*flags, "-DLCD_NUM_FB=1", "-fsyntax-only", str(source)],
                                capture_output=True, text=True)
        assert reject.returncode and "LCD test requires two frame buffers" in reject.stderr
        print(f"PASS {fmt}: pixel bytes, header, invalid images, empty image and framebuffer count")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--temp-dir", type=Path, required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(dir=args.temp_dir) as folder:
        verify(Path(folder), args.cc)
