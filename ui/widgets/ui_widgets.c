/*
 * ui_widgets.c - UI Widget Implementations
 * ========================================
 *
 * TEXT SCALING:
 * All character/text sizing goes through THEME_CHAR_W/H and THEME_TEXT_W
 * so widgets scale correctly at any resolution. The base font is 8x8;
 * theme->text_scale=2 on displays >800px wide gives effective 16x16.
 * Never reference FB_CHAR_WIDTH / FB_CHAR_HEIGHT directly in geometry.
 */

#include "ui_widgets.h"


/* =============================================================================
 * HELPERS
 * =============================================================================
 */

static inline uint32_t clamp100(uint32_t v) { return (v > 100) ? 100 : v; }

static inline size_t ui_strlen(const char *s)
{
    if (!s) return 0;
    size_t n = 0; while (*s++) n++; return n;
}

static inline void ui_memcpy(void *dst, const void *src, size_t n)
{
    char *d = (char *)dst;
    const char *s = (const char *)src;
    while (n--) *d++ = *s++;
}

/* Scaled text dimension macros */
#define THEME_CHAR_W(t)     (FB_CHAR_WIDTH  * (t)->text_scale)
#define THEME_CHAR_H(t)     (FB_CHAR_HEIGHT * (t)->text_scale)
#define THEME_TEXT_W(t, s)  (fb_text_width(s) * (t)->text_scale)

/* Shorthand draw */
#define DRAW_TEXT(fb, x, y, s, fg, t) \
    fb_draw_string_scaled_transparent((fb),(x),(y),(s),(fg),(t)->text_scale)

static inline uint32_t chars_that_fit(uint32_t width, bool large, uint32_t scale)
{
    uint32_t cw = (large ? FB_CHAR_WIDTH_LG : FB_CHAR_WIDTH) * scale;
    return cw ? width / cw : 0;
}


/* =============================================================================
 * PANEL
 * =============================================================================
 */

void ui_draw_panel(framebuffer_t *fb, ui_rect_t bounds,
                   const ui_theme_t *theme, ui_panel_style_t style)
{
    if (bounds.x < 0 || bounds.y < 0) return;
    uint32_t x = (uint32_t)bounds.x, y = (uint32_t)bounds.y;
    uint32_t r = theme->radii.md;

    switch (style) {
        case UI_PANEL_FLAT:
            fb_fill_rounded_rect(fb, x, y, bounds.w, bounds.h, r,
                                 theme->colors.bg_secondary);
            break;
        case UI_PANEL_ELEVATED: {
            uint32_t sx = x + (uint32_t)theme->shadow.offset_x;
            uint32_t sy = y + (uint32_t)theme->shadow.offset_y;
            fb_fill_rounded_rect(fb, sx, sy, bounds.w, bounds.h, r,
                                 theme->shadow.color);
            fb_fill_rounded_rect(fb, x, y, bounds.w, bounds.h, r,
                                 ui_theme_panel_bg(theme));
            break;
        }
        case UI_PANEL_MODAL: {
            uint32_t sx = x + (uint32_t)(theme->shadow.offset_x * 2);
            uint32_t sy = y + (uint32_t)(theme->shadow.offset_y * 2);
            fb_fill_rounded_rect(fb, sx, sy, bounds.w, bounds.h, r,
                                 theme->shadow.color);
            fb_fill_rounded_rect(fb, x, y, bounds.w, bounds.h, r,
                                 ui_theme_panel_bg(theme));
            break;
        }
        case UI_PANEL_OUTLINED:
            fb_draw_rounded_rect(fb, x, y, bounds.w, bounds.h, r,
                                 ui_theme_panel_border(theme));
            break;
    }
}

void ui_draw_panel_with_header(framebuffer_t *fb, ui_rect_t bounds,
                               const ui_theme_t *theme, const char *title)
{
    if (bounds.x < 0 || bounds.y < 0) return;
    uint32_t x = (uint32_t)bounds.x, y = (uint32_t)bounds.y;
    uint32_t header_h = theme->line_height + theme->spacing.sm * 2;

    ui_draw_panel(fb, bounds, theme, UI_PANEL_ELEVATED);

    fb_fill_rounded_rect(fb, x, y, bounds.w, header_h + theme->radii.md,
                         theme->radii.md, ui_theme_header_bg(theme));

    DRAW_TEXT(fb, x + theme->spacing.md, y + theme->spacing.sm,
              title, ui_theme_header_text(theme), theme);

    fb_draw_hline(fb, x, y + header_h, bounds.w, theme->colors.divider);
}


