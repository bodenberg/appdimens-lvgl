/* LVGL settings of the simulator, for v8.3 and v9. What is not here keeps LVGL's default. */
#ifndef LV_CONF_H
#define LV_CONF_H

#include <stdint.h>

#define LV_COLOR_DEPTH 16
#define LV_USE_LARGE_COORD 1            /* v8 */

/* The computer's malloc, so that memory checkers see every access */
#define LV_MEM_CUSTOM 1                 /* v8 */
#define LV_USE_STDLIB_MALLOC 1          /* v9: LV_STDLIB_CLIB */

#define LV_FONT_MONTSERRAT_10 1
#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_16 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_24 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_MONTSERRAT_36 1
#define LV_FONT_MONTSERRAT_48 1

#endif
