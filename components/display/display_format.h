#pragma once

#include <stddef.h>
#include "sdkconfig.h"

/* RGB565 is little-endian. RGB888 pixels are stored as B, G, R bytes. */
#if CONFIG_DISPLAY_INTERFACE_RGB
#define DISPLAY_RGB565 1
#define DISPLAY_PIXEL_BYTES 2
#elif CONFIG_DISPLAY_INTERFACE_MIPI
#define DISPLAY_RGB565 0
#define DISPLAY_PIXEL_BYTES 3
#else
#error "Unsupported display interface"
#endif

/* The native test and the LVGL anti-tearing port both use two driver buffers. */
#define DISPLAY_FRAMEBUFFER_COUNT 2
#define DISPLAY_FRAME_PIXELS(width, height) ((size_t)(width) * (height))
#define DISPLAY_FRAME_BYTES(width, height) (DISPLAY_FRAME_PIXELS(width, height) * DISPLAY_PIXEL_BYTES)