/* =============================================================================
 * BUTTON
 * =============================================================================
 */

void ui_draw_button(framebuffer_t *fb, ui_rect_t bounds,
                    const ui_theme_t *theme, const char *label,
                    ui_button_state_t state)
{
    if (bounds.x < 0 || bounds.y < 0) return;
    uint32_t x = (uint32_t)bounds.x, y = (uint32_t)bounds.y;
    uint32_t r = theme->radii.sm;
    ui_color_t bg, fg;
    bool shadow = true;

    switch (state) {
        case UI_BUTTON_NORMAL:
            bg = ui_theme_button_bg(theme);
            fg = ui_theme_button_text(theme);
            break;
        case UI_BUTTON_FOCUSED:
            bg = ui_theme_button_bg_focused(theme);
            fg = ui_theme_button_text(theme);
            break;
        case UI_BUTTON_PRESSED:
            bg = ui_theme_button_bg_pressed(theme);
            fg = ui_theme_button_text_pressed(theme);
            shadow = false;
            break;
        case UI_BUTTON_DISABLED:
        default:
            bg = theme->colors.bg_secondary;
            fg = theme->colors.text_disabled;
            shadow = false;
            break;
    }

    if (shadow) {
        fb_fill_rounded_rect(fb, x, y + (uint32_t)theme->shadow.offset_y,
                             bounds.w, bounds.h, r, theme->shadow.color);
    }
    fb_fill_rounded_rect(fb, x, y, bounds.w, bounds.h, r, bg);

    uint32_t tw = THEME_TEXT_W(theme, label);
    uint32_t th = THEME_CHAR_H(theme);
    uint32_t tx = (bounds.w > tw) ? x + (bounds.w - tw) / 2 : x + theme->spacing.xs;
    uint32_t ty = (bounds.h > th) ? y + (bounds.h - th) / 2 : y;
    DRAW_TEXT(fb, tx, ty, label, fg, theme);
}


/* =============================================================================
 * LIST ITEM
 * =============================================================================
 */

void ui_draw_list_item(framebuffer_t *fb, ui_rect_t bounds,
                       const ui_theme_t *theme, const char *label, bool selected)
{
    if (bounds.x < 0 || bounds.y < 0) return;
    uint32_t x = (uint32_t)bounds.x, y = (uint32_t)bounds.y;

    if (selected)
        fb_fill_rounded_rect(fb, x, y, bounds.w, bounds.h, theme->radii.sm,
                             ui_theme_list_item_bg_selected(theme));

    ui_color_t tc = selected ? ui_theme_list_item_text_selected(theme)
                              : ui_theme_list_item_text(theme);

    if (selected)
        DRAW_TEXT(fb, x + theme->spacing.xs, y + theme->spacing.xs,
                  ">", theme->colors.accent_bright, theme);

    uint32_t text_x = x + theme->spacing.md + THEME_CHAR_W(theme);
    uint32_t text_y = y + theme->spacing.xs;
    uint32_t max_ch = chars_that_fit(bounds.w - theme->spacing.lg, false,
                                     theme->text_scale);
    size_t   len    = ui_strlen(label);

    if (len > max_ch && max_ch > 3) {
        char trunc[256];
        size_t cp = max_ch - 3;
        if (cp > sizeof(trunc) - 4) cp = sizeof(trunc) - 4;
        ui_memcpy(trunc, label, cp);
        trunc[cp] = trunc[cp+1] = trunc[cp+2] = '.'; trunc[cp+3] = '\0';
        DRAW_TEXT(fb, text_x, text_y, trunc, tc, theme);
    } else {
        DRAW_TEXT(fb, text_x, text_y, label, tc, theme);
    }
}

