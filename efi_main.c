#include <efi.h>
#include <efilib.h>

#include "framebuffer.h"
#include "ui/core/ui_types.h"
#include "ui/themes/ui_theme.h"
#include "ui/widgets/ui_widgets.h"


#define COM1_THR  0x3F8
#define COM1_LSR  0x3FD
#define LSR_THRE  (1 << 5)

static void uart_putc(char c)
{
    UINT32 t = 0x100000;
    while (!(inb(COM1_LSR) & LSR_THRE) && --t);
    outb(COM1_THR, (UINT8)c);
}
static void uart_puts(const char *s)
{
    while (*s) { if (*s == '\n') uart_putc('\r'); uart_putc(*s++); }
}
static void uart_dec(UINT32 v)
{
    char buf[12]; int i = 0;
    if (!v) { uart_putc('0'); return; }
    while (v) { buf[i++] = '0' + (v % 10); v /= 10; }
    while (i--) uart_putc(buf[i]);
}
static void uart_hex64(UINT64 v)
{
    const char *h = "0123456789ABCDEF";
    uart_puts("0x");
    for (int i = 60; i >= 0; i -= 4)
        uart_putc(h[(v >> i) & 0xF]);
}
static void spin(UINT32 n)
{
    volatile UINT32 x = n;
    while (x--) __asm__ volatile("pause");
}

static bool gop_populate_fb(EFI_GRAPHICS_OUTPUT_PROTOCOL *gop,
                             framebuffer_t *fb)
{
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *info = gop->Mode->Info;

    if (info->PixelFormat == PixelBltOnly) {
        uart_puts("GOP: PixelBltOnly — no linear framebuffer\r\n");
        return false;
    }

    fb->width          = info->HorizontalResolution;
    fb->height         = info->VerticalResolution;
    fb->pitch          = info->PixelsPerScanLine * 4;
    fb->virtual_height = fb->height;
    fb->buffer_size    = (size_t)fb->pitch * fb->height;
    fb->addr           = (uint32_t *)(uintptr_t)gop->Mode->FrameBufferBase;
    fb->buffers[0]     = fb->addr;
    fb->front_buffer   = 0;
    fb->back_buffer    = 0;
    fb->clip_stack[0].x = 0;
    fb->clip_stack[0].y = 0;
    fb->clip_stack[0].w = fb->width;
    fb->clip_stack[0].h = fb->height;
    fb->clip_depth      = 0;
    fb->pixel_format  = FB_FORMAT_ARGB8888;
    fb->dirty_count   = 0;
    fb->full_dirty    = true;
    fb->frame_count   = 0;
    fb->vsync_enabled = false;
    fb->initialized   = true;

    return true;
}

#define PCT(dim, pct)   ((dim) * (pct) / 100)

static void draw_color_bars(framebuffer_t *fb, uint32_t bar_h)
{
    uint32_t bw = fb->width / 8;
    fb_fill_rect(fb, bw*0, 0, bw, bar_h, FB_COLOR_RED);
    fb_fill_rect(fb, bw*1, 0, bw, bar_h, FB_COLOR_GREEN);
    fb_fill_rect(fb, bw*2, 0, bw, bar_h, FB_COLOR_BLUE);
    fb_fill_rect(fb, bw*3, 0, bw, bar_h, FB_COLOR_YELLOW);
    fb_fill_rect(fb, bw*4, 0, bw, bar_h, FB_COLOR_MAGENTA);
    fb_fill_rect(fb, bw*5, 0, bw, bar_h, FB_COLOR_CYAN);
    fb_fill_rect(fb, bw*6, 0, bw, bar_h, FB_COLOR_WHITE);
    fb_fill_rect(fb, bw*7, 0, bw, bar_h, FB_COLOR_GRAY);
}

static void draw_sysinfo_panel(framebuffer_t *fb, const ui_theme_t *theme,
                               uint32_t top_y)
{
    uint32_t margin = theme->spacing.lg;
    uint32_t pad    = theme->spacing.md;
    uint32_t lh     = theme->line_height + theme->spacing.xs;

    uint32_t pw = PCT(fb->width, 38);
    uint32_t ph = lh * 5 + pad * 3 + theme->line_height + theme->spacing.sm * 2;
    uint32_t px = fb->width - pw - margin;
    uint32_t py = top_y + margin;

    ui_draw_panel_with_header(fb,
        ui_rect((int32_t)px, (int32_t)py, pw, ph),
        theme, "System Info");

    uint32_t tx = px + pad;
    uint32_t ty = py + theme->line_height + theme->spacing.sm * 2 + pad;

    fb_draw_string_scaled_transparent(fb, tx, ty,        "Platform: LattePanda Mu x86_64",  theme->colors.text_secondary, theme->text_scale);
    fb_draw_string_scaled_transparent(fb, tx, ty + lh,   "Display:  UEFI GOP linear FB",    theme->colors.text_secondary, theme->text_scale);
    fb_draw_string_scaled_transparent(fb, tx, ty + lh*2, "Pixel:    ARGB8888 (GOP fmt=1)",   theme->colors.text_secondary, theme->text_scale);
    fb_draw_string_scaled_transparent(fb, tx, ty + lh*3, "FB layer: framebuffer.c  [OK]",    theme->colors.success,        theme->text_scale);
    fb_draw_string_scaled_transparent(fb, tx, ty + lh*4, "UI layer: ui_widgets.c   [OK]",    theme->colors.success,        theme->text_scale);
}

