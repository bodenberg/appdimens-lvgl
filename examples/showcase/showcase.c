/*
 * AppDimens for LVGL v8.3+ and v9: complete example, one page per feature.
 *
 *   Strategies  the 12 strategies side by side, axis variants, the a / i suffixes and the inverters
 *   Custom      your own rule: a JSON document, a text formula and a C function, plus the presets
 *   Resize      the largest font and the largest grid cell that fit a box
 *   Units       millimetres, centimetres, inches, radius, and percentages of the display
 *   Text        text sizes and the font scale
 *   Display     resolution, orientation, rotation, pixel or DPI mode, device type
 *
 * Styles bound to a token (lv_ad_style_bind) change by themselves with the display; what depends on a value, such as
 * the width of a bar, is set again by the listener. Only the open page exists, so the example fits a small heap.
 */
#include "showcase.h"

/* Custom strategies use LVGL's own heap, and a small stack is enough for these documents. */
#if LVGL_VERSION_MAJOR >= 9
#define ADC_MALLOC(n) lv_malloc(n)
#define ADC_FREE(p) lv_free(p)
#else
#define ADC_MALLOC(n) lv_mem_alloc(n)
#define ADC_FREE(p) lv_mem_free(p)
#endif
#define ADC_MAX_DEPTH 32
#define ADC_IMPLEMENTATION
#include "appdimens_custom.h"

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))
#define SLOT AD_SLOT(AD_VAR_S, AD_FLAG_NONE)

/* ── Data ─────────────────────────────────────────────────────────────────────────── */
static const struct { ad_strategy id; const char * token, * name; } strategies[AD_STRATEGY_COUNT] = {
    {AD_SCALED, "sdp", "scaled"}, {AD_AUTO, "asdp", "auto"}, {AD_PERCENT, "psdp", "percent"},
    {AD_POWER, "pwsdp", "power"}, {AD_FLUID, "fsdp", "fluid"}, {AD_INTERPOLATED, "isdp", "interpolated"},
    {AD_LOGARITHMIC, "logsdp", "logarithmic"}, {AD_DIAGONAL, "dgsdp", "diagonal"}, {AD_PERIMETER, "prsdp", "perimeter"},
    {AD_FIT, "ftsdp", "fit"}, {AD_FILL, "flsdp", "fill"}, {AD_DENSITY, "dsdp", "density"},
};
static const char * const variants[] = {"40hdp", "40wdp", "40sdpa", "40sdpi", "40sdpPh", "40sdpLw", "40hdpLw", "40wdpLh"};
static const char * const physical[] = {"10mm", "1cm", "1inch", "50spaceW", "50spaceH", "50spaceSw"};
static const char * const custom_ids[] = {"brand", "product", "formula", "tabletFriendly", "compactFirst", "tvSafe", "wearable", "gameHud", "readableText"};
static const char * const page_names[SHOWCASE_PAGES] = {"Strategies", "Custom", "Resize", "Units", "Text", "Display"};

/* The same document works on every AppDimens platform. It could come from flash, a file or the network. */
static const char * const brand_json =
    "{ \"version\": 1, \"strategies\": [ { \"id\": \"brand\", \"extends\": \"power\","
    " \"reference\": { \"width\": 320, \"height\": 240 },"
    " \"curve\": { \"type\": \"power\", \"exponent\": 0.8 },"
    " \"clamp\": { \"min\": 0.7, \"max\": 2.2 }, \"fontScale\": { \"max\": 1.3 },"
    " \"rules\": [ { \"name\": \"wide\", \"when\": { \"width\": { \"min\": 800 } }, \"set\": { \"multiplier\": 0.9 } } ] } ] }";
static const char * const calm_json =
    "{ \"strategies\": [ { \"id\": \"brand\", \"curve\": { \"type\": \"logarithmic\", \"k\": 0.3 } } ] }";
static const char * const wrong_json = "{ \"strategies\": [ { \"id\": \"brand\", \"axis\": \"depth\" } ] }";
static const char * const formula_text = "base * clamp(pow(sw / 320, 0.6), 0.7, 1.8)";

