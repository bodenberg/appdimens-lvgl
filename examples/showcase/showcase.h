/* AppDimens for LVGL: complete example. Works on any board and in the simulator (examples/simulator). */
#ifndef APPDIMENS_SHOWCASE_H
#define APPDIMENS_SHOWCASE_H

#include "lv_appdimens.h"

#define SHOWCASE_PAGES 6

/** Builds the example on the active screen of the default display. Call it after lv_init() and the display driver. */
void showcase_create(void);
/** Opens page 0 to SHOWCASE_PAGES - 1. Only the open page is in memory. */
void showcase_open(int page);
const char * showcase_page_name(int page);
/** Called by the Rotate button: turn the display there, e.g. with lv_display_set_rotation() / lv_disp_set_rotation(). */
void showcase_on_rotate(void (*rotate)(void));
/** Checks the values for the current display. Returns how many are wrong and names them through `report`. */
int showcase_check(void (*report)(const char * what));
/** The same for the controls: right and wrong JSON, and the font scale. */
int showcase_check_controls(void (*report)(const char * what));

#endif
