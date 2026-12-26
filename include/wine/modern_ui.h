/*
 * Dual Desktop UI Theme Engine (Windows 10 Classic & Linux GNOME/Adwaita)
 *
 * Copyright 2026 Offix Contributors
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 */

#ifndef __WINE_MODERN_UI_H
#define __WINE_MODERN_UI_H

#include "windef.h"
#include "winbase.h"
#include "wingdi.h"
#include "winuser.h"
#include "winreg.h"

enum mui_ui_style
{
    MUI_STYLE_WIN10 = 0, /* Authentic Windows 10 Win32 Desktop */
    MUI_STYLE_GNOME = 1, /* Authentic Linux GNOME / GTK4 Adwaita Light */
};

struct mui_theme_tokens
{
    COLORREF surface_app;
    COLORREF surface_sidebar;
    COLORREF surface_card;
    COLORREF surface_subtle;
    COLORREF surface_hover;
    COLORREF surface_pressed;
    COLORREF surface_disabled;
    COLORREF surface_track;

    COLORREF btn_face;
    COLORREF btn_border;

    COLORREF border_subtle;
    COLORREF border_default;
    COLORREF border_input;
    COLORREF border_strong;

    COLORREF accent;
    COLORREF accent_light;
    COLORREF accent_hover;
    COLORREF accent_pressed;
    COLORREF accent_soft;
    COLORREF accent_soft_hover;
    COLORREF accent_border;

    COLORREF progress_normal;
    COLORREF progress_paused;
    COLORREF progress_error;

    COLORREF warning;
    COLORREF danger;

    COLORREF text_primary;
    COLORREF text_secondary;
    COLORREF text_muted;
    COLORREF text_disabled;

    int radius_control; /* px at 96 DPI (0 for Win10, 6 for GNOME) */
    int radius_card;    /* px at 96 DPI (0 for Win10, 6 for GNOME) */
};

static inline DWORD *mui_style_cache_tick_ptr(void)
{
    static DWORD last_tick = 0;
    return &last_tick;
}

static inline int *mui_style_cache_val_ptr(void)
{
    static int cached = -1;
    return &cached;
}

static inline DWORD *mui_dark_cache_tick_ptr(void)
{
    static DWORD last_tick = 0;
    return &last_tick;
}

static inline int *mui_dark_cache_val_ptr(void)
{
    static int cached = -1;
    return &cached;
}

static inline void mui_invalidate_style_cache(void)
{
    *mui_style_cache_val_ptr() = -1;
    *mui_style_cache_tick_ptr() = 0;
    *mui_dark_cache_val_ptr() = -1;
    *mui_dark_cache_tick_ptr() = 0;
}

static inline enum mui_ui_style mui_parse_style_str(const WCHAR *s)
{
    if (s && (!wcsicmp(s, L"gnome") || !wcsicmp(s, L"adwaita") || !wcsicmp(s, L"gtk")))
        return MUI_STYLE_GNOME;
    return MUI_STYLE_WIN10;
}

static inline enum mui_ui_style mui_get_style(void)
{
    int *cached = mui_style_cache_val_ptr();
    DWORD *last_tick = mui_style_cache_tick_ptr();
    DWORD now = GetTickCount();
    WCHAR buf[32];
    HKEY hkey;

    if (*cached >= 0 && (now - *last_tick) < 250)
        return (enum mui_ui_style)(*cached);

    buf[0] = 0;
    if (GetEnvironmentVariableW(L"WINE_UI_STYLE", buf, ARRAY_SIZE(buf)) > 0 && buf[0])
    {
        *cached = (int)mui_parse_style_str(buf);
        *last_tick = now;
        return (enum mui_ui_style)(*cached);
    }

    *cached = (int)MUI_STYLE_WIN10;
    if (!RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Wine\\UI", 0, KEY_READ, &hkey))
    {
        DWORD type = 0, sz = sizeof(buf) - sizeof(WCHAR);
        memset(buf, 0, sizeof(buf));
        if (!RegQueryValueExW(hkey, L"Style", NULL, &type, (BYTE *)buf, &sz) &&
            (type == REG_SZ || type == REG_EXPAND_SZ))
        {
            *cached = (int)mui_parse_style_str(buf);
        }
        RegCloseKey(hkey);
    }

    *last_tick = now;
    return (enum mui_ui_style)(*cached);
}

static inline BOOL mui_is_gnome_style(void)
{
    return mui_get_style() == MUI_STYLE_GNOME;
}

static inline void mui_set_style(enum mui_ui_style style)
{
    const WCHAR *val = (style == MUI_STYLE_GNOME) ? L"gnome" : L"win10";
    HKEY hkey;
    if (!RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Wine\\UI", 0, NULL, 0,
                         KEY_WRITE, NULL, &hkey, NULL))
    {
        RegSetValueExW(hkey, L"Style", 0, REG_SZ,
                       (const BYTE *)val, (DWORD)((wcslen(val) + 1) * sizeof(WCHAR)));
        RegCloseKey(hkey);
    }
    mui_invalidate_style_cache();
}

static inline BOOL mui_is_dark_mode(void)
{
    int *cached = mui_dark_cache_val_ptr();
    DWORD *last_tick = mui_dark_cache_tick_ptr();
    DWORD now = GetTickCount();
    WCHAR buf[32];
    HKEY hkey;

    if (*cached >= 0 && (now - *last_tick) < 250)
        return *cached != 0;

    buf[0] = 0;
    if (GetEnvironmentVariableW(L"WINE_DARK_MODE", buf, ARRAY_SIZE(buf)) > 0 && buf[0])
    {
        if (!wcsicmp(buf, L"1") || !wcsicmp(buf, L"true") || !wcsicmp(buf, L"dark"))
            *cached = 1;
        else if (!wcsicmp(buf, L"0") || !wcsicmp(buf, L"false") || !wcsicmp(buf, L"light"))
            *cached = 0;
        else
            *cached = 0;
        *last_tick = now;
        return *cached != 0;
    }

    *cached = 0;
    if (!RegOpenKeyExW(HKEY_CURRENT_USER,
                       L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                       0, KEY_READ, &hkey))
    {
        DWORD type = 0, val = 1, sz = sizeof(val);
        if (!RegQueryValueExW(hkey, L"AppsUseLightTheme", NULL, &type, (BYTE *)&val, &sz) &&
            type == REG_DWORD)
        {
            *cached = (val == 0) ? 1 : 0;
        }
        RegCloseKey(hkey);
    }

    *last_tick = now;
    return *cached != 0;
}

static inline void mui_set_dark_mode(BOOL dark)
{
    DWORD val = dark ? 0 : 1;
    HKEY hkey;
    if (!RegCreateKeyExW(HKEY_CURRENT_USER,
                         L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                         0, NULL, 0, KEY_WRITE, NULL, &hkey, NULL))
    {
        RegSetValueExW(hkey, L"AppsUseLightTheme", 0, REG_DWORD,
                       (const BYTE *)&val, sizeof(val));
        RegSetValueExW(hkey, L"SystemUsesLightTheme", 0, REG_DWORD,
                       (const BYTE *)&val, sizeof(val));
        RegCloseKey(hkey);
    }
    mui_invalidate_style_cache();
}

static inline BOOL mui_is_window_dark(HWND hwnd)
{
    if (hwnd)
    {
        HANDLE prop = GetPropW(hwnd, L"__WINE_UXTHEME_DARK");
        if ((ULONG_PTR)prop == 1) return TRUE;
        if ((ULONG_PTR)prop == 2) return FALSE;
        prop = GetPropW(hwnd, L"__WINE_DARK_MODE");
        if ((ULONG_PTR)prop == 1) return TRUE;
        if ((ULONG_PTR)prop == 2) return FALSE;
        {
#ifdef _USER32_
            HWND root = NtUserGetAncestor(hwnd, GA_ROOT);
#else
            HWND root = GetAncestor(hwnd, GA_ROOT);
#endif
            if (root && root != hwnd)
            {
                prop = GetPropW(root, L"__WINE_DARK_MODE");
                if ((ULONG_PTR)prop == 1) return TRUE;
                if ((ULONG_PTR)prop == 2) return FALSE;
            }
        }
    }
    return mui_is_dark_mode();
}