void ui_draw_list_item_with_badge(framebuffer_t *fb, ui_rect_t bounds,
                                  const ui_theme_t *theme, const char *label,
                                  const char *badge, bool selected)
{
    if (bounds.x < 0 || bounds.y < 0) return;
    uint32_t x = (uint32_t)bounds.x, y = (uint32_t)bounds.y;

    if (selected)
        fb_fill_rounded_rect(fb, x, y, bounds.w, bounds.h, theme->radii.sm,
                             ui_theme_list_item_bg_selected(theme));

    ui_color_t tc = selected ? ui_theme_list_item_text_selected(theme)
                              : ui_theme_list_item_text(theme);

    if (selected)
        DRAW_TEXT(fb, x + theme->spacing.xs, y + theme->spacing.xs,
                  ">", theme->colors.accent_bright, theme);

    uint32_t badge_pad = theme->spacing.xs;
    uint32_t badge_w   = 0;
    if (badge && badge[0])
        badge_w = THEME_TEXT_W(theme, badge) + badge_pad * 2 + theme->spacing.sm;

    uint32_t text_x  = x + theme->spacing.md + THEME_CHAR_W(theme);
    uint32_t text_y  = y + theme->spacing.xs;
    uint32_t avail   = bounds.w - theme->spacing.lg - badge_w;
    uint32_t max_ch  = chars_that_fit(avail, false, theme->text_scale);
    size_t   len     = ui_strlen(label);

    if (len > max_ch && max_ch > 3) {
        char trunc[256];
        size_t cp = max_ch - 3;
        if (cp > sizeof(trunc) - 4) cp = sizeof(trunc) - 4;
        ui_memcpy(trunc, label, cp);
        trunc[cp] = trunc[cp+1] = trunc[cp+2] = '.'; trunc[cp+3] = '\0';
        DRAW_TEXT(fb, text_x, text_y, trunc, tc, theme);
    } else {
        DRAW_TEXT(fb, text_x, text_y, label, tc, theme);
    }

    if (badge && badge[0]) {
        uint32_t bw  = THEME_TEXT_W(theme, badge) + badge_pad * 2;
        uint32_t bh  = THEME_CHAR_H(theme) + badge_pad;
        uint32_t bx  = x + bounds.w - bw - theme->spacing.sm;
        uint32_t by  = y + (bounds.h > bh ? (bounds.h - bh) / 2 : 0);
        fb_fill_rounded_rect(fb, bx, by, bw, bh, theme->radii.sm,
                             theme->colors.accent_dim);
        DRAW_TEXT(fb, bx + badge_pad, by + badge_pad / 2,
                  badge, theme->colors.text_on_accent, theme);
    }
}


/* =============================================================================
 * BADGE
 * =============================================================================
 */

void ui_draw_badge(framebuffer_t *fb, int32_t x, int32_t y,
                   const ui_theme_t *theme, const char *label)
{
    if (x < 0 || y < 0 || !label) return;
    uint32_t px = theme->spacing.xs, py = theme->spacing.xs / 2;
    uint32_t tw = THEME_TEXT_W(theme, label), th = THEME_CHAR_H(theme);
    uint32_t w  = tw + px * 2, h = th + py * 2;
    fb_fill_rounded_rect(fb, (uint32_t)x, (uint32_t)y, w, h,
                         theme->radii.sm, theme->colors.accent_bright);
    DRAW_TEXT(fb, (uint32_t)x + px, (uint32_t)y + py,
              label, theme->colors.text_on_accent, theme);
}


/* =============================================================================
 * SCROLLBAR
 * =============================================================================
 */

void ui_draw_scrollbar_v(framebuffer_t *fb, ui_rect_t bounds,
                         const ui_theme_t *theme, uint32_t scroll_offset,
                         uint32_t visible_count, uint32_t total_count)
{
    if (total_count <= visible_count || bounds.x < 0 || bounds.y < 0) return;
    uint32_t x = (uint32_t)bounds.x, y = (uint32_t)bounds.y;
    uint32_t r = bounds.w / 2;

    fb_fill_rounded_rect(fb, x, y, bounds.w, bounds.h, r,
                         ui_theme_scrollbar_track(theme));

    uint32_t th = (visible_count * bounds.h) / total_count;
    if (th < theme->spacing.md) th = theme->spacing.md;

    uint32_t sr = total_count - visible_count;
    uint32_t tr = bounds.h - th;
    uint32_t to = (sr > 0 && tr > 0) ? (scroll_offset * tr) / sr : 0;

    fb_fill_rounded_rect(fb, x, y + to, bounds.w, th, r,
                         ui_theme_scrollbar_thumb(theme));
}


/* =============================================================================
 * PROGRESS BAR
 * =============================================================================
 */

void ui_draw_progress_bar(framebuffer_t *fb, ui_rect_t bounds,
                          const ui_theme_t *theme, uint32_t pct, ui_color_t color)
{
    if (bounds.x < 0 || bounds.y < 0) return;
    uint32_t x = (uint32_t)bounds.x, y = (uint32_t)bounds.y;
    uint32_t r = theme->radii.sm;
    ui_color_t fc = color ? color : theme->colors.accent;

    fb_fill_rounded_rect(fb, x, y, bounds.w, bounds.h, r,
                         ui_theme_scrollbar_track(theme));

    pct = clamp100(pct);
    if (pct > 0) {
        uint32_t fw = (pct * bounds.w) / 100;
        if (fw < r * 2) fw = r * 2;
        fb_fill_rounded_rect(fb, x, y, fw, bounds.h, r, fc);
    }
}


