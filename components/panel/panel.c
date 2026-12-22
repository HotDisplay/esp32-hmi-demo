#include "panel_info.h"
#include "panel.h"

const char *panel_get_name(void) {
    return BSP_PANEL_NAME;
}

uint16_t panel_get_width(void) { return LCD_H_RES; }
uint16_t panel_get_height(void) { return LCD_V_RES; }
