/*
 * Runs the example (examples/showcase) on a computer, with LVGL v8.3+ or v9.
 *
 *   appdimens-lvgl-showcase [WIDTHxHEIGHT]    window, needs SDL2. Mouse = touch, R = rotate, 1 to 5 = other panels
 *   appdimens-lvgl-showcase --check [dir]     no window: every page on five panels, with the values checked and the
 *                                             screens saved to `dir` as PPM; exits with 1 if something is wrong
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef USE_SDL
#include <SDL.h>
#endif
#include "../showcase/showcase.h"

#define MAX_SIDE 1280
static const struct { int w, h, dpi; const char * name; } panels[] = {
    {240, 240, 200, "watch"}, {320, 240, 143, "TFT"}, {480, 800, 187, "portrait panel"}, {800, 480, 133, "7 inch panel"}, {1280, 800, 150, "10 inch panel"},
};
#define PANELS ((int)(sizeof panels / sizeof panels[0]))

/* ── A display in memory ──────────────────────────────────────────────────────────── */
static uint16_t frame[MAX_SIDE * MAX_SIDE];            /* RGB565, `width` pixels per line */
static int width, height, touch_x, touch_y, touch_down;

static void copy_area(const lv_area_t * a, const uint16_t * px)
{
    const int w = (int)(a->x2 - a->x1 + 1);
    for(int y = (int)a->y1; y <= (int)a->y2; y++, px += w) memcpy(&frame[y * width + a->x1], px, (size_t)w * 2);
}

#if LVGL_VERSION_MAJOR >= 9
static lv_display_t * display;
static void flush(lv_display_t * d, const lv_area_t * a, uint8_t * px) { copy_area(a, (const uint16_t *)(const void *)px); lv_display_flush_ready(d); }
static void read_touch(lv_indev_t * i, lv_indev_data_t * d)
{
    LV_UNUSED(i);
    d->point.x = touch_x; d->point.y = touch_y;
    d->state = touch_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}