/* A rule written in C: grows with the width, between 0.7 and 2. */
static double product_factor(const adc_screen * s, void * user)
{
    LV_UNUSED(user);
    const double f = s->width / 400.0;
    return f < 0.7 ? 0.7 : f > 2.0 ? 2.0 : f;
}

static const lv_font_t * const fonts[] = {
    &lv_font_montserrat_10, &lv_font_montserrat_12, &lv_font_montserrat_14, &lv_font_montserrat_16, &lv_font_montserrat_20,
    &lv_font_montserrat_24, &lv_font_montserrat_28, &lv_font_montserrat_36, &lv_font_montserrat_48,
};

/* ── State ────────────────────────────────────────────────────────────────────────── */
#define MAX_ROWS 24
static lv_style_t st_page, st_h1, st_text, st_bar, st_bar_alt, st_btn, st_nav;
static lv_obj_t * content, * nav_title;
static int open_page = -1;
static lv_obj_t * labels[MAX_ROWS], * bars[MAX_ROWS];      /* of the open page */
static lv_obj_t * box_text, * box_grid, * state_label;
static int32_t base_value = 80, box_width = 200, font_percent = 100;
static lv_appdimens_mode_t mode = LV_APPDIMENS_MODE_PIXEL;
static void (*rotate_cb)(void);
static char json_state[128];

static const ad_metrics * metrics(void) { return lv_appdimens_get_metrics(); }

/* LVGL prints no floats by default: a value as "12.3". Not negative here. */
static const char * tenths(double v, char * out)
{
    const int32_t t = (int32_t)(v * 10 + 0.5);
    lv_snprintf(out, 16, "%d.%d", (int)(t / 10), (int)(t % 10));
    return out;
}

/* ── Building blocks ──────────────────────────────────────────────────────────────── */
static lv_obj_t * label(lv_obj_t * parent, lv_style_t * style, const char * text)
{
    lv_obj_t * l = lv_label_create(parent);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(l, LV_PCT(100));
    lv_obj_add_style(l, style, 0);
    lv_label_set_text(l, text);
    return l;
}
static lv_obj_t * bar(lv_obj_t * parent, lv_style_t * style)
{
    lv_obj_t * b = lv_obj_create(parent);
    lv_obj_remove_style_all(b);
    lv_obj_add_style(b, style, 0);
    return b;
}
static lv_obj_t * button(lv_obj_t * parent, const char * text, lv_event_cb_t cb, const void * user)
{
    lv_obj_t * b = lv_btn_create(parent);
    lv_obj_add_style(b, &st_btn, 0);
    lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, (void *)user);
    lv_label_set_text(lv_label_create(b), text);
    return b;
}
static lv_obj_t * row(lv_obj_t * parent)
{
    lv_obj_t * r = lv_obj_create(parent);
    lv_obj_remove_style_all(r);
    lv_obj_set_size(r, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_gap(r, lv_ad_asdp(6), 0);
    return r;
}
static void slider(lv_obj_t * parent, int32_t lo, int32_t hi, int32_t value, lv_event_cb_t cb)
{
    lv_obj_t * s = lv_slider_create(parent);
    lv_obj_set_size(s, LV_PCT(90), lv_ad_asdp(8));
    lv_slider_set_range(s, lo, hi);
    lv_slider_set_value(s, value, LV_ANIM_OFF);
    lv_obj_add_event_cb(s, cb, LV_EVENT_VALUE_CHANGED, NULL);
}
static lv_obj_t * plain_box(lv_obj_t * parent)
{
    lv_obj_t * b = lv_obj_create(parent);
    lv_obj_remove_style_all(b);
    lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLLABLE);
    return b;
}
static void rows(int n, int bar_from, lv_style_t * style)
{
    for(int i = 0; i < n; i++) {
        labels[i] = label(content, &st_text, "");
        bars[i] = i >= bar_from ? bar(content, style) : NULL;
    }
}