static void draw_list_panel(framebuffer_t *fb, const ui_theme_t *theme,
                             uint32_t top_y)
{
    uint32_t margin = theme->spacing.lg;
    uint32_t pad    = theme->spacing.md;
    uint32_t lh     = theme->line_height + theme->spacing.sm;

    uint32_t pw = PCT(fb->width, 42);
    uint32_t ph = PCT(fb->height, 50);
    uint32_t px = margin;
    uint32_t py = top_y + margin;

    ui_draw_panel_with_header(fb,
        ui_rect((int32_t)px, (int32_t)py, pw, ph),
        theme, "File Browser");

    uint32_t header_h = theme->line_height + theme->spacing.sm * 2;
    uint32_t cx = px + pad;
    uint32_t cy = py + header_h + pad;
    uint32_t sb_w = theme->spacing.xs + 2;
    uint32_t item_w = pw - pad * 2 - sb_w - theme->spacing.xs;

    typedef struct { const char *name; const char *badge; bool sel; } Row;
    Row items[] = {
        { "tetris.gb",           "GB",  true  },
        { "pokemon_red.gb",      "GB",  false },
        { "zelda_links_awake.gb","GB",  false },
        { "mario_land.gb",       "GB",  false },
        { "kirby.gbc",           "GBC", false },
        { "donkey_kong.gbc",     "GBC", false },
    };
    uint32_t n_items = 6;
    uint32_t content_h = ph - header_h - pad * 2;
    uint32_t visible = content_h / lh;
    if (visible > n_items) visible = n_items;

    for (uint32_t i = 0; i < visible; i++) {
        ui_draw_list_item_with_badge(fb,
            ui_rect((int32_t)cx, (int32_t)(cy + i * lh), item_w, lh),
            theme, items[i].name, items[i].badge, items[i].sel);
    }

    ui_draw_scrollbar_v(fb,
        ui_rect((int32_t)(px + pw - sb_w - pad/2),
                (int32_t)cy, sb_w, visible * lh),
        theme, 0, visible, n_items);
}

static void draw_status_panel(framebuffer_t *fb, const ui_theme_t *theme,
                               uint32_t top_y)
{
    uint32_t margin = theme->spacing.lg;
    uint32_t pad    = theme->spacing.md;
    uint32_t lh     = theme->line_height + theme->spacing.xs;

    uint32_t sysinfo_h = lh * 5 + pad * 3 + theme->line_height + theme->spacing.sm * 2;
    uint32_t pw = PCT(fb->width, 44);
    uint32_t px = fb->width - pw - margin;
    uint32_t py = top_y + margin + sysinfo_h + margin;

    uint32_t btn_h = theme->line_height + theme->spacing.sm * 2;
    uint32_t ph = pad + lh + lh*4 + pad + lh + lh + btn_h + pad;
    if (py + ph > fb->height - margin) ph = fb->height - py - margin;

    ui_draw_panel(fb, ui_rect((int32_t)px, (int32_t)py, pw, ph),
                  theme, UI_PANEL_ELEVATED);

    uint32_t cx = px + pad;
    uint32_t cy = py + pad;

    ui_draw_section_header(fb,
        ui_rect((int32_t)cx, (int32_t)cy, pw - pad*2, lh),
        theme, "System Load");
    cy += lh + theme->spacing.xs;

    typedef struct { const char *label; uint32_t pct; } Bar;
    Bar bars[] = { {"CPU ", 23}, {"GPU ", 5}, {"MEM ", 61}, {"DISK", 8} };
    uint32_t label_w = FB_CHAR_WIDTH * 5 * theme->text_scale;
    uint32_t pbar_h  = (theme->line_height / 2) + 2;
    uint32_t pbar_w  = pw - pad*2 - label_w - theme->spacing.sm;

    for (int i = 0; i < 4; i++) {
        fb_draw_string_scaled_transparent(fb, cx,
            cy + (lh - theme->line_height) / 2,
            bars[i].label, theme->colors.text_secondary, theme->text_scale);
        ui_draw_progress_bar(fb,
            ui_rect((int32_t)(cx + label_w), (int32_t)(cy + (lh - pbar_h)/2),
                    pbar_w, pbar_h),
            theme, bars[i].pct, 0);
        cy += lh;
    }

    cy += theme->spacing.xs;
    ui_draw_divider_h(fb, (int32_t)cx, (int32_t)cy, pw - pad*2, theme);
    cy += theme->spacing.sm;

    ui_draw_section_header(fb,
        ui_rect((int32_t)cx, (int32_t)cy, pw - pad*2, lh),
        theme, "Actions");
    cy += lh + theme->spacing.xs;

    uint32_t total_btn_area = pw - pad*2;
    uint32_t btn_gap = theme->spacing.sm;
    uint32_t btn_w   = (total_btn_area - btn_gap * 2) / 3;

    ui_draw_button(fb,
        ui_rect((int32_t)cx,                              (int32_t)cy, btn_w, btn_h),
        theme, "Launch",   UI_BUTTON_FOCUSED);
    ui_draw_button(fb,
        ui_rect((int32_t)(cx + btn_w + btn_gap),          (int32_t)cy, btn_w, btn_h),
        theme, "Settings", UI_BUTTON_NORMAL);
    ui_draw_button(fb,
        ui_rect((int32_t)(cx + (btn_w + btn_gap) * 2),   (int32_t)cy, btn_w, btn_h),
        theme, "About",    UI_BUTTON_DISABLED);
}