static inline const struct mui_theme_tokens *mui_tokens_for(BOOL gnome, BOOL dark)
{
    static const struct mui_theme_tokens win10_tokens =
    {
        /* Surfaces */
        RGB(240, 240, 240), /* surface_app (#F0F0F0 Win10 dialog gray) */
        RGB(240, 240, 240), /* surface_sidebar (#F0F0F0) */
        RGB(255, 255, 255), /* surface_card (#FFFFFF) */
        RGB(240, 240, 240), /* surface_subtle (#F0F0F0) */
        RGB(229, 241, 251), /* surface_hover (#E5F1FB Win10 control hover) */
        RGB(204, 228, 247), /* surface_pressed (#CCE4F7 Win10 control press) */
        RGB(234, 234, 234), /* surface_disabled (#EAEAEA) */
        RGB(230, 230, 230), /* surface_track (#E6E6E6 Win10 progress track) */
        /* Buttons */
        RGB(225, 225, 225), /* btn_face (#E1E1E1 Win10 flat button) */
        RGB(173, 173, 173), /* btn_border (#ADADAD Win10 button border) */
        /* Borders */
        RGB(217, 217, 217), /* border_subtle (#D9D9D9 groupbox / divider) */
        RGB(173, 173, 173), /* border_default (#ADADAD) */
        RGB(122, 122, 122), /* border_input (#7A7A7A Win10 edit/combo border) */
        RGB(23,  23,  23),  /* border_strong (#171717 Win10 hover border) */
        /* Accent */
        RGB(0,   120, 215), /* accent (#0078D7 Windows 10 Blue) */
        RGB(0,   120, 215), /* accent_light (#0078D7 flat) */
        RGB(0,   90,  158), /* accent_hover (#005A9E) */
        RGB(0,   84,  153), /* accent_pressed (#005499) */
        RGB(229, 243, 255), /* accent_soft (#E5F3FF) */
        RGB(204, 232, 255), /* accent_soft_hover (#CCE8FF Win10 list selection) */
        RGB(153, 209, 255), /* accent_border (#99D1FF Win10 list selection border) */
        /* Progress */
        RGB(6,   176, 37),  /* progress_normal (#06B025 Windows 10 Green) */
        RGB(218, 203, 38),  /* progress_paused (#DACB26 Windows 10 Yellow) */
        RGB(218, 38,  38),  /* progress_error (#DA2626 Windows 10 Red) */
        /* Status */
        RGB(247, 181, 0),   /* warning (#F7B500) */
        RGB(232, 17,  35),  /* danger (#E81123) */
        /* Text */
        RGB(0,   0,   0),   /* text_primary (#000000) */
        RGB(68,  68,  68),  /* text_secondary (#444444) */
        RGB(109, 109, 109), /* text_muted (#6D6D6D) */
        RGB(131, 131, 131), /* text_disabled (#838383) */
        /* Radii */
        0,                  /* radius_control: 0px sharp Win10 */
        0                   /* radius_card: 0px sharp Win10 */
    };

    static const struct mui_theme_tokens gnome_tokens =
    {
        /* Surfaces */
        RGB(250, 250, 250), /* surface_app (#FAFAFA Adwaita @window_bg_color) */
        RGB(242, 242, 242), /* surface_sidebar (#F2F2F2 GtkStackSidebar) */
        RGB(255, 255, 255), /* surface_card (#FFFFFF Adwaita @card_bg_color) */
        RGB(242, 242, 242), /* surface_subtle (#F2F2F2) */
        RGB(228, 228, 228), /* surface_hover (#E4E4E4) */
        RGB(212, 212, 212), /* surface_pressed (#D4D4D4) */
        RGB(244, 244, 244), /* surface_disabled (#F4F4F4) */
        RGB(222, 222, 222), /* surface_track (#DEDEDE Adwaita progress track) */
        /* Buttons */
        RGB(232, 232, 232), /* btn_face (#E8E8E8 Adwaita flat button) */
        RGB(206, 206, 206), /* btn_border (#CECECE) */
        /* Borders */
        RGB(218, 218, 218), /* border_subtle (#DADADA Adwaita separator/box) */
        RGB(200, 200, 200), /* border_default (#C8C8C8) */
        RGB(194, 194, 198), /* border_input (#C2C2C6 Adwaita entry border) */
        RGB(148, 148, 152), /* border_strong (#949498) */
        /* Accent */
        RGB(53,  132, 228), /* accent (#3584E4 Adwaita Blue) */
        RGB(53,  132, 228), /* accent_light (#3584E4 flat, no gradient) */
        RGB(74,  144, 232), /* accent_hover (#4A90E8) */
        RGB(42,  111, 194), /* accent_pressed (#2A6FC2) */
        RGB(235, 243, 253), /* accent_soft (#EBF3FD) */
        RGB(222, 235, 251), /* accent_soft_hover (#DEEBFB) */
        RGB(145, 190, 243), /* accent_border (#91BEF3) */
        /* Progress */
        RGB(53,  132, 228), /* progress_normal (#3584E4 Adwaita Blue) */
        RGB(229, 165, 10),  /* progress_paused (#E5A50A Adwaita Warning) */
        RGB(224, 27,  36),  /* progress_error (#E01B24 Adwaita Destructive) */
        /* Status */
        RGB(229, 165, 10),  /* warning (#E5A50A) */
        RGB(224, 27,  36),  /* danger (#E01B24) */
        /* Text */
        RGB(46,  46,  50),  /* text_primary (#2E2E32 Adwaita fg) */
        RGB(94,  92,  100), /* text_secondary (#5E5C64) */
        RGB(125, 124, 130), /* text_muted (#7D7C82) */
        RGB(154, 153, 150), /* text_disabled (#9A9996) */
        /* Radii */
        6,                  /* radius_control: 6px Adwaita */
        6                   /* radius_card: 6px Adwaita */
    };

    static const struct mui_theme_tokens win10_dark_tokens =
    {
        /* Surfaces */
        RGB(32,  32,  32),  /* surface_app */
        RGB(28,  28,  28),  /* surface_sidebar */
        RGB(43,  43,  43),  /* surface_card */
        RGB(38,  38,  38),  /* surface_subtle */
        RGB(58,  58,  58),  /* surface_hover */
        RGB(70,  70,  70),  /* surface_pressed */
        RGB(40,  40,  40),  /* surface_disabled */
        RGB(56,  56,  56),  /* surface_track */
        /* Buttons */
        RGB(56,  56,  56),  /* btn_face */
        RGB(85,  85,  85),  /* btn_border */
        /* Borders */
        RGB(61,  61,  61),  /* border_subtle */
        RGB(82,  82,  82),  /* border_default */
        RGB(102, 102, 102), /* border_input */
        RGB(170, 170, 170), /* border_strong */
        /* Accent */
        RGB(0,   120, 215), /* accent */
        RGB(76,  194, 255), /* accent_light */
        RGB(26,  138, 228), /* accent_hover */
        RGB(0,   99,  177), /* accent_pressed */
        RGB(42,  60,  78),  /* accent_soft */
        RGB(50,  82,  114), /* accent_soft_hover */
        RGB(76,  154, 220), /* accent_border */
        /* Progress */
        RGB(6,   176, 37),  /* progress_normal */
        RGB(218, 203, 38),  /* progress_paused */
        RGB(232, 72,  72),  /* progress_error */
        /* Status */
        RGB(247, 181, 0),   /* warning */
        RGB(232, 17,  35),  /* danger */
        /* Text */
        RGB(255, 255, 255), /* text_primary */
        RGB(204, 204, 204), /* text_secondary */
        RGB(154, 154, 154), /* text_muted */
        RGB(115, 115, 115), /* text_disabled */
        /* Radii */
        0,
        0
    };

    static const struct mui_theme_tokens gnome_dark_tokens =
    {
        /* Surfaces */
        RGB(36,  36,  36),  /* surface_app */
        RGB(46,  46,  46),  /* surface_sidebar */
        RGB(48,  48,  48),  /* surface_card */
        RGB(42,  42,  42),  /* surface_subtle */
        RGB(62,  62,  64),  /* surface_hover */
        RGB(76,  76,  80),  /* surface_pressed */
        RGB(44,  44,  44),  /* surface_disabled */
        RGB(62,  62,  64),  /* surface_track */
        /* Buttons */
        RGB(60,  60,  62),  /* btn_face */
        RGB(82,  82,  86),  /* btn_border */
        /* Borders */
        RGB(66,  66,  70),  /* border_subtle */
        RGB(84,  84,  88),  /* border_default */
        RGB(98,  98,  104), /* border_input */
        RGB(154, 154, 160), /* border_strong */
        /* Accent */
        RGB(53,  132, 228), /* accent */
        RGB(120, 174, 237), /* accent_light */
        RGB(74,  144, 232), /* accent_hover */
        RGB(42,  111, 194), /* accent_pressed */
        RGB(44,  58,  76),  /* accent_soft */
        RGB(52,  78,  110), /* accent_soft_hover */
        RGB(98,  160, 234), /* accent_border */
        /* Progress */
        RGB(53,  132, 228), /* progress_normal */
        RGB(229, 165, 10),  /* progress_paused */
        RGB(224, 27,  36),  /* progress_error */
        /* Status */
        RGB(229, 165, 10),  /* warning */
        RGB(224, 27,  36),  /* danger */
        /* Text */
        RGB(255, 255, 255), /* text_primary */
        RGB(192, 191, 188), /* text_secondary */
        RGB(154, 153, 150), /* text_muted */
        RGB(115, 115, 118), /* text_disabled */
        /* Radii */
        6,
        6
    };

    if (gnome)
        return dark ? &gnome_dark_tokens : &gnome_tokens;
    return dark ? &win10_dark_tokens : &win10_tokens;
}

