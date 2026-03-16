#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include "hal/hal_types.h"
#include "common/mmio.h"

#ifndef FB_BUFFER_COUNT
#define FB_BUFFER_COUNT     2
#endif

#ifndef FB_MAX_CLIP_DEPTH
#define FB_MAX_CLIP_DEPTH   16
#endif

#ifndef FB_MAX_DIRTY_RECTS
#define FB_MAX_DIRTY_RECTS  32
#endif

#ifndef FB_DEFAULT_WIDTH
#define FB_DEFAULT_WIDTH    640
#endif
#ifndef FB_DEFAULT_HEIGHT
#define FB_DEFAULT_HEIGHT   480
#endif

#define FB_BITS_PER_PIXEL   32

#define FB_CHAR_WIDTH       8
#define FB_CHAR_HEIGHT      8

#define FB_CHAR_WIDTH_LG    8
#define FB_CHAR_HEIGHT_LG   16

#define GB_WIDTH            160
#define GB_HEIGHT           144
#define GB_SCALE            2
#define GB_SCALED_W         (GB_WIDTH  * GB_SCALE)
#define GB_SCALED_H         (GB_HEIGHT * GB_SCALE)
#define GB_OFFSET_X         ((FB_DEFAULT_WIDTH  - GB_SCALED_W) / 2)
#define GB_OFFSET_Y         ((FB_DEFAULT_HEIGHT - GB_SCALED_H) / 2)

#define FB_ARGB(a,r,g,b)    ((uint32_t)(((uint32_t)(a)<<24)|((uint32_t)(r)<<16)|((uint32_t)(g)<<8)|(uint32_t)(b)))
#define FB_RGB(r,g,b)       FB_ARGB(255, r, g, b)
#define FB_ALPHA(c)         (((uint32_t)(c) >> 24) & 0xFF)
#define FB_RED(c)           (((uint32_t)(c) >> 16) & 0xFF)
#define FB_GREEN(c)         (((uint32_t)(c) >>  8) & 0xFF)
#define FB_BLUE(c)          ( (uint32_t)(c)        & 0xFF)
#define FB_WITH_ALPHA(c,a)  (((uint32_t)(c) & 0x00FFFFFF) | ((uint32_t)(a) << 24))

#define FB_COLOR_TRANSPARENT    0x00000000
#define FB_COLOR_BLACK          0xFF000000
#define FB_COLOR_WHITE          0xFFFFFFFF
#define FB_COLOR_RED            0xFFFF0000
#define FB_COLOR_GREEN          0xFF00FF00
#define FB_COLOR_BLUE           0xFF0000FF
#define FB_COLOR_YELLOW         0xFFFFFF00
#define FB_COLOR_CYAN           0xFF00FFFF
#define FB_COLOR_MAGENTA        0xFFFF00FF
#define FB_COLOR_GRAY           0xFF808080
#define FB_COLOR_LIGHT_GRAY     0xFFC0C0C0
#define FB_COLOR_DARK_GRAY      0xFF404040
#define FB_COLOR_ORANGE         0xFFFF8000
#define FB_COLOR_PURPLE         0xFF800080
#define FB_COLOR_TEAL           0xFF008080
#define FB_COLOR_PINK           0xFFFFC0CB
#define FB_COLOR_BROWN          0xFF8B4513

#define FB_COLOR_BG             0xFF1A1A2E
#define FB_COLOR_PRIMARY        0xFF4080FF
#define FB_COLOR_SUCCESS        0xFF40C080
#define FB_COLOR_WARNING        0xFFFFAA00
#define FB_COLOR_ERROR          0xFFFF4040
#define FB_COLOR_TEXT           0xFFE0E0E0
#define FB_COLOR_TEXT_DIM       0xFF808080
#define FB_COLOR_MENU_BG        0xFF101020
#define FB_COLOR_MENU_HIGHLIGHT 0xFF303060
#define FB_COLOR_MENU_TEXT      0xFFE0E0E0
#define FB_COLOR_MENU_TEXT_DIM  0xFF808080
#define FB_COLOR_MENU_ACCENT    0xFF4080FF

#define FB_COLOR_BLACK_50       0x80000000
#define FB_COLOR_BLACK_75       0xC0000000
#define FB_COLOR_WHITE_50       0x80FFFFFF
#define FB_COLOR_WHITE_25       0x40FFFFFF

extern const uint32_t gb_palette[4];

typedef enum {
    FB_BLEND_OPAQUE,
    FB_BLEND_ALPHA,
    FB_BLEND_ADDITIVE,
    FB_BLEND_MULTIPLY,
} fb_blend_mode_t;

typedef struct {
    int32_t  x;
    int32_t  y;
    uint32_t w;
    uint32_t h;
} fb_rect_t;

typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
} fb_clip_t;

typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
} fb_dirty_t;

typedef struct {
    uint32_t        width;
    uint32_t        height;
    const uint32_t *data;
} fb_bitmap_t;

typedef enum {
    FB_FORMAT_ARGB8888 = 0,
    FB_FORMAT_ABGR8888 = 1,
} fb_pixel_format_t;

typedef struct framebuffer {
    uint32_t *addr;
    uint32_t  width;
    uint32_t  height;
    uint32_t  pitch;

    uint32_t *buffers[FB_BUFFER_COUNT];
    uint32_t  front_buffer;
    uint32_t  back_buffer;
    size_t    buffer_size;
    uint32_t  virtual_height;

    fb_dirty_t dirty_rects[FB_MAX_DIRTY_RECTS];
    uint32_t   dirty_count;
    bool       full_dirty;

    fb_clip_t clip_stack[FB_MAX_CLIP_DEPTH];
    uint32_t  clip_depth;

    uint64_t         frame_count;
    bool             vsync_enabled;
    bool             initialized;
    fb_pixel_format_t pixel_format;

} framebuffer_t;