static void draw_toast(framebuffer_t *fb, const ui_theme_t *theme)
{
    const char *msg = "framebuffer.c + ui_widgets.c: OK";
    uint32_t tw = fb_text_width(msg) * theme->text_scale + theme->spacing.lg * 2;
    uint32_t th = theme->line_height + theme->spacing.md * 2;
    uint32_t tx = (fb->width - tw) / 2;
    uint32_t ty = PCT(fb->height, 78);

    ui_draw_toast(fb,
        ui_rect((int32_t)tx, (int32_t)ty, tw, th),
        theme, msg, UI_TOAST_SUCCESS);
}

static void draw_help_bar(framebuffer_t *fb, const ui_theme_t *theme)
{
    uint32_t bar_h = theme->line_height + theme->spacing.sm * 2;
    uint32_t bar_y = fb->height - bar_h - theme->spacing.xs;

    fb_fill_rect(fb, 0, bar_y, fb->width, bar_h, theme->colors.bg_secondary);
    fb_draw_hline(fb, 0, bar_y, fb->width, theme->colors.divider);

    static const ui_help_hint_t hints[] = {
        { "ENTER", "Launch"  },
        { "ESC",   "Back"    },
        { "TAB",   "Menu"    },
        { "F1",    "Help"    },
    };
    ui_draw_help_bar(fb,
        ui_rect(0, (int32_t)bar_y, fb->width, bar_h),
        theme, hints, 4);
}

EFI_STATUS
EFIAPI
efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    InitializeLib(ImageHandle, SystemTable);

    spin(100000);
    uart_puts("\r\n========================================\r\n");
    uart_puts(" Tutorial-OS LattePanda Mu — UI test\r\n");
    uart_puts("========================================\r\n");
    uart_puts("UART: OK\r\n");

    EFI_GUID gop_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *gop = NULL;
    EFI_STATUS status = uefi_call_wrapper(
        SystemTable->BootServices->LocateProtocol, 3,
        &gop_guid, NULL, (VOID **)&gop);

    if (EFI_ERROR(status) || !gop) {
        uart_puts("GOP: NOT FOUND\r\n");
        goto heartbeat;
    }
    {
        EFI_GRAPHICS_OUTPUT_MODE_INFORMATION *info = gop->Mode->Info;
        uart_puts("GOP: res=");
        uart_dec(info->HorizontalResolution); uart_putc('x');
        uart_dec(info->VerticalResolution);
        uart_puts("  fmt="); uart_dec((UINT32)info->PixelFormat);
        uart_puts("  fb=");  uart_hex64(gop->Mode->FrameBufferBase);
        uart_puts("\r\n");
    }

    framebuffer_t fb = {0};
    if (!gop_populate_fb(gop, &fb)) {
        uart_puts("FB: init failed\r\n");
        goto heartbeat;
    }
    uart_puts("FB: OK  pitch="); uart_dec(fb.pitch); uart_puts("\r\n");

    ui_theme_t theme = ui_theme_for_width(fb.width, UI_PALETTE_DARK);
    uart_puts("Theme: OK\r\n");

    /* ---- Draw ---- */
    uint32_t bar_h = PCT(fb.height, 7);
    if (bar_h < 40) bar_h = 40;

    fb_clear(&fb, theme.colors.bg_primary);
    draw_color_bars(&fb, bar_h);
    draw_sysinfo_panel(&fb, &theme, bar_h);
    draw_list_panel(&fb, &theme, bar_h);
    draw_status_panel(&fb, &theme, bar_h);
    draw_toast(&fb, &theme);
    draw_help_bar(&fb, &theme);

    fb_present_immediate(&fb);
    uart_puts("UI: screen rendered\r\n");

heartbeat:
    uart_puts("Heartbeat...\r\n");
    for (UINT32 i = 0; i < 60; i++) {
        spin(50000000);
        uart_puts("heartbeat\r\n");
    }
    return EFI_SUCCESS;
}