static inline const struct mui_theme_tokens *mui_tokens(void)
{
    return mui_tokens_for(mui_is_gnome_style(), mui_is_dark_mode());
}

/* Dynamic theme token macros (automatically reflect active Win10 or GNOME theme) */
#define MUI_SURFACE_APP         (mui_tokens()->surface_app)
#define MUI_SURFACE_SIDEBAR     (mui_tokens()->surface_sidebar)
#define MUI_SURFACE_CARD        (mui_tokens()->surface_card)
#define MUI_SURFACE_SUBTLE      (mui_tokens()->surface_subtle)
#define MUI_SURFACE_HOVER       (mui_tokens()->surface_hover)
#define MUI_SURFACE_PRESSED     (mui_tokens()->surface_pressed)
#define MUI_SURFACE_DISABLED    (mui_tokens()->surface_disabled)
#define MUI_SURFACE_TRACK       (mui_tokens()->surface_track)
#define MUI_BTN_FACE            (mui_tokens()->btn_face)
#define MUI_BTN_BORDER          (mui_tokens()->btn_border)

#define MUI_BORDER_SUBTLE       (mui_tokens()->border_subtle)
#define MUI_BORDER_DEFAULT      (mui_tokens()->border_default)
#define MUI_BORDER_INPUT        (mui_tokens()->border_input)
#define MUI_BORDER_STRONG       (mui_tokens()->border_strong)

#define MUI_ACCENT              (mui_tokens()->accent)
#define MUI_ACCENT_LIGHT        (mui_tokens()->accent_light)
#define MUI_ACCENT_HOVER        (mui_tokens()->accent_hover)
#define MUI_ACCENT_PRESSED      (mui_tokens()->accent_pressed)
#define MUI_ACCENT_SOFT         (mui_tokens()->accent_soft)
#define MUI_ACCENT_SOFT_HOVER   (mui_tokens()->accent_soft_hover)
#define MUI_ACCENT_BORDER       (mui_tokens()->accent_border)

#define MUI_PROGRESS_NORMAL     (mui_tokens()->progress_normal)
#define MUI_PROGRESS_PAUSED     (mui_tokens()->progress_paused)
#define MUI_PROGRESS_ERROR      (mui_tokens()->progress_error)

#define MUI_WARNING             (mui_tokens()->warning)
#define MUI_WARNING_LIGHT       (mui_tokens()->warning)
#define MUI_WARNING_DARK        (mui_tokens()->warning)
#define MUI_DANGER              (mui_tokens()->danger)
#define MUI_DANGER_LIGHT        (mui_tokens()->danger)
#define MUI_DANGER_DARK         (mui_tokens()->danger)

#define MUI_TEXT_PRIMARY        (mui_tokens()->text_primary)
#define MUI_TEXT_SECONDARY      (mui_tokens()->text_secondary)
#define MUI_TEXT_MUTED          (mui_tokens()->text_muted)
#define MUI_TEXT_DISABLED       (mui_tokens()->text_disabled)

static inline int mui_scale(int px_at_96, int dpi)
{
    return MulDiv(px_at_96, dpi > 0 ? dpi : 96, 96);
}

static inline float mui_ctrl_radius(int dpi)
{
    int r = mui_tokens()->radius_control;
    return r > 0 ? (float)mui_scale(r, dpi) : 0.0f;
}

static inline float mui_card_radius(int dpi)
{
    int r = mui_tokens()->radius_card;
    return r > 0 ? (float)mui_scale(r, dpi) : 0.0f;
}

#define MUI_PI 3.14159265358979323846f

static inline float mui_clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static inline float mui_minf(float a, float b)
{
    return a < b ? a : b;
}

static inline float mui_maxf(float a, float b)
{
    return a > b ? a : b;
}

static inline float mui_absf(float v)
{
    return v < 0.0f ? -v : v;
}

static inline float mui_sqrtf(float x)
{
    union { float f; unsigned int u; } conv;
    float half;
    if (x <= 0.0f) return 0.0f;
    half = 0.5f * x;
    conv.f = x;
    conv.u = 0x5f3759dfu - (conv.u >> 1);
    conv.f = conv.f * (1.5f - half * conv.f * conv.f);
    conv.f = conv.f * (1.5f - half * conv.f * conv.f);
    conv.f = conv.f * (1.5f - half * conv.f * conv.f);
    return x * conv.f;
}

/* Dependency-free single-precision sin/cos (< 2e-6 error, no -lm required) */
static inline float mui_sinf(float rad)
{
    int k = (int)(rad * (1.0f / (2.0f * MUI_PI)));
    float x = rad - (float)k * (2.0f * MUI_PI);
    float x2;
    if (x > MUI_PI)  x -= 2.0f * MUI_PI;
    if (x < -MUI_PI) x += 2.0f * MUI_PI;
    if (x > 0.5f * MUI_PI)       x = MUI_PI - x;
    else if (x < -0.5f * MUI_PI) x = -MUI_PI - x;
    x2 = x * x;
    return x * (1.0f - x2 * (1.0f / 6.0f - x2 * (1.0f / 120.0f - x2 * (1.0f / 5040.0f))));
}

static inline float mui_cosf(float rad)
{
    return mui_sinf(rad + 0.5f * MUI_PI);
}

static inline COLORREF mui_lerp_color(COLORREF c0, COLORREF c1, float t)
{
    int r, g, b;
    t = mui_clampf(t, 0.0f, 1.0f);
    r = (int)(GetRValue(c0) + (GetRValue(c1) - GetRValue(c0)) * t + 0.5f);
    g = (int)(GetGValue(c0) + (GetGValue(c1) - GetGValue(c0)) * t + 0.5f);
    b = (int)(GetBValue(c0) + (GetBValue(c1) - GetBValue(c0)) * t + 0.5f);
    return RGB(r, g, b);
}

static inline DWORD mui_pack_premul_argb(COLORREF c, float alpha01)
{
    int a = (int)(mui_clampf(alpha01, 0.0f, 1.0f) * 255.0f + 0.5f);
    int r = (GetRValue(c) * a + 127) / 255;
    int g = (GetGValue(c) * a + 127) / 255;
    int b = (GetBValue(c) * a + 127) / 255;
    return ((DWORD)a << 24) | ((DWORD)r << 16) | ((DWORD)g << 8) | (DWORD)b;
}

static inline DWORD mui_blend_premul(DWORD dst, DWORD src)
{
    DWORD sa = src >> 24;
    DWORD inv;
    if (sa == 0) return dst;
    if (sa >= 255) return src;
    inv = 255 - sa;
    {
        DWORD da = (sa + ((dst >> 24) * inv + 127) / 255);
        DWORD dr = (((src >> 16) & 0xff) + ((((dst >> 16) & 0xff) * inv + 127) / 255));
        DWORD dg = (((src >> 8) & 0xff) + ((((dst >> 8) & 0xff) * inv + 127) / 255));
        DWORD db = ((src & 0xff) + (((dst & 0xff) * inv + 127) / 255));
        return (da << 24) | (dr << 16) | (dg << 8) | db;
    }
}

typedef struct
{
    HDC mem_dc;
    HBITMAP bmp;
    HBITMAP old_bmp;
    DWORD *bits;
    int w;
    int h;
} MUI_CANVAS;

static inline BOOL mui_canvas_begin(HDC target_dc, MUI_CANVAS *cv, int w, int h)
{
    BITMAPINFO bmi;
    if (w <= 0 || h <= 0 || w > 4096 || h > 4096) return FALSE;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    cv->mem_dc = CreateCompatibleDC(target_dc);
    if (!cv->mem_dc) return FALSE;
    cv->bits = NULL;
    cv->bmp = CreateDIBSection(cv->mem_dc, &bmi, DIB_RGB_COLORS, (void **)&cv->bits, NULL, 0);
    if (!cv->bmp || !cv->bits)
    {
        if (cv->bmp) DeleteObject(cv->bmp);
        DeleteDC(cv->mem_dc);
        return FALSE;
    }
    cv->old_bmp = SelectObject(cv->mem_dc, cv->bmp);
    cv->w = w;
    cv->h = h;
    memset(cv->bits, 0, (size_t)w * (size_t)h * sizeof(DWORD));
    return TRUE;
}

static inline void mui_canvas_flush_and_end(HDC target_dc, MUI_CANVAS *cv, int dst_x, int dst_y)
{
    BLENDFUNCTION bf;
    bf.BlendOp = AC_SRC_OVER;
    bf.BlendFlags = 0;
    bf.SourceConstantAlpha = 255;
    bf.AlphaFormat = AC_SRC_ALPHA;
    GdiAlphaBlend(target_dc, dst_x, dst_y, cv->w, cv->h, cv->mem_dc, 0, 0, cv->w, cv->h, bf);
    SelectObject(cv->mem_dc, cv->old_bmp);
    DeleteObject(cv->bmp);
    DeleteDC(cv->mem_dc);
}

