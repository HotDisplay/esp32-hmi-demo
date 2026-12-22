#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Name and pixel dimensions of the panel selected at build time. */
const char *panel_get_name(void);
uint16_t panel_get_width(void);
uint16_t panel_get_height(void);

#ifdef __cplusplus
}
#endif