/* =============================================================================
 * DIVIDERS
 * =============================================================================
 */

void ui_draw_divider_h(framebuffer_t *fb, int32_t x, int32_t y,
                       uint32_t width, const ui_theme_t *theme)
{
    if (x < 0 || y < 0) return;
    fb_draw_hline(fb, (uint32_t)x, (uint32_t)y, width, theme->colors.divider);
}

void ui_draw_divider_v(framebuffer_t *fb, int32_t x, int32_t y,
                       uint32_t height, const ui_theme_t *theme)
{
    if (x < 0 || y < 0) return;
    fb_draw_vline(fb, (uint32_t)x, (uint32_t)y, height, theme->colors.divider);
}


/* =============================================================================
 * TOAST
 * =============================================================================
 */

void ui_draw_toast(framebuffer_t *fb, ui_rect_t bounds,
                   const ui_theme_t *theme, const char *message,
                   ui_toast_style_t style)
{
    if (bounds.x < 0 || bounds.y < 0) return;
    uint32_t x = (uint32_t)bounds.x, y = (uint32_t)bounds.y;
    ui_color_t bg, fg;

    switch (style) {
        case UI_TOAST_SUCCESS: bg = theme->colors.success; fg = theme->colors.text_on_accent; break;
        case UI_TOAST_WARNING: bg = theme->colors.warning; fg = theme->colors.text_on_accent; break;
        case UI_TOAST_ERROR:   bg = theme->colors.error;   fg = theme->colors.text_on_accent; break;
        default:               bg = theme->colors.info;    fg = theme->colors.text_on_accent; break;
    }

    fb_fill_rounded_rect(fb, x + (uint32_t)theme->shadow.offset_x,
                             y + (uint32_t)theme->shadow.offset_y,
                             bounds.w, bounds.h, theme->radii.md, theme->shadow.color);
    fb_fill_rounded_rect(fb, x, y, bounds.w, bounds.h, theme->radii.md, bg);

    uint32_t tw = THEME_TEXT_W(theme, message), th = THEME_CHAR_H(theme);
    uint32_t tx = (bounds.w > tw) ? x + (bounds.w - tw) / 2 : x + theme->spacing.xs;
    uint32_t ty = (bounds.h > th) ? y + (bounds.h - th) / 2 : y;
    DRAW_TEXT(fb, tx, ty, message, fg, theme);
}


/* =============================================================================
 * HELP BAR
 * =============================================================================
 */

void ui_draw_help_bar(framebuffer_t *fb, ui_rect_t bounds,
                      const ui_theme_t *theme, const ui_help_hint_t *hints,
                      size_t hint_count)
{
    if (bounds.x < 0 || bounds.y < 0) return;
    uint32_t x = (uint32_t)bounds.x + theme->spacing.sm;
    uint32_t y = (uint32_t)bounds.y + theme->spacing.xs;

    for (size_t i = 0; i < hint_count; i++) {
        const ui_help_hint_t *h = &hints[i];
        uint32_t kw = THEME_TEXT_W(theme, h->key)    + theme->spacing.xs * 2;
        uint32_t kh = THEME_CHAR_H(theme) + theme->spacing.xs;

        fb_fill_rounded_rect(fb, x, y, kw, kh, theme->radii.sm,
                             theme->colors.accent);
        DRAW_TEXT(fb, x + theme->spacing.xs, y + theme->spacing.xs / 2,
                  h->key, theme->colors.text_on_accent, theme);
        x += kw + 2;

        DRAW_TEXT(fb, x, y + theme->spacing.xs / 2,
                  h->action, theme->colors.text_secondary, theme);
        x += THEME_TEXT_W(theme, h->action) + theme->spacing.sm;
    }
}


/* =============================================================================
 * SECTION HEADER
 * =============================================================================
 */

void ui_draw_section_header(framebuffer_t *fb, ui_rect_t bounds,
                            const ui_theme_t *theme, const char *title)
{
    if (bounds.x < 0 || bounds.y < 0) return;
    uint32_t x = (uint32_t)bounds.x, y = (uint32_t)bounds.y;
    uint32_t ty = y + theme->spacing.xs;

    DRAW_TEXT(fb, x, ty, title, theme->colors.text_secondary, theme);

    uint32_t line_y = ty + THEME_CHAR_H(theme) + 1;
    fb_draw_hline(fb, x, line_y,
                  THEME_TEXT_W(theme, title) + theme->spacing.sm,
                  theme->colors.divider);
}