static inline float mui_sdf_round_box(float px, float py, float cx, float cy, float hx, float hy, float r)
{
    float qx = mui_absf(px - cx) - (hx - r);
    float qy = mui_absf(py - cy) - (hy - r);
    float ox = qx > 0.0f ? qx : 0.0f;
    float oy = qy > 0.0f ? qy : 0.0f;
    float inside = (qx > qy ? qx : qy);
    if (inside > 0.0f) inside = 0.0f;
    return mui_sqrtf(ox * ox + oy * oy) + inside - r;
}

static inline void mui_canvas_round_rect_grad(MUI_CANVAS *cv, float x0, float y0, float x1, float y1,
                                              float radius, COLORREF fill_top, COLORREF fill_bottom,
                                              float fill_alpha, COLORREF border_color,
                                              float border_width, float border_alpha)
{
    float cx = 0.5f * (x0 + x1);
    float cy = 0.5f * (y0 + y1);
    float hx = 0.5f * (x1 - x0);
    float hy = 0.5f * (y1 - y0);
    float max_r = hx < hy ? hx : hy;
    int ix0, iy0, ix1, iy1, x, y;

    if (hx <= 0.0f || hy <= 0.0f) return;
    if (radius > max_r) radius = max_r;
    if (radius < 0.0f) radius = 0.0f;

    ix0 = (int)(x0 - 2.0f); if (ix0 < 0) ix0 = 0;
    iy0 = (int)(y0 - 2.0f); if (iy0 < 0) iy0 = 0;
    ix1 = (int)(x1 + 2.5f); if (ix1 > cv->w) ix1 = cv->w;
    iy1 = (int)(y1 + 2.5f); if (iy1 > cv->h) iy1 = cv->h;

    for (y = iy0; y < iy1; y++)
    {
        float py = (float)y + 0.5f;
        float t = (y1 > y0 + 1.0f) ? ((py - y0) / (y1 - y0)) : 0.0f;
        COLORREF fc = (fill_top == fill_bottom) ? fill_top : mui_lerp_color(fill_top, fill_bottom, t);
        DWORD full_fill_px = (fill_alpha > 0.0f) ? mui_pack_premul_argb(fc, fill_alpha) : 0;
        DWORD *row = cv->bits + (size_t)y * cv->w;
        float ay = mui_absf(py - cy);
        BOOL interior_y = (ay < hy - radius - border_width - 1.5f);
        int fast_x0 = (int)(cx - (hx - radius - border_width - 1.5f));
        int fast_x1 = (int)(cx + (hx - radius - border_width - 1.5f));

        for (x = ix0; x < ix1; x++)
        {
            float px, d, cov_outer;

            if (interior_y && x >= fast_x0 && x < fast_x1)
            {
                if (fill_alpha >= 0.999f)
                    row[x] = full_fill_px;
                else if (fill_alpha > 0.0f)
                    row[x] = mui_blend_premul(row[x], full_fill_px);
                continue;
            }

            px = (float)x + 0.5f;
            d = mui_sdf_round_box(px, py, cx, cy, hx, hy, radius);
            if (d >= 0.75f) continue;

            cov_outer = mui_clampf(0.5f - d, 0.0f, 1.0f);
            if (border_width > 0.0f && border_alpha > 0.0f)
            {
                float d_inner = d + border_width;
                float cov_inner = mui_clampf(0.5f - d_inner, 0.0f, 1.0f);
                float cov_border = cov_outer - cov_inner;
                if (cov_inner > 0.0f && fill_alpha > 0.0f)
                    row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(fc, fill_alpha * cov_inner));
                if (cov_border > 0.0f)
                    row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(border_color, border_alpha * cov_border));
            }
            else if (fill_alpha > 0.0f)
            {
                row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(fc, fill_alpha * cov_outer));
            }
        }
    }
}

/* Draw pixel-snapped crisp rectangle (when radius == 0) or anti-aliased rounded rectangle */
static inline void mui_draw_round_rect(HDC hdc, const RECT *rc, float radius,
                                       COLORREF fill_top, COLORREF fill_bottom, float fill_alpha,
                                       COLORREF border_color, float border_width, float border_alpha)
{
    MUI_CANVAS cv;
    int w = rc->right - rc->left;
    int h = rc->bottom - rc->top;
    if (w <= 0 || h <= 0) return;

    /* Razor-sharp pixel-exact GDI path for 0px Windows 10 controls */
    if (radius <= 0.05f && fill_top == fill_bottom &&
        (fill_alpha <= 0.001f || fill_alpha >= 0.999f) &&
        (border_width <= 0.001f || border_alpha >= 0.999f))
    {
        RECT inner = *rc;
        int bw = (border_width > 0.05f && border_alpha > 0.05f) ? max(1, (int)(border_width + 0.45f)) : 0;
        if (bw > 0)
        {
            HBRUSH bbr = CreateSolidBrush(border_color);
            int i;
            for (i = 0; i < bw && inner.right > inner.left && inner.bottom > inner.top; i++)
            {
                FrameRect(hdc, &inner, bbr);
                InflateRect(&inner, -1, -1);
            }
            DeleteObject(bbr);
        }
        if (fill_alpha >= 0.999f && inner.right > inner.left && inner.bottom > inner.top)
        {
            HBRUSH fbr = CreateSolidBrush(fill_top);
            FillRect(hdc, &inner, fbr);
            DeleteObject(fbr);
        }
        return;
    }

    if (!mui_canvas_begin(hdc, &cv, w, h))
    {
        HBRUSH br = CreateSolidBrush(fill_top);
        FillRect(hdc, rc, br);
        DeleteObject(br);
        return;
    }
    /* Align outer bounds to [0, w] x [0, h] so straight 1px edges are 100% crisp */
    mui_canvas_round_rect_grad(&cv, 0.0f, 0.0f, (float)w, (float)h,
                               radius, fill_top, fill_bottom, fill_alpha,
                               border_color, border_width, border_alpha);
    mui_canvas_flush_and_end(hdc, &cv, rc->left, rc->top);
}

static inline void mui_canvas_circle(MUI_CANVAS *cv, float cx, float cy, float radius,
                                     COLORREF fill_top, COLORREF fill_bottom, float fill_alpha,
                                     COLORREF border_color, float border_width, float border_alpha)
{
    mui_canvas_round_rect_grad(cv, cx - radius, cy - radius, cx + radius, cy + radius,
                               radius, fill_top, fill_bottom, fill_alpha,
                               border_color, border_width, border_alpha);
}

/* Analytical SDF for 2D triangle (Inigo Quilez signed distance, supporting rounded corners) */
static inline float mui_sdf_triangle(float px, float py,
                                     float x0, float y0, float x1, float y1, float x2, float y2)
{
    float e0x = x1 - x0, e0y = y1 - y0;
    float e1x = x2 - x1, e1y = y2 - y1;
    float e2x = x0 - x2, e2y = y0 - y2;
    float v0x = px - x0, v0y = py - y0;
    float v1x = px - x1, v1y = py - y1;
    float v2x = px - x2, v2y = py - y2;
    float h0 = mui_clampf((v0x * e0x + v0y * e0y) / (e0x * e0x + e0y * e0y + 1e-6f), 0.0f, 1.0f);
    float h1 = mui_clampf((v1x * e1x + v1y * e1y) / (e1x * e1x + e1y * e1y + 1e-6f), 0.0f, 1.0f);
    float h2 = mui_clampf((v2x * e2x + v2y * e2y) / (e2x * e2x + e2y * e2y + 1e-6f), 0.0f, 1.0f);
    float pq0x = v0x - e0x * h0, pq0y = v0y - e0y * h0;
    float pq1x = v1x - e1x * h1, pq1y = v1y - e1y * h1;
    float pq2x = v2x - e2x * h2, pq2y = v2y - e2y * h2;
    float s = (e0x * e2y - e0y * e2x >= 0.0f) ? 1.0f : -1.0f;
    float d0 = pq0x * pq0x + pq0y * pq0y;
    float d1 = pq1x * pq1x + pq1y * pq1y;
    float d2 = pq2x * pq2x + pq2y * pq2y;
    float c0 = s * (v0x * e0y - v0y * e0x);
    float c1 = s * (v1x * e1y - v1y * e1x);
    float c2 = s * (v2x * e2y - v2y * e2x);
    float dmin = d0 < d1 ? (d0 < d2 ? d0 : d2) : (d1 < d2 ? d1 : d2);
    float cmin = c0 < c1 ? (c0 < c2 ? c0 : c2) : (c1 < c2 ? c1 : c2);
    return -mui_sqrtf(dmin) * (cmin >= 0.0f ? 1.0f : -1.0f);
}