static void set_panel(int w, int h, int dpi)
{
    static uint32_t lines[MAX_SIDE * 40 / 2];
    width = w; height = h;
    if(!display) {
        display = lv_display_create(w, h);
        lv_display_set_flush_cb(display, flush);
        lv_display_set_buffers(display, lines, NULL, sizeof lines, LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_indev_t * touch = lv_indev_create();
        lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
        lv_indev_set_read_cb(touch, read_touch);
    }
    lv_display_set_dpi(display, dpi);
    lv_display_set_resolution(display, w, h);
}
#else
static lv_disp_t * display;
static lv_disp_drv_t driver;
static void flush(lv_disp_drv_t * d, const lv_area_t * a, lv_color_t * px) { copy_area(a, (const uint16_t *)(const void *)px); lv_disp_flush_ready(d); }
static void read_touch(lv_indev_drv_t * i, lv_indev_data_t * d)
{
    LV_UNUSED(i);
    d->point.x = (lv_coord_t)touch_x; d->point.y = (lv_coord_t)touch_y;
    d->state = touch_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}
static void set_panel(int w, int h, int dpi)
{
    static lv_color_t lines[MAX_SIDE * 40];
    static lv_disp_draw_buf_t buffer;
    static lv_indev_drv_t touch;
    width = w; height = h;
    if(!display) {
        lv_disp_draw_buf_init(&buffer, lines, NULL, MAX_SIDE * 40);
        lv_disp_drv_init(&driver);
        driver.flush_cb = flush;
        driver.draw_buf = &buffer;
    }
    driver.hor_res = (lv_coord_t)w;
    driver.ver_res = (lv_coord_t)h;
    driver.dpi = (uint32_t)dpi;
    if(display) lv_disp_drv_update(display, &driver);
    else {
        display = lv_disp_drv_register(&driver);
        lv_indev_drv_init(&touch);
        touch.type = LV_INDEV_TYPE_POINTER;
        touch.read_cb = read_touch;
        lv_indev_drv_register(&touch);
    }
}
#endif

/* On a board this would be lv_display_set_rotation() / lv_disp_set_rotation(); a panel turned by hand looks the same. */
static int dpi_now = 160;
static void rotate(void) { set_panel(height, width, dpi_now); }

static void run(int ms)
{
    for(int t = 0; t < ms; t += 5) { lv_tick_inc(5); lv_timer_handler(); }
}

/* ── --check ──────────────────────────────────────────────────────────────────────── */
static int failures;
static void report(const char * what)
{
    failures++;
    fprintf(stderr, "FAILED at %d x %d: %s\n", width, height, what);
}
static void save(const char * dir, int panel, int page)
{
    char path[512];
    snprintf(path, sizeof path, "%s/%d-%dx%d-%d-%s.ppm", dir, panel + 1, width, height, page + 1, showcase_page_name(page));
    FILE * f = fopen(path, "wb");
    if(!f) { report(path); return; }
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    for(int i = 0; i < width * height; i++) {
        const uint16_t c = frame[i];
        const unsigned char rgb[3] = {(unsigned char)((c >> 11) * 255 / 31), (unsigned char)((c >> 5 & 63) * 255 / 63), (unsigned char)((c & 31) * 255 / 31)};
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}
static void click(lv_obj_t * o)
{
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    touch_x = (int)(a.x1 + a.x2) / 2;
    touch_y = (int)(a.y1 + a.y2) / 2;
    touch_down = 1; run(100);
    touch_down = 0; run(100);
}
static int check(const char * dir)
{
    int screens = 0;
    for(int p = 0; p < PANELS; p++) {
        dpi_now = panels[p].dpi;
        set_panel(panels[p].w, panels[p].h, dpi_now);
        for(int i = 0; i < SHOWCASE_PAGES; i++, screens++) {
            showcase_open(i);
            run(100);
            const ad_metrics * m = lv_appdimens_get_metrics();
            if((int)m->in.width != width || (int)m->in.height != height) report("the metrics follow the display");
            if(m->is_landscape != (width > height)) report("the orientation follows the display");
            showcase_check(report);
            run(100);
            if(dir) save(dir, p, i);
        }
        /* turn the panel with the page open, then use the touch screen: the arrow opens the next page */
        const int w = width;
        rotate();
        run(100);
        if((int)lv_appdimens_get_metrics()->in.height != w) report("the metrics follow a rotation");
        showcase_check(report);
        rotate();
        run(100);
        lv_obj_t * nav = lv_obj_get_child(lv_scr_act(), 0);
        click(lv_obj_get_child(nav, 1));
        if(strcmp(lv_label_get_text(lv_obj_get_child(nav, 2)), showcase_page_name(0)) != 0) report("the arrow opens the next page");
    }
    showcase_check_controls(report);
    printf("LVGL %d.%d: %d screens checked, %d failures\n", LVGL_VERSION_MAJOR, LVGL_VERSION_MINOR, screens, failures);
    return failures ? 1 : 0;
}

/* ── Window ───────────────────────────────────────────────────────────────────────── */
#ifdef USE_SDL
static int window(void)
{
    if(SDL_Init(SDL_INIT_VIDEO) != 0) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_Window * win = SDL_CreateWindow("AppDimens for LVGL", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, 0);
    SDL_Renderer * out = SDL_CreateRenderer(win, -1, 0);
    SDL_Texture * tex = NULL;
    int tw = 0, th = 0;
    for(int quit = 0; !quit;) {
        SDL_Event e;
        while(SDL_PollEvent(&e)) {
            if(e.type == SDL_QUIT) quit = 1;
            else if(e.type == SDL_MOUSEMOTION) { touch_x = e.motion.x; touch_y = e.motion.y; }
            else if(e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEBUTTONUP) {
                touch_x = e.button.x; touch_y = e.button.y; touch_down = e.type == SDL_MOUSEBUTTONDOWN;
            }
            else if(e.type == SDL_KEYDOWN) {
                const int k = (int)e.key.keysym.sym;
                if(k == SDLK_r) rotate();
                else if(k >= SDLK_1 && k < SDLK_1 + PANELS) {
                    dpi_now = panels[k - SDLK_1].dpi;
                    set_panel(panels[k - SDLK_1].w, panels[k - SDLK_1].h, dpi_now);
                }
            }
        }
        run(10);
        if(tw != width || th != height) {
            tw = width; th = height;
            if(tex) SDL_DestroyTexture(tex);
            SDL_SetWindowSize(win, tw, th);
            tex = SDL_CreateTexture(out, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, tw, th);
        }
        SDL_UpdateTexture(tex, NULL, frame, width * 2);
        SDL_RenderCopy(out, tex, NULL, NULL);
        SDL_RenderPresent(out);
        SDL_Delay(10);
    }
    SDL_Quit();
    return 0;
}
#else
static int window(void)
{
    fprintf(stderr, "Built without SDL2, so there is no window. Install SDL2 and build again, or use --check [dir].\n");
    return 1;
}
#endif

int main(int argc, char ** argv)
{
    const int checking = argc > 1 && strcmp(argv[1], "--check") == 0;
    int w = panels[3].w, h = panels[3].h;
    dpi_now = panels[3].dpi;
    if(!checking && argc > 1 && (sscanf(argv[1], "%dx%d", &w, &h) != 2 || w < 100 || h < 100 || w > MAX_SIDE || h > MAX_SIDE)) {
        fprintf(stderr, "usage: %s [WIDTHxHEIGHT | --check [dir]]   (100 to %d pixels a side)\n", argv[0], MAX_SIDE);
        return 2;
    }
    lv_init();
    set_panel(w, h, dpi_now);
    showcase_on_rotate(rotate);
    showcase_create();
    return checking ? check(argc > 2 ? argv[2] : NULL) : window();
}