bool fb_init(framebuffer_t *fb);
bool fb_init_with_size(framebuffer_t *fb, uint32_t width, uint32_t height);

static inline uint32_t   fb_width(const framebuffer_t *fb)  { return fb->width; }
static inline uint32_t   fb_height(const framebuffer_t *fb) { return fb->height; }
static inline uint32_t   fb_pitch(const framebuffer_t *fb)  { return fb->pitch; }
static inline uint32_t  *fb_buffer(framebuffer_t *fb)       { return fb->addr; }
static inline uint64_t   fb_frame_count(const framebuffer_t *fb) { return fb->frame_count; }
static inline bool        fb_is_initialized(const framebuffer_t *fb) { return fb->initialized; }
static inline size_t      fb_size(const framebuffer_t *fb)  { return fb->buffer_size; }

void fb_set_vsync(framebuffer_t *fb, bool enabled);
void fb_present(framebuffer_t *fb);
void fb_present_immediate(framebuffer_t *fb);

bool     fb_push_clip(framebuffer_t *fb, fb_rect_t rect);
void     fb_pop_clip(framebuffer_t *fb);
void     fb_reset_clip(framebuffer_t *fb);
fb_clip_t fb_get_clip(const framebuffer_t *fb);

void fb_mark_dirty(framebuffer_t *fb, uint32_t x, uint32_t y, uint32_t w, uint32_t h);
void fb_mark_all_dirty(framebuffer_t *fb);
void fb_clear_dirty(framebuffer_t *fb);
bool fb_is_dirty(const framebuffer_t *fb);

void     fb_clear(framebuffer_t *fb, uint32_t color);
void     fb_put_pixel(framebuffer_t *fb, uint32_t x, uint32_t y, uint32_t color);
void     fb_put_pixel_blend(framebuffer_t *fb, uint32_t x, uint32_t y, uint32_t color);
void     fb_put_pixel_unchecked(framebuffer_t *fb, uint32_t x, uint32_t y, uint32_t color);
uint32_t fb_get_pixel(const framebuffer_t *fb, uint32_t x, uint32_t y);

void fb_fill_rect(framebuffer_t *fb, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
void fb_fill_rect_blend(framebuffer_t *fb, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
void fb_draw_rect(framebuffer_t *fb, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
void fb_draw_line(framebuffer_t *fb, int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint32_t color);
void fb_draw_circle(framebuffer_t *fb, int32_t cx, int32_t cy, uint32_t radius, uint32_t color);
void fb_fill_circle(framebuffer_t *fb, int32_t cx, int32_t cy, uint32_t radius, uint32_t color);

void fb_fill_rounded_rect(framebuffer_t *fb, uint32_t x, uint32_t y,
                          uint32_t w, uint32_t h, uint32_t radius, uint32_t color);
void fb_draw_rounded_rect(framebuffer_t *fb, uint32_t x, uint32_t y,
                          uint32_t w, uint32_t h, uint32_t radius, uint32_t color);

void fb_copy_rect(framebuffer_t *fb,
                  uint32_t src_x, uint32_t src_y,
                  uint32_t dst_x, uint32_t dst_y,
                  uint32_t w, uint32_t h);
void fb_scroll_v(framebuffer_t *fb, int32_t pixels, uint32_t fill_color);

void fb_draw_char(framebuffer_t *fb, uint32_t x, uint32_t y,
                  char c, uint32_t fg, uint32_t bg);
void fb_draw_char_transparent(framebuffer_t *fb, uint32_t x, uint32_t y,
                               char c, uint32_t fg);
void fb_draw_string(framebuffer_t *fb, uint32_t x, uint32_t y,
                    const char *str, uint32_t fg, uint32_t bg);
void fb_draw_string_transparent(framebuffer_t *fb, uint32_t x, uint32_t y,
                                 const char *str, uint32_t fg);
void fb_draw_string_scaled(framebuffer_t *fb, uint32_t x, uint32_t y,
                           const char *str, uint32_t fg, uint32_t bg,
                           uint32_t scale);
void fb_draw_string_scaled_transparent(framebuffer_t *fb, uint32_t x, uint32_t y,
                                       const char *str, uint32_t fg,
                                       uint32_t scale);

void fb_blit(framebuffer_t *fb, int32_t x, int32_t y,
             const fb_bitmap_t *bitmap, fb_blend_mode_t blend);

static inline uint32_t fb_rgba(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    return ((uint32_t)a << 24) | ((uint32_t)r << 16) |
           ((uint32_t)g <<  8) |  (uint32_t)b;
}

static inline uint32_t fb_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return fb_rgba(r, g, b, 0xFF);
}

uint32_t fb_blend_alpha(uint32_t src, uint32_t dst);
uint32_t fb_blend_additive(uint32_t src, uint32_t dst);
uint32_t fb_blend_multiply(uint32_t src, uint32_t dst);
uint32_t fb_color_lerp(uint32_t c1, uint32_t c2, uint8_t t);

void fb_draw_hline(framebuffer_t *fb, uint32_t x, uint32_t y, uint32_t len, uint32_t color);
void fb_draw_vline(framebuffer_t *fb, uint32_t x, uint32_t y, uint32_t len, uint32_t color);

uint32_t fb_text_width(const char *str);
uint32_t fb_text_width_large(const char *str);
uint32_t fb_measure_string(const char *str, bool large);

void fb_blit_bitmap_blend(framebuffer_t *fb, int32_t x, int32_t y,
                          const fb_bitmap_t *bitmap, fb_blend_mode_t blend);

void fb_blit_gb_screen_dmg_palette(framebuffer_t *fb,
                                   const uint8_t *pal_data,
                                   const uint32_t *palette);


#endif