static inline void mui_canvas_triangle(MUI_CANVAS *cv,
                                       float x0, float y0, float x1, float y1, float x2, float y2,
                                       float corner_r, COLORREF fill_col,
                                       COLORREF border_col, float border_w)
{
    int x, y;
    for (y = 0; y < cv->h; y++)
    {
        float py = (float)y + 0.5f;
        DWORD *row = cv->bits + (size_t)y * cv->w;
        for (x = 0; x < cv->w; x++)
        {
            float px = (float)x + 0.5f;
            float d = mui_sdf_triangle(px, py, x0, y0, x1, y1, x2, y2) - corner_r;
            if (d >= 0.75f) continue;
            {
                float cov_out = mui_clampf(0.5f - d, 0.0f, 1.0f);
                if (border_w > 0.0f)
                {
                    float cov_in = mui_clampf(0.5f - (d + border_w), 0.0f, 1.0f);
                    float cov_b = cov_out - cov_in;
                    if (cov_in > 0.0f)
                        row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(fill_col, cov_in));
                    if (cov_b > 0.0f)
                        row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(border_col, cov_b));
                }
                else
                {
                    row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(fill_col, cov_out));
                }
            }
        }
    }
}

static inline float mui_sdf_segment(float px, float py, float ax, float ay, float bx, float by)
{
    float vx = bx - ax, vy = by - ay;
    float wx = px - ax, wy = py - ay;
    float vv = vx * vx + vy * vy;
    float h = (vv > 1e-5f) ? mui_clampf((wx * vx + wy * vy) / vv, 0.0f, 1.0f) : 0.0f;
    float dx = wx - vx * h;
    float dy = wy - vy * h;
    return mui_sqrtf(dx * dx + dy * dy);
}

/*
 * Exact analytical signed distance to a circular arc of center (cx, cy), radius,
 * pre-rotated symmetry mid-angle (cm=cos(mid), sm=sin(mid)) and half-span (ca=cos(half), sa=sin(half)).
 * Screen convention: 0 deg = +X (right), +90 deg = +Y (down, clockwise positive).
 */
static inline float mui_sdf_arc_precomp(float px, float py, float cx, float cy, float radius,
                                        float cm, float sm, float ca, float sa,
                                        float half_stroke, BOOL round_caps)
{
    float dx = px - cx;
    float dy = py - cy;
    float qx =  dx * cm + dy * sm;
    float qy = mui_absf(-dx * sm + dy * cm);

    if (qx * sa >= qy * ca)
        return mui_absf(mui_sqrtf(qx * qx + qy * qy) - radius) - half_stroke;

    if (round_caps)
    {
        float ex = qx - radius * ca;
        float ey = qy - radius * sa;
        return mui_sqrtf(ex * ex + ey * ey) - half_stroke;
    }
    else
    {
        float rad_off = mui_absf((qx * ca + qy * sa) - radius) - half_stroke;
        float tan_off = (qy * ca - qx * sa);
        float ox = rad_off > 0.0f ? rad_off : 0.0f;
        float oy = tan_off > 0.0f ? tan_off : 0.0f;
        float in_d = mui_minf(mui_maxf(rad_off, tan_off), 0.0f);
        return mui_sqrtf(ox * ox + oy * oy) + in_d;
    }
}

static inline void mui_canvas_ring(MUI_CANVAS *cv, float cx, float cy, float radius,
                                   float stroke_width, COLORREF color, float alpha)
{
    float half_w = 0.5f * stroke_width;
    int ix0 = (int)(cx - radius - half_w - 2.0f);
    int iy0 = (int)(cy - radius - half_w - 2.0f);
    int ix1 = (int)(cx + radius + half_w + 2.5f);
    int iy1 = (int)(cy + radius + half_w + 2.5f);
    int x, y;

    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > cv->w) ix1 = cv->w;
    if (iy1 > cv->h) iy1 = cv->h;

    for (y = iy0; y < iy1; y++)
    {
        float dy = ((float)y + 0.5f) - cy;
        DWORD *row = cv->bits + (size_t)y * cv->w;
        for (x = ix0; x < ix1; x++)
        {
            float dx = ((float)x + 0.5f) - cx;
            float d = mui_absf(mui_sqrtf(dx * dx + dy * dy) - radius) - half_w;
            if (d < 0.75f)
            {
                float cov = mui_clampf(0.5f - d, 0.0f, 1.0f);
                row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(color, alpha * cov));
            }
        }
    }
}

static inline void mui_canvas_arc(MUI_CANVAS *cv, float cx, float cy, float radius,
                                  float start_deg, float sweep_deg, float stroke_width,
                                  BOOL round_caps, COLORREF color, float alpha)
{
    float half_w, mid_rad, half_rad, cm, sm, ca, sa;
    int ix0, iy0, ix1, iy1, x, y;

    if (radius <= 0.0f || stroke_width <= 0.0f || mui_absf(sweep_deg) < 0.1f) return;
    if (sweep_deg < 0.0f)
    {
        start_deg += sweep_deg;
        sweep_deg = -sweep_deg;
    }
    if (sweep_deg >= 359.5f)
    {
        mui_canvas_ring(cv, cx, cy, radius, stroke_width, color, alpha);
        return;
    }

    half_w   = 0.5f * stroke_width;
    mid_rad  = (start_deg + 0.5f * sweep_deg) * (MUI_PI / 180.0f);
    half_rad = (0.5f * sweep_deg) * (MUI_PI / 180.0f);
    cm = mui_cosf(mid_rad);
    sm = mui_sinf(mid_rad);
    ca = mui_cosf(half_rad);
    sa = mui_sinf(half_rad);

    ix0 = (int)(cx - radius - half_w - 2.0f); if (ix0 < 0) ix0 = 0;
    iy0 = (int)(cy - radius - half_w - 2.0f); if (iy0 < 0) iy0 = 0;
    ix1 = (int)(cx + radius + half_w + 2.5f); if (ix1 > cv->w) ix1 = cv->w;
    iy1 = (int)(cy + radius + half_w + 2.5f); if (iy1 > cv->h) iy1 = cv->h;

    for (y = iy0; y < iy1; y++)
    {
        float py = (float)y + 0.5f;
        DWORD *row = cv->bits + (size_t)y * cv->w;
        for (x = ix0; x < ix1; x++)
        {
            float px = (float)x + 0.5f;
            float d = mui_sdf_arc_precomp(px, py, cx, cy, radius, cm, sm, ca, sa, half_w, round_caps);
            if (d < 0.75f)
            {
                float cov = mui_clampf(0.5f - d, 0.0f, 1.0f);
                row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(color, alpha * cov));
            }
        }
    }
}

static inline void mui_canvas_line(MUI_CANVAS *cv, float ax, float ay, float bx, float by,
                                   float stroke_width, COLORREF color, float alpha)
{
    float half_w = 0.5f * stroke_width;
    float min_x = (ax < bx ? ax : bx) - half_w - 2.0f;
    float min_y = (ay < by ? ay : by) - half_w - 2.0f;
    float max_x = (ax > bx ? ax : bx) + half_w + 2.5f;
    float max_y = (ay > by ? ay : by) + half_w + 2.5f;
    int ix0 = (int)min_x, iy0 = (int)min_y, ix1 = (int)max_x, iy1 = (int)max_y;
    int x, y;

    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > cv->w) ix1 = cv->w;
    if (iy1 > cv->h) iy1 = cv->h;

    for (y = iy0; y < iy1; y++)
    {
        float py = (float)y + 0.5f;
        DWORD *row = cv->bits + (size_t)y * cv->w;
        for (x = ix0; x < ix1; x++)
        {
            float px = (float)x + 0.5f;
            float d = mui_sdf_segment(px, py, ax, ay, bx, by) - half_w;
            if (d < 0.75f)
            {
                float cov = mui_clampf(0.5f - d, 0.0f, 1.0f);
                row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(color, alpha * cov));
            }
        }
    }
}