/* ── Strategies ───────────────────────────────────────────────────────────────────── */
static void on_base(lv_event_t * e);
static void strategies_update(void)
{
    const ad_metrics * m = metrics();
    char px[16];
    for(int i = 0; i < AD_STRATEGY_COUNT; i++) {
        /* lv_ad_px is the integer path for drawing; the metrics give the exact value to print */
        lv_obj_set_width(bars[i], lv_ad_px(strategies[i].id, SLOT, base_value));
        lv_label_set_text_fmt(labels[i], "%s: %d%s = %s px", strategies[i].name, (int)base_value, strategies[i].token,
                              tenths((double)ad_px(m, strategies[i].id, SLOT, (ad_real)base_value), px));
    }
    for(int i = 0; i < COUNT(variants); i++)
        lv_label_set_text_fmt(labels[AD_STRATEGY_COUNT + i], "%s = %d px", variants[i], (int)lv_ad_dimen(variants[i], -1));
}
static void on_base(lv_event_t * e) { base_value = lv_slider_get_value(lv_event_get_target(e)); strategies_update(); }
static void strategies_build(void)
{
    label(content, &st_text, "The same design value through each strategy.");
    slider(content, 8, 120, base_value, on_base);
    rows(AD_STRATEGY_COUNT, 0, &st_bar);
    label(content, &st_h1, "Variants");
    label(content, &st_text, "h, w: height or width. a: aspect ratio. i: ignores split screen. Ph, Lw, Lh: another axis in portrait or landscape.");
    for(int i = 0; i < COUNT(variants); i++) labels[AD_STRATEGY_COUNT + i] = label(content, &st_text, "");
}

/* ── Custom ───────────────────────────────────────────────────────────────────────── */
static const adc_strategy * custom(const char * id)
{
    /* a formula is parsed once and kept; adc_get finds the JSON, the C function and the presets */
    return strcmp(id, "formula") == 0 ? adc_formula(formula_text, NULL, 0) : adc_get(id);
}
/* Loading an id again replaces the rule. The old one stays in memory until adc_reset(), because something may still
 * point to it: load at start-up, not in a loop. */
static bool load_json(const char * json)
{
    char err[96] = "";
    const int ok = adc_load_json(json, err, sizeof err);       /* all or nothing: on an error the old rule stays */
    lv_snprintf(json_state, sizeof json_state, "%s", ok ? "JSON loaded." : err);
    return ok != 0;
}
static void custom_update(void)
{
    const ad_metrics * m = metrics();
    char dp[16], sp[16];
    lv_label_set_text(state_label, json_state);
    for(int i = 0; i < COUNT(custom_ids); i++) {
        const adc_strategy * s = custom(custom_ids[i]);
        const double px = s ? (double)adc_px(s, m, 80) : 0;
        lv_obj_set_width(bars[i], (lv_ad_coord_t)(px + 0.5));
        lv_label_set_text_fmt(labels[i], "%s: 80 = %s px, text 14 = %s px", custom_ids[i], tenths(px, dp),
                              tenths(s ? (double)adc_sp_px(s, m, 14) : 0, sp));
    }
}
static void on_json(lv_event_t * e) { load_json(lv_event_get_user_data(e)); custom_update(); }
static void custom_build(void)
{
    label(content, &st_text, "\"brand\" comes from JSON, \"product\" from a C function and \"formula\" from a text; the others are ready-made presets.");
    lv_obj_t * r = row(content);
    button(r, "JSON: power", on_json, brand_json);
    button(r, "JSON: calm", on_json, calm_json);
    button(r, "JSON with an error", on_json, wrong_json);
    state_label = label(content, &st_text, "");
    label(content, &st_text, formula_text);
    rows(COUNT(custom_ids), 0, &st_bar_alt);
}

/* ── Resize ───────────────────────────────────────────────────────────────────────── */
static const char * const fit_text = "The largest text that fits";
typedef struct { int32_t w, h; } box_t;
static box_t box_size(void) { box_t b = {lv_ad_asdp(box_width), lv_ad_asdp(70)}; return b; }

/* LVGL fonts are bitmaps: the candidates are the positions of `fonts`, from small to large. */
static int font_fits(ad_real index, void * user)
{
    const box_t * b = user;
    lv_point_t size;
    lv_txt_get_size(&size, fit_text, fonts[(int)index], 0, 0, (lv_ad_coord_t)b->w, LV_TEXT_FLAG_NONE);
    return size.x <= b->w && size.y <= b->h;
}
static int cells_fit(ad_real cell, void * user)
{
    const box_t * b = user;
    const int32_t cols = (int32_t)((ad_real)b->w / cell);
    return cols > 0 && (ad_real)((12 + cols - 1) / cols) * cell <= (ad_real)b->h;
}
static int32_t fitted_font(box_t b) { return (int32_t)ad_resize_fit(0, COUNT(fonts) - 1, 1, font_fits, &b); }
static int32_t fitted_cell(box_t b) { return (int32_t)ad_resize_fit(4, (ad_real)lv_ad_asdp(120), 1, cells_fit, &b); }