static inline void mui_draw_chevron(HDC hdc, const RECT *rc, int dir, COLORREF color, float stroke_px)
{
    MUI_CANVAS cv;
    int w = rc->right - rc->left;
    int h = rc->bottom - rc->top;
    float cx, cy, arm;
    if (w <= 2 || h <= 2) return;
    if (!mui_canvas_begin(hdc, &cv, w, h)) return;
    cx = 0.5f * (float)w;
    cy = 0.5f * (float)h;
    arm = 0.21f * (float)(w < h ? w : h);
    if (arm < 2.3f) arm = 2.3f;
    if (arm > 5.0f) arm = 5.0f;

    switch (dir)
    {
    case 0: /* down */
        mui_canvas_line(&cv, cx - arm, cy - arm * 0.45f, cx, cy + arm * 0.55f, stroke_px, color, 1.0f);
        mui_canvas_line(&cv, cx, cy + arm * 0.55f, cx + arm, cy - arm * 0.45f, stroke_px, color, 1.0f);
        break;
    case 1: /* up */
        mui_canvas_line(&cv, cx - arm, cy + arm * 0.45f, cx, cy - arm * 0.55f, stroke_px, color, 1.0f);
        mui_canvas_line(&cv, cx, cy - arm * 0.55f, cx + arm, cy + arm * 0.45f, stroke_px, color, 1.0f);
        break;
    case 2: /* right */
        mui_canvas_line(&cv, cx - arm * 0.45f, cy - arm, cx + arm * 0.55f, cy, stroke_px, color, 1.0f);
        mui_canvas_line(&cv, cx + arm * 0.55f, cy, cx - arm * 0.45f, cy + arm, stroke_px, color, 1.0f);
        break;
    case 3: /* left */
        mui_canvas_line(&cv, cx + arm * 0.45f, cy - arm, cx - arm * 0.55f, cy, stroke_px, color, 1.0f);
        mui_canvas_line(&cv, cx - arm * 0.55f, cy, cx + arm * 0.45f, cy + arm, stroke_px, color, 1.0f);
        break;
    }
    mui_canvas_flush_and_end(hdc, &cv, rc->left, rc->top);
}

enum mui_badge_kind
{
    MUI_BADGE_INFO = 0,
    MUI_BADGE_WARNING,
    MUI_BADGE_ERROR,
    MUI_BADGE_QUESTION,
    MUI_BADGE_SHIELD,
    MUI_BADGE_SYNC,
    MUI_BADGE_APP
};

/*
 * Analytical 3-disk convex intersection SDF for a traditional heraldic security shield:
 * Top crest gently arched at y_top, crisp shoulders at (+/-w0, y_sh), curved flanks meeting at (0, y_bot).
 */
static inline float mui_sdf_shield(float px, float py, float cx, float cy, float s)
{
    float w0    = 0.375f * s;
    float y_top = -0.415f * s;
    float y_sh  = -0.295f * s;
    float y_bot =  0.435f * s;
    float dy_fb = y_bot - y_sh;
    float k     = (dy_fb * dy_fb - w0 * w0) / (2.0f * w0);
    float rf    = w0 + k;
    float ha    = y_sh - y_top;
    float rt    = (w0 * w0 + ha * ha) / (2.0f * ha);
    float d_r   = mui_sqrtf((px - (cx - k)) * (px - (cx - k)) + (py - (cy + y_sh)) * (py - (cy + y_sh))) - rf;
    float d_l   = mui_sqrtf((px - (cx + k)) * (px - (cx + k)) + (py - (cy + y_sh)) * (py - (cy + y_sh))) - rf;
    float d_t   = mui_sqrtf((px - cx) * (px - cx) + (py - (cy + y_top + rt)) * (py - (cy + y_top + rt))) - rt;
    return mui_maxf(mui_maxf(d_r, d_l), d_t);
}

/*
 * Smooth flicker-free desktop progress ring spinner (for wineboot wait dialog & background tasks).
 * Composites directly onto bg_fill so periodic WM_TIMER invalidation never flickers.
 */
static inline void mui_draw_spinner(HDC hdc, const RECT *rc, int phase_0_1000, COLORREF bg_fill)
{
    MUI_CANVAS cv;
    int w = rc->right - rc->left;
    int h = rc->bottom - rc->top;
    DWORD bg_px;
    float s, cx, cy, ring_r, ring_sw, start_deg;
    COLORREF trk_col, act_col;
    int i, total;

    if (w <= 4 || h <= 4) return;
    if (!mui_canvas_begin(hdc, &cv, w, h)) return;

    bg_px = mui_pack_premul_argb(bg_fill, 1.0f);
    total = w * h;
    for (i = 0; i < total; i++)
        cv.bits[i] = bg_px;

    s       = (float)(w < h ? w : h);
    cx      = 0.5f * (float)w;
    cy      = 0.5f * (float)h;
    ring_r  = 0.375f * s;
    ring_sw = mui_maxf(2.0f, s * 0.095f);
    trk_col = mui_tokens()->surface_track;
    act_col = mui_tokens()->accent;

    mui_canvas_ring(&cv, cx, cy, ring_r, ring_sw, trk_col, 1.0f);
    start_deg = ((float)(phase_0_1000 % 1000) * 0.36f) - 90.0f;
    mui_canvas_arc(&cv, cx, cy, ring_r, start_deg, 130.0f, ring_sw, TRUE, act_col, 1.0f);

    mui_canvas_flush_and_end(hdc, &cv, rc->left, rc->top);
}

/*
 * Traditional flat desktop status icons (NO web-style glowing outer halo rings):
 * - Win10: flat #F7B500 warning triangle with black '!', #E81123 red error circle,
 *          #0078D7 blue info/question/sync circle, 4-quadrant blue & gold Windows Security shield.
 * - GNOME: flat #E5A50A rounded warning triangle with white '!', #E01B24 error circle,
 *          #3584E4 Adwaita info/question/sync circle & keyhole security shield.
 */
static inline void mui_draw_status_badge_on_canvas(MUI_CANVAS *cv, int w, int h, enum mui_badge_kind kind)
{
    BOOL gnome = mui_is_gnome_style();
    float s  = (float)(w < h ? w : h);
    float cx = 0.5f * (float)w;
    float cy = 0.5f * (float)h;
    float r  = 0.44f * s;
    float sw = mui_maxf(1.6f, s * 0.084f);

    switch (kind)
    {
    case MUI_BADGE_WARNING:
    {
        float cr = gnome ? s * 0.075f : s * 0.048f;
        COLORREF tri_fill = gnome ? RGB(229, 165, 10) : RGB(247, 181, 0);
        COLORREF tri_brd  = gnome ? RGB(201, 142, 6)  : RGB(212, 150, 0);
        COLORREF fg       = gnome ? RGB(255, 255, 255) : RGB(20, 20, 20);
        mui_canvas_triangle(cv,
                            cx, cy - s * 0.39f,
                            cx - s * 0.43f, cy + s * 0.36f,
                            cx + s * 0.43f, cy + s * 0.36f,
                            cr, tri_fill, tri_brd, 1.0f);
        mui_canvas_line(cv, cx, cy - s * 0.165f, cx, cy + s * 0.095f, sw, fg, 1.0f);
        mui_canvas_circle(cv, cx, cy + s * 0.245f, sw * 0.62f, fg, fg, 1.0f, 0, 0.0f, 0.0f);
        break;
    }

    case MUI_BADGE_ERROR:
    {
        COLORREF bg = gnome ? RGB(224, 27, 36) : RGB(232, 17, 35);
        float d = r * 0.33f;
        mui_canvas_circle(cv, cx, cy, r, bg, bg, 1.0f, 0, 0.0f, 0.0f);
        mui_canvas_line(cv, cx - d, cy - d, cx + d, cy + d, sw, RGB(255, 255, 255), 1.0f);
        mui_canvas_line(cv, cx + d, cy - d, cx - d, cy + d, sw, RGB(255, 255, 255), 1.0f);
        break;
    }

    case MUI_BADGE_INFO:
    {
        COLORREF bg = gnome ? RGB(53, 132, 228) : RGB(0, 120, 215);
        mui_canvas_circle(cv, cx, cy, r, bg, bg, 1.0f, 0, 0.0f, 0.0f);
        mui_canvas_circle(cv, cx, cy - r * 0.45f, sw * 0.64f,
                          RGB(255, 255, 255), RGB(255, 255, 255), 1.0f, 0, 0.0f, 0.0f);
        mui_canvas_line(cv, cx, cy - r * 0.05f, cx, cy + r * 0.46f, sw, RGB(255, 255, 255), 1.0f);
        break;
    }

    case MUI_BADGE_QUESTION:
    {
        /* Exact G1-continuous dual-circular-arc '?' glyph evaluated as a single seamless SDF union */
        COLORREF bg = gnome ? RGB(53, 132, 228) : RGB(0, 120, 215);
        float qr  = r * 0.235f;
        float qcy = cy - r * 0.28f;
        float qsw = mui_maxf(1.5f, s * 0.080f);
        float hw  = 0.5f * qsw;
        /* Upper hook: -165 deg clockwise by 225 deg to +60 deg */
        float mid1  = (-165.0f + 112.5f) * (MUI_PI / 180.0f);
        float half1 = 112.5f * (MUI_PI / 180.0f);
        float cm1 = mui_cosf(mid1), sm1 = mui_sinf(mid1);
        float ca1 = mui_cosf(half1), sa1 = mui_sinf(half1);
        /* Lower counter-curve: center (cx + qr, qcy + sqrt(3)*qr), -180 deg to -120 deg */
        float c2x = cx + qr;
        float c2y = qcy + 1.7320508f * qr;
        float mid2  = -150.0f * (MUI_PI / 180.0f);
        float half2 = 30.0f * (MUI_PI / 180.0f);
        float cm2 = mui_cosf(mid2), sm2 = mui_sinf(mid2);
        float ca2 = mui_cosf(half2), sa2 = mui_sinf(half2);
        float stem_y0 = c2y;
        float stem_y1 = cy + r * 0.155f;
        int x, y;

        mui_canvas_circle(cv, cx, cy, r, bg, bg, 1.0f, 0, 0.0f, 0.0f);

        for (y = 0; y < h; y++)
        {
            float py = (float)y + 0.5f;
            DWORD *row = cv->bits + (size_t)y * cv->w;
            for (x = 0; x < w; x++)
            {
                float px = (float)x + 0.5f;
                float d1 = mui_sdf_arc_precomp(px, py, cx, qcy, qr, cm1, sm1, ca1, sa1, hw, TRUE);
                float d2 = mui_sdf_arc_precomp(px, py, c2x, c2y, qr, cm2, sm2, ca2, sa2, hw, FALSE);
                float d3 = mui_sdf_segment(px, py, cx, stem_y0, cx, stem_y1) - hw;
                float d  = mui_minf(d1, mui_minf(d2, d3));
                if (d < 0.75f)
                {
                    float cov = mui_clampf(0.5f - d, 0.0f, 1.0f);
                    row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(RGB(255, 255, 255), cov));
                }
            }
        }

        mui_canvas_circle(cv, cx, cy + r * 0.45f, qsw * 0.65f,
                          RGB(255, 255, 255), RGB(255, 255, 255), 1.0f, 0, 0.0f, 0.0f);
        break;
    }

    case MUI_BADGE_SHIELD:
    {
        float brd_w = mui_maxf(1.0f, s * 0.035f);
        float rim_w = mui_maxf(0.9f, s * 0.032f);
        float split_y = cy - 0.03f * s;
        int x, y;

        for (y = 0; y < h; y++)
        {
            float py = (float)y + 0.5f;
            DWORD *row = cv->bits + (size_t)y * cv->w;
            for (x = 0; x < w; x++)
            {
                float px = (float)x + 0.5f;
                float d = mui_sdf_shield(px, py, cx, cy, s);
                if (d >= 0.75f) continue;

                if (gnome)
                {
                    COLORREF fill_c = RGB(53, 132, 228);
                    COLORREF brd_c  = RGB(28, 113, 216);
                    float cov_out = mui_clampf(0.5f - d, 0.0f, 1.0f);
                    float cov_in  = mui_clampf(0.5f - (d + brd_w), 0.0f, 1.0f);
                    if (cov_in > 0.0f)
                        row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(fill_c, cov_in));
                    if (cov_out - cov_in > 0.0f)
                        row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(brd_c, cov_out - cov_in));
                }
                else
                {
                    /* Authentic Windows 10 4-quadrant blue & gold UAC security shield */
                    COLORREF blue_c = RGB(0, 120, 215);
                    COLORREF gold_c = RGB(247, 181, 0);
                    COLORREF brd_c  = RGB(66, 82, 102);
                    float tx = mui_clampf((px - cx) + 0.5f, 0.0f, 1.0f);
                    float ty = mui_clampf((py - split_y) + 0.5f, 0.0f, 1.0f);
                    /* Top-left (tx=0,ty=0) & bottom-right (tx=1,ty=1) are blue; other two are gold */
                    float gold_mix = tx * (1.0f - ty) + (1.0f - tx) * ty;
                    COLORREF q_col = mui_lerp_color(blue_c, gold_c, gold_mix);
                    float cov_out  = mui_clampf(0.5f - d, 0.0f, 1.0f);
                    float cov_rim  = mui_clampf(0.5f - (d + brd_w), 0.0f, 1.0f);
                    float cov_core = mui_clampf(0.5f - (d + brd_w + rim_w), 0.0f, 1.0f);
                    COLORREF rim_c = mui_lerp_color(q_col, RGB(255, 255, 255), 0.72f);

                    if (cov_core > 0.0f)
                        row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(q_col, cov_core));
                    if (cov_rim - cov_core > 0.0f)
                        row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(rim_c, cov_rim - cov_core));
                    if (cov_out - cov_rim > 0.0f)
                        row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(brd_c, cov_out - cov_rim));
                }
            }
        }

        if (gnome)
        {
            /* Crisp white security keyhole inside GNOME shield */
            float kr = s * 0.105f;
            float ky = cy - s * 0.075f;
            mui_canvas_circle(cv, cx, ky, kr, RGB(255, 255, 255), RGB(255, 255, 255), 1.0f, 0, 0.0f, 0.0f);
            mui_canvas_triangle(cv,
                                cx, ky - kr * 0.25f,
                                cx - kr * 0.78f, cy + s * 0.18f,
                                cx + kr * 0.78f, cy + s * 0.18f,
                                s * 0.018f, RGB(255, 255, 255), 0, 0.0f);
        }
        break;
    }

    case MUI_BADGE_APP:
    {
        /* Clean desktop application/command window icon (for Run dialog & generic utility popups) */
        COLORREF hdr_c = gnome ? RGB(53, 132, 228) : RGB(0, 120, 215);
        COLORREF brd_c = gnome ? RGB(150, 150, 150) : RGB(118, 118, 118);
        float wx0 = cx - s * 0.42f, wy0 = cy - s * 0.35f;
        float wx1 = cx + s * 0.42f, wy1 = cy + s * 0.37f;
        float wr  = gnome ? s * 0.07f : 0.0f;
        float hh  = s * 0.19f;
        float psw = mui_maxf(1.4f, s * 0.068f);
        mui_canvas_round_rect_grad(cv, wx0, wy0, wx1, wy1, wr,
                                   RGB(255, 255, 255), RGB(255, 255, 255), 1.0f,
                                   brd_c, 1.0f, 1.0f);
        mui_canvas_round_rect_grad(cv, wx0, wy0, wx1, wy0 + hh, wr,
                                   hdr_c, hdr_c, 1.0f, 0, 0.0f, 0.0f);
        if (wr > 0.5f)
            mui_canvas_round_rect_grad(cv, wx0, wy0 + hh * 0.5f, wx1, wy0 + hh, 0.0f,
                                       hdr_c, hdr_c, 1.0f, 0, 0.0f, 0.0f);
        /* Crisp '>' prompt chevron + '_' underscore inside window body */
        mui_canvas_line(cv, cx - s * 0.22f, cy - s * 0.02f, cx - s * 0.10f, cy + s * 0.09f, psw, hdr_c, 1.0f);
        mui_canvas_line(cv, cx - s * 0.10f, cy + s * 0.09f, cx - s * 0.22f, cy + s * 0.20f, psw, hdr_c, 1.0f);
        mui_canvas_line(cv, cx + s * 0.01f, cy + s * 0.20f, cx + s * 0.20f, cy + s * 0.20f, psw, brd_c, 1.0f);
        break;
    }

    case MUI_BADGE_SYNC:
    default:
    {
        /* Flat accent circle with two true analytical 118-deg circular sync arcs + arrowheads */
        COLORREF bg = gnome ? RGB(53, 132, 228) : RGB(0, 120, 215);
        float ar  = r * 0.50f;
        float asw = mui_maxf(1.4f, s * 0.072f);
        float hw  = 0.5f * asw;
        float hlen = asw * 1.65f;
        float hwid = asw * 1.55f;
        /* Arc 1: -152 deg clockwise by 118 deg to -34 deg; Arc 2: +28 deg clockwise by 118 deg to +146 deg */
        float mid1  = (-152.0f + 59.0f) * (MUI_PI / 180.0f);
        float mid2  = (28.0f   + 59.0f) * (MUI_PI / 180.0f);
        float halfs = 59.0f * (MUI_PI / 180.0f);
        float cm1 = mui_cosf(mid1), sm1 = mui_sinf(mid1);
        float cm2 = mui_cosf(mid2), sm2 = mui_sinf(mid2);
        float ca  = mui_cosf(halfs), sa = mui_sinf(halfs);
        float e1  = -34.0f * (MUI_PI / 180.0f);
        float nx1 = mui_cosf(e1), ny1 = mui_sinf(e1);
        float tx1 = -ny1, ty1 = nx1;
        float ax1 = cx + ar * nx1, ay1 = cy + ar * ny1;
        /* Exact 180-deg symmetry for second arrowhead */
        float ax2 = 2.0f * cx - ax1, ay2 = 2.0f * cy - ay1;
        float tx2 = -tx1, ty2 = -ty1, nx2 = -nx1, ny2 = -ny1;
        int x, y;

        mui_canvas_circle(cv, cx, cy, r, bg, bg, 1.0f, 0, 0.0f, 0.0f);

        for (y = 0; y < h; y++)
        {
            float py = (float)y + 0.5f;
            DWORD *row = cv->bits + (size_t)y * cv->w;
            for (x = 0; x < w; x++)
            {
                float px = (float)x + 0.5f;
                float da1 = mui_sdf_arc_precomp(px, py, cx, cy, ar, cm1, sm1, ca, sa, hw, TRUE);
                float da2 = mui_sdf_arc_precomp(px, py, cx, cy, ar, cm2, sm2, ca, sa, hw, TRUE);
                float dh1 = mui_sdf_triangle(px, py,
                                             ax1 + tx1 * hlen, ay1 + ty1 * hlen,
                                             ax1 - tx1 * (hlen * 0.35f) + nx1 * hwid, ay1 - ty1 * (hlen * 0.35f) + ny1 * hwid,
                                             ax1 - tx1 * (hlen * 0.35f) - nx1 * hwid, ay1 - ty1 * (hlen * 0.35f) - ny1 * hwid);
                float dh2 = mui_sdf_triangle(px, py,
                                             ax2 + tx2 * hlen, ay2 + ty2 * hlen,
                                             ax2 - tx2 * (hlen * 0.35f) + nx2 * hwid, ay2 - ty2 * (hlen * 0.35f) + ny2 * hwid,
                                             ax2 - tx2 * (hlen * 0.35f) - nx2 * hwid, ay2 - ty2 * (hlen * 0.35f) - ny2 * hwid);
                float d = mui_minf(mui_minf(da1, dh1), mui_minf(da2, dh2));
                if (d < 0.75f)
                {
                    float cov = mui_clampf(0.5f - d, 0.0f, 1.0f);
                    row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(RGB(255, 255, 255), cov));
                }
            }
        }
        break;
    }
    }
}