static void resize_update(void)
{
    box_t b = box_size();
    const lv_font_t * f = fonts[fitted_font(b)];
    const int32_t cell = fitted_cell(b), gap = cell / 16 + 1, cols = LV_MAX(1, b.w / cell);
    lv_obj_set_size(box_text, b.w, b.h);
    lv_obj_set_style_text_font(lv_obj_get_child(box_text, 0), f, 0);
    lv_obj_set_size(box_grid, b.w, b.h);
    for(int i = 0; i < 12; i++) {
        lv_obj_t * c = lv_obj_get_child(box_grid, i);
        lv_obj_set_pos(c, (i % cols) * cell + gap, (i / cols) * cell + gap);
        lv_obj_set_size(c, cell - 2 * gap, cell - 2 * gap);
    }
    lv_label_set_text_fmt(state_label, "Box %d x %d px: line of %d px, 12 cells of %d px", (int)b.w, (int)b.h, (int)f->line_height, (int)cell);
}
static void on_box(lv_event_t * e) { box_width = lv_slider_get_value(lv_event_get_target(e)); resize_update(); }
static void resize_build(void)
{
    label(content, &st_text, "Found by binary search. Change the width of the box.");
    slider(content, 60, 260, box_width, on_box);
    box_text = plain_box(content);
    lv_obj_set_style_bg_color(box_text, lv_color_hex(0x1d4ed8), 0);
    lv_obj_set_style_bg_opa(box_text, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(box_text, lv_color_white(), 0);
    lv_obj_t * l = lv_label_create(box_text);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(l, LV_PCT(100));
    lv_label_set_text(l, fit_text);
    box_grid = plain_box(content);
    for(int i = 0; i < 12; i++) {
        lv_obj_t * c = plain_box(box_grid);
        lv_obj_set_style_bg_color(c, lv_color_hex(0x15803d), 0);
        lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
    }
    state_label = label(content, &st_text, "");
}

/* ── Units ────────────────────────────────────────────────────────────────────────── */
static void units_update(void)
{
    char expr[8];
    lv_obj_set_size(box_grid, lv_ad_dimen("3cm", 0) + 1, lv_ad_dimen("8mm", 0));
    for(int i = 0; i <= 6; i++) {
        lv_snprintf(expr, sizeof expr, "%dmm", i * 5);
        lv_obj_t * mark = lv_obj_get_child(box_grid, i);
        lv_obj_set_pos(mark, lv_ad_dimen(expr, 0), 0);
        lv_obj_set_size(mark, 1, lv_ad_dimen(i % 2 ? "3mm" : "6mm", 0));
    }
    const int32_t coin = lv_ad_dimen("15mm", 0);
    lv_obj_set_size(box_text, coin, coin);
    lv_obj_set_style_radius(box_text, (lv_ad_coord_t)ad_radius_from_diameter((ad_real)coin), 0);
    for(int i = 0; i < COUNT(physical); i++) lv_label_set_text_fmt(labels[i], "%s = %d px", physical[i], (int)lv_ad_dimen(physical[i], -1));
}
static void units_build(void)
{
    label(content, &st_text, "A 3 cm ruler and a 15 mm coin. They are exact when the display driver sets the real DPI.");
    box_grid = plain_box(content);
    lv_obj_set_style_bg_color(box_grid, lv_color_hex(0xfdf2cc), 0);
    lv_obj_set_style_bg_opa(box_grid, LV_OPA_COVER, 0);
    for(int i = 0; i <= 6; i++) {
        lv_obj_t * mark = plain_box(box_grid);
        lv_obj_set_style_bg_color(mark, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(mark, LV_OPA_COVER, 0);
    }
    box_text = plain_box(content);
    lv_obj_set_style_bg_color(box_text, lv_color_hex(0xb5731a), 0);
    lv_obj_set_style_bg_opa(box_text, LV_OPA_COVER, 0);
    rows(COUNT(physical), COUNT(physical), NULL);
}

/* ── Text ─────────────────────────────────────────────────────────────────────────── */
static const struct { ad_strategy id; const char * name; } text_tokens[] = {
    {AD_SCALED, "ssp"}, {AD_AUTO, "assp"}, {AD_LOGARITHMIC, "logssp"}, {AD_FLUID, "fssp"}};
static void text_update(void)
{
    lv_label_set_text_fmt(state_label, "Font scale: %d %%", (int)font_percent);
    for(int i = 0; i < COUNT(text_tokens); i++) {
        const lv_font_t * f = lv_ad_font_for(fonts, COUNT(fonts), text_tokens[i].id, SLOT, 18);
        lv_obj_set_style_text_font(labels[i], f, 0);
        lv_label_set_text_fmt(labels[i], "18%s = %d px, font of %d px", text_tokens[i].name,
                              (int)lv_ad_sp_px(text_tokens[i].id, SLOT, 18), (int)f->line_height);
    }
}
static void on_font_scale(lv_event_t * e)
{
    font_percent = lv_slider_get_value(lv_event_get_target(e));
    lv_appdimens_set_font_scale((float)font_percent / 100.0f);      /* the listener updates the page */
}
static void text_build(void)
{
    label(content, &st_text, "The best bitmap font for each text size. The font scale is the user's setting.");
    slider(content, 80, 200, font_percent, on_font_scale);
    state_label = label(content, &st_text, "");
    rows(COUNT(text_tokens), COUNT(text_tokens), NULL);
}

/* ── Display ──────────────────────────────────────────────────────────────────────── */
static void display_update(void)
{
    const ad_metrics * m = metrics();
    char density[16];
    lv_label_set_text_fmt(state_label, "%d x %d px, %s\n%s mode, density %s, %d dpi\nMargin for this orientation: %d px\nColumns: %d",
                          (int)(m->in.width * m->in.density + (ad_real)0.5), (int)(m->in.height * m->in.density + (ad_real)0.5),
                          m->is_landscape ? "landscape" : "portrait", mode == LV_APPDIMENS_MODE_DPI ? "DPI" : "Pixel",
                          tenths((double)m->in.density, density), (int)m->in.dpi,
                          (int)ad_pick_orientation(m, (ad_real)lv_ad_asdp(12), (ad_real)lv_ad_asdp(20)), (int)ad_pick_min_sw(m, 1, 480, 2));
}
static void on_rotate(lv_event_t * e) { LV_UNUSED(e); if(rotate_cb) rotate_cb(); }
static void on_mode(lv_event_t * e)
{
    LV_UNUSED(e);
    mode = mode == LV_APPDIMENS_MODE_DPI ? LV_APPDIMENS_MODE_PIXEL : LV_APPDIMENS_MODE_DPI;
    lv_appdimens_set_mode(mode);
}
static const ad_ui_mode modes[] = {AD_UI_NORMAL, AD_UI_WATCH, AD_UI_CAR, AD_UI_APPLIANCE};
static void on_ui_mode(lv_event_t * e) { lv_appdimens_set_ui_mode(*(const ad_ui_mode *)lv_event_get_user_data(e)); }
static void display_build(void)
{
    state_label = label(content, &st_text, "");
    lv_obj_t * r = row(content);
    button(r, "Rotate", on_rotate, NULL);
    button(r, "Pixel / DPI", on_mode, NULL);
    label(content, &st_h1, "Device type");
    label(content, &st_text, "Custom strategies can have a rule per device, such as wearable.");
    r = row(content);
    button(r, "Normal", on_ui_mode, &modes[0]);
    button(r, "Watch", on_ui_mode, &modes[1]);
    button(r, "Car", on_ui_mode, &modes[2]);
    button(r, "Appliance", on_ui_mode, &modes[3]);
}

/* ── Pages ────────────────────────────────────────────────────────────────────────── */
static const struct { void (*build)(void); void (*update)(void); const char * title; } pages[SHOWCASE_PAGES] = {
    {strategies_build, strategies_update, "12 strategies"}, {custom_build, custom_update, "Custom strategies"},
    {resize_build, resize_update, "Resize"}, {units_build, units_update, "Physical units"},
    {text_build, text_update, "Text"}, {display_build, display_update, "Display"},
};

static void set_fonts(void)
{
    lv_style_set_text_font(&st_h1, lv_ad_font_for(fonts, COUNT(fonts), AD_AUTO, SLOT, 24));
    lv_style_set_text_font(&st_text, lv_ad_font_for(fonts, COUNT(fonts), AD_AUTO, SLOT, 15));
    lv_style_set_text_font(&st_btn, lv_ad_font_for(fonts, COUNT(fonts), AD_AUTO, SLOT, 15));
    lv_obj_report_style_change(&st_h1);
    lv_obj_report_style_change(&st_text);
    lv_obj_report_style_change(&st_btn);
}

/* The display, the mode, the font scale or the device type changed. Bound styles are already up to date. */
static void on_metrics(const ad_metrics * m, void * user)
{
    LV_UNUSED(m);
    LV_UNUSED(user);
    set_fonts();
    if(open_page >= 0) pages[open_page].update();
}

void showcase_open(int page)
{
    open_page = -1;
    lv_obj_clean(content);
    lv_obj_scroll_to_y(content, 0, LV_ANIM_OFF);
    lv_label_set_text(nav_title, page_names[page]);
    label(content, &st_h1, pages[page].title);
    pages[page].build();
    pages[page].update();
    open_page = page;
}
static void on_nav(lv_event_t * e)
{
    const int step = lv_event_get_user_data(e) ? 1 : SHOWCASE_PAGES - 1;
    showcase_open((open_page + step) % SHOWCASE_PAGES);
}

const char * showcase_page_name(int page) { return page_names[page]; }
void showcase_on_rotate(void (*rotate)(void)) { rotate_cb = rotate; }

void showcase_create(void)
{
    static const int next = 1;
    lv_appdimens_init(NULL);                                  /* default display: follows resolution and rotation */
    adc_register(adc_custom_factor("product", product_factor, NULL));
    load_json(brand_json);

    lv_style_init(&st_page);
    lv_ad_style_bind_pad_all(&st_page, AD_AUTO, SLOT, 12);
    lv_ad_style_bind(&st_page, LV_STYLE_PAD_ROW, AD_AUTO, SLOT, 5);
    lv_style_set_bg_color(&st_page, lv_color_white());
    lv_style_set_bg_opa(&st_page, LV_OPA_COVER);
    lv_style_init(&st_nav);
    lv_ad_style_bind(&st_nav, LV_STYLE_HEIGHT, AD_AUTO, SLOT, 34);
    lv_style_set_bg_color(&st_nav, lv_color_hex(0xe5e7eb));
    lv_style_set_bg_opa(&st_nav, LV_OPA_COVER);
    lv_style_init(&st_h1);
    lv_style_set_text_color(&st_h1, lv_color_hex(0x111827));
    lv_style_init(&st_text);
    lv_style_set_text_color(&st_text, lv_color_hex(0x1f2937));
    lv_style_init(&st_bar);
    lv_ad_style_bind(&st_bar, LV_STYLE_HEIGHT, AD_AUTO, SLOT, 9);
    lv_ad_style_bind(&st_bar, LV_STYLE_RADIUS, AD_AUTO, SLOT, 3);
    lv_style_set_bg_color(&st_bar, lv_color_hex(0x1d4ed8));
    lv_style_set_bg_opa(&st_bar, LV_OPA_COVER);
    lv_style_init(&st_bar_alt);
    lv_ad_style_bind(&st_bar_alt, LV_STYLE_HEIGHT, AD_AUTO, SLOT, 9);
    lv_ad_style_bind(&st_bar_alt, LV_STYLE_RADIUS, AD_AUTO, SLOT, 3);
    lv_style_set_bg_color(&st_bar_alt, lv_color_hex(0x15803d));
    lv_style_set_bg_opa(&st_bar_alt, LV_OPA_COVER);
    lv_style_init(&st_btn);
    lv_ad_style_bind(&st_btn, LV_STYLE_PAD_LEFT, AD_AUTO, SLOT, 10);
    lv_ad_style_bind(&st_btn, LV_STYLE_PAD_RIGHT, AD_AUTO, SLOT, 10);
    lv_ad_style_bind(&st_btn, LV_STYLE_PAD_TOP, AD_AUTO, SLOT, 6);
    lv_ad_style_bind(&st_btn, LV_STYLE_PAD_BOTTOM, AD_AUTO, SLOT, 6);
    lv_ad_style_bind(&st_btn, LV_STYLE_RADIUS, AD_AUTO, SLOT, 6);
    lv_style_set_bg_color(&st_btn, lv_color_hex(0x1d4ed8));
    lv_style_set_text_color(&st_btn, lv_color_white());
    set_fonts();

    lv_obj_t * screen = lv_scr_act();
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(screen, 0, 0);
    lv_obj_t * nav = lv_obj_create(screen);
    lv_obj_remove_style_all(nav);
    lv_obj_add_style(nav, &st_nav, 0);
    lv_obj_set_width(nav, LV_PCT(100));
    lv_obj_align(button(nav, LV_SYMBOL_LEFT, on_nav, NULL), LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_align(button(nav, LV_SYMBOL_RIGHT, on_nav, &next), LV_ALIGN_RIGHT_MID, 0, 0);
    nav_title = lv_label_create(nav);
    lv_obj_add_style(nav_title, &st_text, 0);
    lv_obj_center(nav_title);
    content = lv_obj_create(screen);
    lv_obj_remove_style_all(content);
    lv_obj_add_style(content, &st_page, 0);
    lv_obj_set_width(content, LV_PCT(100));
    lv_obj_set_flex_grow(content, 1);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);

    lv_appdimens_add_listener(on_metrics, NULL);
    showcase_open(0);
}

/* ── Checks used by the simulator ─────────────────────────────────────────────────── */
#define EXPECT(ok, what) do { if(!(ok)) { bad++; report(what); } } while(0)

int showcase_check(void (*report)(const char * what))
{
    int bad = 0;
    const ad_metrics * m = metrics();
    for(int i = 0; i < AD_STRATEGY_COUNT; i++) {
        const double diff = (double)lv_ad_px(strategies[i].id, SLOT, 1000) - (double)ad_px(m, strategies[i].id, SLOT, 1000);
        EXPECT(diff > -0.6 && diff < 0.6, strategies[i].name);         /* the integer path matches the core */
    }
    for(int i = 0; i < COUNT(variants); i++) EXPECT(lv_ad_dimen(variants[i], -1) > 0, variants[i]);
    for(int i = 0; i < COUNT(physical); i++) EXPECT(lv_ad_dimen(physical[i], -1) > 0, physical[i]);
    for(int i = 0; i < COUNT(custom_ids); i++) EXPECT(custom(custom_ids[i]) && adc_px(custom(custom_ids[i]), m, 80) > 0, custom_ids[i]);
    box_t b = box_size();
    const int32_t f = fitted_font(b), c = fitted_cell(b);
    EXPECT(f == 0 || font_fits((ad_real)f, &b), "the font fits");
    EXPECT(f == COUNT(fonts) - 1 || !font_fits((ad_real)(f + 1), &b), "the font is the largest that fits");
    EXPECT(cells_fit((ad_real)c, &b) && !cells_fit((ad_real)(c + 1), &b), "the cells are the largest that fit");
    return bad;
}

int showcase_check_controls(void (*report)(const char * what))
{
    int bad = 0;
    const adc_strategy * brand = adc_get("brand");
    EXPECT(!load_json(wrong_json) && adc_get("brand") == brand, "a wrong JSON is refused and the old rule stays");
    EXPECT(load_json(calm_json) && adc_get("brand") != brand, "a new JSON replaces the rule");
    EXPECT(load_json(brand_json), "the first JSON loads again");
    const int32_t ssp = lv_ad_sp_px(AD_SCALED, SLOT, 100), sdp = lv_ad_sdp(100);
    lv_appdimens_set_font_scale(1.5f);
    EXPECT(LV_ABS(lv_ad_sp_px(AD_SCALED, SLOT, 100) - ssp * 3 / 2) <= 1 && lv_ad_sdp(100) == sdp, "only text follows the font scale");
    lv_appdimens_set_font_scale((float)font_percent / 100.0f);
    if(open_page >= 0) pages[open_page].update();
    return bad;
}