static inline void mui_draw_status_badge(HDC hdc, const RECT *rc, enum mui_badge_kind kind)
{
    MUI_CANVAS cv;
    int w = rc->right - rc->left;
    int h = rc->bottom - rc->top;

    if (w <= 4 || h <= 4) return;
    if (!mui_canvas_begin(hdc, &cv, w, h)) return;
    mui_draw_status_badge_on_canvas(&cv, w, h, kind);
    mui_canvas_flush_and_end(hdc, &cv, rc->left, rc->top);
}

/*
 * Synthesize a crisp 32-bpp alpha HICON at exact pixel size (e.g. 16x16 or 32x32).
 * Un-premultiplies RGB channels before CreateIconIndirect because Wine's create_alpha_bitmap
 * premultiplies color bytes by alpha internally.
 */
static inline HICON mui_create_badge_hicon(enum mui_badge_kind kind, int size_px)
{
    MUI_CANVAS cv;
    HBITMAP mask_bmp;
    ICONINFO ii;
    HICON hicon = NULL;
    int mask_stride, x, y;
    BYTE *mask_bits;

    if (size_px <= 4 || size_px > 256) return NULL;
    if (!mui_canvas_begin(NULL, &cv, size_px, size_px))
        return NULL;

    mui_draw_status_badge_on_canvas(&cv, size_px, size_px, kind);

    mask_stride = (((size_px + 15) >> 4) << 1);
    mask_bits = (BYTE *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (size_t)mask_stride * (size_t)size_px);
    if (mask_bits)
    {
        for (y = 0; y < size_px; y++)
        {
            DWORD *row = cv.bits + (size_t)y * (size_t)size_px;
            BYTE *mrow = mask_bits + (size_t)y * (size_t)mask_stride;
            for (x = 0; x < size_px; x++)
            {
                DWORD px = row[x];
                DWORD a  = px >> 24;
                if (a == 0)
                {
                    row[x] = 0;
                    mrow[x >> 3] |= (BYTE)(0x80u >> (x & 7));
                }
                else if (a < 255)
                {
                    DWORD r = (((px >> 16) & 0xff) * 255 + (a >> 1)) / a;
                    DWORD g = (((px >> 8)  & 0xff) * 255 + (a >> 1)) / a;
                    DWORD b = ((px & 0xff) * 255 + (a >> 1)) / a;
                    if (r > 255) r = 255;
                    if (g > 255) g = 255;
                    if (b > 255) b = 255;
                    row[x] = (a << 24) | (r << 16) | (g << 8) | b;
                }
            }
        }
        SelectObject(cv.mem_dc, cv.old_bmp);
        mask_bmp = CreateBitmap(size_px, size_px, 1, 1, mask_bits);
        if (mask_bmp)
        {
            memset(&ii, 0, sizeof(ii));
            ii.fIcon    = TRUE;
            ii.hbmMask  = mask_bmp;
            ii.hbmColor = cv.bmp;
            hicon = CreateIconIndirect(&ii);
            DeleteObject(mask_bmp);
        }
        HeapFree(GetProcessHeap(), 0, mask_bits);
    }
    else
    {
        SelectObject(cv.mem_dc, cv.old_bmp);
    }

    DeleteObject(cv.bmp);
    DeleteDC(cv.mem_dc);
    return hicon;
}

static int CALLBACK mui_enum_font_cb(const LOGFONTW *lf, const TEXTMETRICW *tm, DWORD type, LPARAM lp)
{
    (void)lf;
    (void)tm;
    (void)type;
    *(BOOL *)lp = TRUE;
    return 0;
}

static inline HDC mui_get_screen_dc(void)
{
#ifdef _USER32_
    return NtUserGetDC(0);
#else
    return GetDC(NULL);
#endif
}

static inline void mui_release_screen_dc(HDC dc)
{
#ifdef _USER32_
    NtUserReleaseDC(0, dc);
#else
    ReleaseDC(NULL, dc);
#endif
}

static inline const WCHAR *mui_pick_ui_font_face(HDC hdc)
{
    static const WCHAR * const win10_candidates[] =
    {
        L"Microsoft YaHei UI",
        L"Microsoft YaHei",
        L"Noto Sans CJK SC",
        L"WenQuanYi Micro Hei",
        L"Segoe UI",
        L"Tahoma",
    };
    static const WCHAR * const gnome_candidates[] =
    {
        L"Noto Sans CJK SC",
        L"WenQuanYi Micro Hei",
        L"Microsoft YaHei UI",
        L"Microsoft YaHei",
        L"Ubuntu",
        L"Cantarell",
        L"DejaVu Sans",
        L"Tahoma",
    };
    static WCHAR cached_win10[LF_FACESIZE];
    static WCHAR cached_gnome[LF_FACESIZE];
    BOOL gnome = mui_is_gnome_style();
    WCHAR *dst = gnome ? cached_gnome : cached_win10;
    const WCHAR * const *list = gnome ? gnome_candidates : win10_candidates;
    UINT count = gnome ? ARRAY_SIZE(gnome_candidates) : ARRAY_SIZE(win10_candidates);
    HDC probe_dc;
    UINT i;

    if (dst[0])
        return dst;

    probe_dc = hdc ? hdc : mui_get_screen_dc();
    for (i = 0; i < count; i++)
    {
        LOGFONTW lf;
        BOOL found = FALSE;
        memset(&lf, 0, sizeof(lf));
        lf.lfCharSet = DEFAULT_CHARSET;
        lstrcpynW(lf.lfFaceName, list[i], LF_FACESIZE);
        if (probe_dc)
            EnumFontFamiliesExW(probe_dc, &lf, mui_enum_font_cb, (LPARAM)&found, 0);
        if (found)
        {
            lstrcpynW(dst, list[i], LF_FACESIZE);
            break;
        }
    }
    if (!dst[0])
        lstrcpynW(dst, L"Tahoma", LF_FACESIZE);

    if (!hdc && probe_dc) mui_release_screen_dc(probe_dc);
    return dst;
}

static inline HFONT mui_create_font(int dpi, int pt_tenths, int weight)
{
    LOGFONTW lf;
    int eff_dpi = dpi > 0 ? dpi : 96;
    memset(&lf, 0, sizeof(lf));
    lf.lfHeight = -MulDiv(pt_tenths, eff_dpi, 720);
    lf.lfWeight = weight;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = ANTIALIASED_QUALITY;
    lf.lfPitchAndFamily = VARIABLE_PITCH | FF_SWISS;
    lstrcpynW(lf.lfFaceName, mui_pick_ui_font_face(NULL), LF_FACESIZE);
    return CreateFontIndirectW(&lf);
}

static BOOL CALLBACK mui_set_child_font_cb(HWND child, LPARAM lp)
{
    SendMessageW(child, WM_SETFONT, (WPARAM)lp, FALSE);
    return TRUE;
}

static inline void mui_apply_font_tree(HWND root, HFONT font)
{
    if (!root || !font) return;
    SendMessageW(root, WM_SETFONT, (WPARAM)font, FALSE);
    EnumChildWindows(root, mui_set_child_font_cb, (LPARAM)font);
}

#endif /* __WINE_MODERN_UI_H */
