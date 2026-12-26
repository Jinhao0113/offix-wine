/*
 * Modern Anti-Aliased Pill Progress Control (v5 & v6)
 *
 * Copyright 1997, 2002 Dimitrie O. Paun
 * Copyright 1998, 1999 Eric Kohl
 * Copyright 2026 Offix Contributors
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA 02110-1301, USA
 */

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "windef.h"
#include "winbase.h"
#include "wingdi.h"
#include "winuser.h"
#include "winnls.h"
#include "commctrl.h"
#include "comctl32.h"
#include "wine/modern_ui.h"
#include "wine/debug.h"

WINE_DEFAULT_DEBUG_CHANNEL(progress);

typedef struct
{
    HWND      Self;         /* The window handle for this control */
    INT       CurVal;       /* Current progress value */
    INT       MinVal;       /* Minimum progress value */
    INT       MaxVal;       /* Maximum progress value */
    INT       Step;         /* Step to use on PBM_STEPIT */
    INT       MarqueePos;   /* Smooth marquee animation phase (0..999 permille) */
    BOOL      Marquee;      /* Whether the marquee animation is enabled */
    COLORREF  ColorBar;     /* Custom bar color or CLR_DEFAULT */
    COLORREF  ColorBk;      /* Custom track color or CLR_DEFAULT */
    HFONT     Font;         /* Handle to font */
    UINT      State;        /* PBST_NORMAL, PBST_PAUSED, PBST_ERROR */
} PROGRESS_INFO;

#define ID_MARQUEE_TIMER       1
#define DEFAULT_MARQUEE_PERIOD 16
#define MARQUEE_PHASE_MAX      1000
#define MARQUEE_PHASE_STEP     15

static void PROGRESS_Invalidate( const PROGRESS_INFO *infoPtr, INT old, INT new )
{
    InvalidateRect( infoPtr->Self, NULL, old > new );
}

/* Clip & render a smooth rounded fill capsule inside the outer pill track SDF */
static void PROGRESS_RenderSegment( MUI_CANVAS *cv, float track_cx, float track_cy,
                                    float track_hx, float track_hy, float track_r,
                                    float seg_x0, float seg_y0, float seg_x1, float seg_y1,
                                    float seg_r, COLORREF c_top, COLORREF c_bot, BOOL vertical )
{
    float scx = 0.5f * (seg_x0 + seg_x1);
    float scy = 0.5f * (seg_y0 + seg_y1);
    float shx = 0.5f * (seg_x1 - seg_x0);
    float shy = 0.5f * (seg_y1 - seg_y0);
    float max_sr = shx < shy ? shx : shy;
    int ix0, iy0, ix1, iy1, x, y;

    if (shx <= 0.2f || shy <= 0.2f) return;
    if (seg_r > max_sr) seg_r = max_sr;

    ix0 = (int)(seg_x0 - 2.0f); if (ix0 < 0) ix0 = 0;
    iy0 = (int)(seg_y0 - 2.0f); if (iy0 < 0) iy0 = 0;
    ix1 = (int)(seg_x1 + 2.5f); if (ix1 > cv->w) ix1 = cv->w;
    iy1 = (int)(seg_y1 + 2.5f); if (iy1 > cv->h) iy1 = cv->h;

    for (y = iy0; y < iy1; y++)
    {
        float py = (float)y + 0.5f;
        DWORD *row = cv->bits + (size_t)y * cv->w;
        for (x = ix0; x < ix1; x++)
        {
            float px = (float)x + 0.5f;
            float d_track = mui_sdf_round_box(px, py, track_cx, track_cy, track_hx, track_hy, track_r);
            float d_seg, cov_track, cov_seg, cov, t;
            COLORREF col;

            if (d_track >= 0.75f) continue;
            d_seg = mui_sdf_round_box(px, py, scx, scy, shx, shy, seg_r);
            if (d_seg >= 0.75f) continue;

            cov_track = mui_clampf(0.5f - d_track, 0.0f, 1.0f);
            cov_seg   = mui_clampf(0.5f - d_seg, 0.0f, 1.0f);
            cov = cov_track * cov_seg;
            if (cov <= 0.0f) continue;

            t = vertical ? ((seg_x1 > seg_x0 + 1.0f) ? (px - seg_x0) / (seg_x1 - seg_x0) : 0.0f)
                         : ((seg_y1 > seg_y0 + 1.0f) ? (py - seg_y0) / (seg_y1 - seg_y0) : 0.0f);
            col = (c_top == c_bot) ? c_top : mui_lerp_color(c_top, c_bot, t);
            row[x] = mui_blend_premul(row[x], mui_pack_premul_argb(col, cov));
        }
    }
}

/***********************************************************************
 * PROGRESS_Draw
 * Draws the modern pill progress bar (flicker-free double buffered).
 */
static LRESULT PROGRESS_Draw( PROGRESS_INFO *infoPtr, HDC target_dc )
{
    RECT client;
    int w, h, dpi;
    DWORD style;
    BOOL vertical;
    COLORREF track_col, track_brd, bar_top, bar_bot;
    HDC mem_dc;
    HBITMAP mem_bmp, old_bmp;
    HWND parent;
    HBRUSH bg_brush = NULL;
    MUI_CANVAS cv;
    float pad, tx0, ty0, tx1, ty1, tcx, tcy, thx, thy, pill_r;

    GetClientRect( infoPtr->Self, &client );
    w = client.right - client.left;
    h = client.bottom - client.top;
    if (w <= 1 || h <= 1) return 0;

    dpi = GetDpiForWindow( infoPtr->Self );
    style = GetWindowLongW( infoPtr->Self, GWL_STYLE );
    vertical = (style & PBS_VERTICAL) != 0;

    /* Double-buffer onto an offscreen bitmap initialized with parent background */
    mem_dc = CreateCompatibleDC( target_dc );
    if (!mem_dc) return 0;
    mem_bmp = CreateCompatibleBitmap( target_dc, w, h );
    if (!mem_bmp)
    {
        DeleteDC( mem_dc );
        return 0;
    }
    old_bmp = SelectObject( mem_dc, mem_bmp );

    parent = GetParent( infoPtr->Self );
    if (parent)
        bg_brush = (HBRUSH)SendMessageW( parent, WM_CTLCOLORSTATIC, (WPARAM)mem_dc, (LPARAM)infoPtr->Self );
#if __WINE_COMCTL32_VERSION == 6
    if (GetWindowTheme( infoPtr->Self ))
        DrawThemeParentBackground( infoPtr->Self, mem_dc, &client );
    else
#endif
    FillRect( mem_dc, &client, bg_brush ? bg_brush : GetSysColorBrush( COLOR_BTNFACE ) );

    if (infoPtr->ColorBk != CLR_DEFAULT)
    {
        track_col = infoPtr->ColorBk;
        track_brd = mui_lerp_color( track_col, RGB(0, 0, 0), 0.16f );
    }
    else
    {
        const struct mui_theme_tokens *tok = mui_tokens_for( mui_is_gnome_style(), mui_is_window_dark( infoPtr->Self ) );
        track_col = tok->surface_track;
        track_brd = mui_is_gnome_style() ? track_col : tok->border_default;
    }

    if (infoPtr->ColorBar != CLR_DEFAULT)
    {
        bar_top = bar_bot = infoPtr->ColorBar;
    }
    else if (infoPtr->State == PBST_ERROR)
    {
        bar_top = bar_bot = MUI_PROGRESS_ERROR;
    }
    else if (infoPtr->State == PBST_PAUSED)
    {
        bar_top = bar_bot = MUI_PROGRESS_PAUSED;
    }
    else
    {
        bar_top = bar_bot = MUI_PROGRESS_NORMAL;
    }

    if (!mui_is_gnome_style())
    {
        /* Authentic Windows 10 rectangular progress bar: 1px #BCBCBC frame + #E6E6E6 track + flat #06B025 green fill */
        RECT trk_rc = { 0, 0, w, h };
        RECT inner = { 1, 1, max(1, w - 1), max(1, h - 1) };
        mui_draw_round_rect( mem_dc, &trk_rc, 0.0f, track_col, track_col, 1.0f, track_brd, 1.0f, 1.0f );

        if (inner.right > inner.left && inner.bottom > inner.top)
        {
            RECT fill_rc = inner;
            BOOL has_fill = FALSE;
            if (style & PBS_MARQUEE)
            {
                int span = vertical ? (inner.bottom - inner.top) : (inner.right - inner.left);
                int seg_len = max( 12, (span * 28) / 100 );
                int travel = span + seg_len;
                int offset = (int)((LONGLONG)(infoPtr->MarqueePos % MARQUEE_PHASE_MAX) * travel / MARQUEE_PHASE_MAX) - seg_len;
                if (vertical)
                {
                    fill_rc.bottom = min( inner.bottom, inner.bottom - offset );
                    fill_rc.top    = max( inner.top, inner.bottom - offset - seg_len );
                }
                else
                {
                    fill_rc.left  = max( inner.left, inner.left + offset );
                    fill_rc.right = min( inner.right, inner.left + offset + seg_len );
                }
                has_fill = (fill_rc.right > fill_rc.left && fill_rc.bottom > fill_rc.top);
            }
            else if (infoPtr->MaxVal > infoPtr->MinVal && infoPtr->CurVal > infoPtr->MinVal)
            {
                float frac = mui_clampf( (float)(infoPtr->CurVal - infoPtr->MinVal) /
                                         (float)(infoPtr->MaxVal - infoPtr->MinVal), 0.0f, 1.0f );
                if (vertical)
                {
                    int fill_len = (int)((float)(inner.bottom - inner.top) * frac + 0.5f);
                    fill_rc.top = max( inner.top, inner.bottom - fill_len );
                }
                else
                {
                    int fill_len = (int)((float)(inner.right - inner.left) * frac + 0.5f);
                    fill_rc.right = min( inner.right, inner.left + fill_len );
                }
                has_fill = (fill_rc.right > fill_rc.left && fill_rc.bottom > fill_rc.top);
            }

            if (has_fill)
            {
                HBRUSH fbr = CreateSolidBrush( bar_bot );
                FillRect( mem_dc, &fill_rc, fbr );
                DeleteObject( fbr );
            }
        }
        (void)cv; (void)pad; (void)tx0; (void)ty0; (void)tx1; (void)ty1; (void)tcx; (void)tcy; (void)thx; (void)thy; (void)pill_r;
    }
    else if (mui_canvas_begin( mem_dc, &cv, w, h ))
    {
        /* Authentic GNOME / GTK4 Adwaita slim flat 6px progress bar centered inside control rect */
        int slim = max( 4, mui_scale( 6, dpi ) );
        if (vertical)
        {
            int bar_w = min( w, slim );
            tx0 = 0.5f * (float)(w - bar_w);
            tx1 = tx0 + (float)bar_w;
            ty0 = 0.0f;
            ty1 = (float)h;
        }
        else
        {
            int bar_h = min( h, slim );
            tx0 = 0.0f;
            tx1 = (float)w;
            ty0 = 0.5f * (float)(h - bar_h);
            ty1 = ty0 + (float)bar_h;
        }
        tcx = 0.5f * (tx0 + tx1);
        tcy = 0.5f * (ty0 + ty1);
        thx = 0.5f * (tx1 - tx0);
        thy = 0.5f * (ty1 - ty0);
        pill_r = min( thx, thy );

        mui_canvas_round_rect_grad( &cv, tx0, ty0, tx1, ty1, pill_r,
                                    track_col, track_col, 1.0f, 0, 0.0f, 0.0f );

        if (style & PBS_MARQUEE)
        {
            float span = vertical ? (ty1 - ty0) : (tx1 - tx0);
            float seg_len = max( 8.0f, span * 0.30f );
            float phase = (float)(infoPtr->MarqueePos % MARQUEE_PHASE_MAX) / (float)MARQUEE_PHASE_MAX;
            float offset = phase * (span + seg_len) - seg_len;
            if (vertical)
            {
                float sy1 = ty1 - offset;
                float sy0 = sy1 - seg_len;
                PROGRESS_RenderSegment( &cv, tcx, tcy, thx, thy, pill_r,
                                        tx0, sy0, tx1, sy1, pill_r, bar_top, bar_bot, TRUE );
            }
            else
            {
                float sx0 = tx0 + offset;
                float sx1 = sx0 + seg_len;
                PROGRESS_RenderSegment( &cv, tcx, tcy, thx, thy, pill_r,
                                        sx0, ty0, sx1, ty1, pill_r, bar_top, bar_bot, FALSE );
            }
        }
        else if (infoPtr->MaxVal > infoPtr->MinVal && infoPtr->CurVal > infoPtr->MinVal)
        {
            float frac = mui_clampf( (float)(infoPtr->CurVal - infoPtr->MinVal) /
                                     (float)(infoPtr->MaxVal - infoPtr->MinVal), 0.0f, 1.0f );
            if (vertical)
            {
                float span = ty1 - ty0;
                float fill_len = span * frac;
                if (fill_len > 0.0f && fill_len < pill_r * 1.6f) fill_len = min( span, pill_r * 1.6f );
                PROGRESS_RenderSegment( &cv, tcx, tcy, thx, thy, pill_r,
                                        tx0, ty1 - fill_len, tx1, ty1, pill_r, bar_top, bar_bot, TRUE );
            }
            else
            {
                float span = tx1 - tx0;
                float fill_len = span * frac;
                if (fill_len > 0.0f && fill_len < pill_r * 1.6f) fill_len = min( span, pill_r * 1.6f );
                PROGRESS_RenderSegment( &cv, tcx, tcy, thx, thy, pill_r,
                                        tx0, ty0, tx0 + fill_len, ty1, pill_r, bar_top, bar_bot, FALSE );
            }
        }

        mui_canvas_flush_and_end( mem_dc, &cv, 0, 0 );
    }

    BitBlt( target_dc, 0, 0, w, h, mem_dc, 0, 0, SRCCOPY );
    SelectObject( mem_dc, old_bmp );
    DeleteObject( mem_bmp );
    DeleteDC( mem_dc );
    return 0;
}

static LRESULT PROGRESS_Paint( PROGRESS_INFO *infoPtr, HDC hdc )
{
    PAINTSTRUCT ps;
    if (hdc) return PROGRESS_Draw( infoPtr, hdc );
    hdc = BeginPaint( infoPtr->Self, &ps );
    PROGRESS_Draw( infoPtr, hdc );
    EndPaint( infoPtr->Self, &ps );
    return 0;
}

static void PROGRESS_UpdateMarquee( PROGRESS_INFO *infoPtr )
{
    infoPtr->MarqueePos = (infoPtr->MarqueePos + MARQUEE_PHASE_STEP) % MARQUEE_PHASE_MAX;
    InvalidateRect( infoPtr->Self, NULL, FALSE );
    UpdateWindow( infoPtr->Self );
}

static void PROGRESS_CoercePos( PROGRESS_INFO *infoPtr )
{
    if (infoPtr->CurVal < infoPtr->MinVal)
        infoPtr->CurVal = infoPtr->MinVal;
    if (infoPtr->CurVal > infoPtr->MaxVal)
        infoPtr->CurVal = infoPtr->MaxVal;
}

static HFONT PROGRESS_SetFont( PROGRESS_INFO *infoPtr, HFONT hFont, BOOL bRedraw )
{
    HFONT hOldFont = infoPtr->Font;
    (void)bRedraw;
    infoPtr->Font = hFont;
    return hOldFont;
}

static DWORD PROGRESS_SetRange( PROGRESS_INFO *infoPtr, int low, int high )
{
    DWORD res = MAKELONG(LOWORD(infoPtr->MinVal), LOWORD(infoPtr->MaxVal));
    if (infoPtr->MinVal == low && infoPtr->MaxVal == high) return res;

    infoPtr->MinVal = low;
    infoPtr->MaxVal = high;
    PROGRESS_CoercePos( infoPtr );
    InvalidateRect( infoPtr->Self, NULL, FALSE );
    return res;
}

static UINT PROGRESS_SetPos( PROGRESS_INFO *infoPtr, INT pos )
{
    DWORD style = GetWindowLongW( infoPtr->Self, GWL_STYLE );

    if (style & PBS_MARQUEE)
    {
        PROGRESS_UpdateMarquee( infoPtr );
        return 1;
    }
    else
    {
        UINT oldVal = infoPtr->CurVal;
        if ((INT)oldVal != pos)
        {
            infoPtr->CurVal = pos;
            PROGRESS_CoercePos( infoPtr );
            TRACE("PBM_SETPOS: current pos changed from %d to %d\n", oldVal, infoPtr->CurVal);
            PROGRESS_Invalidate( infoPtr, oldVal, infoPtr->CurVal );
            UpdateWindow( infoPtr->Self );
            NotifyWinEvent( EVENT_OBJECT_VALUECHANGE, infoPtr->Self, OBJID_CLIENT, 0 );
        }
        return oldVal;
    }
}

static UINT PROGRESS_SetState( HWND hwnd, PROGRESS_INFO *infoPtr, UINT state )
{
    UINT prev_state = infoPtr->State;

    if (state == PBST_NORMAL || state == PBST_PAUSED || state == PBST_ERROR)
        infoPtr->State = state;
    else
        return 0;

    if (state != prev_state)
    {
        NotifyWinEvent( EVENT_OBJECT_STATECHANGE, hwnd, OBJID_CLIENT, 0 );
        InvalidateRect( hwnd, NULL, FALSE );
    }
    return prev_state;
}

static void PROGRESS_StripLegacyEdges( HWND hwnd )
{
    DWORD style = GetWindowLongW( hwnd, GWL_STYLE );
    DWORD ex_style = GetWindowLongW( hwnd, GWL_EXSTYLE );
    DWORD new_style = style & ~WS_BORDER;
    DWORD new_ex = ex_style & ~(WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE | WS_EX_STATICEDGE);

    if (new_style != style) SetWindowLongW( hwnd, GWL_STYLE, new_style );
    if (new_ex != ex_style) SetWindowLongW( hwnd, GWL_EXSTYLE, new_ex );
}

static LRESULT PROGRESS_ThemeChanged( HWND hwnd )
{
#if __WINE_COMCTL32_VERSION == 6
    CloseThemeData( GetWindowTheme( hwnd ) );
    OpenThemeData( hwnd, L"Progress" );
#endif
    PROGRESS_StripLegacyEdges( hwnd );
    InvalidateRect( hwnd, NULL, FALSE );
    return 0;
}

/***********************************************************************
 *           ProgressWindowProc
 */
static LRESULT WINAPI ProgressWindowProc( HWND hwnd, UINT message,
                                          WPARAM wParam, LPARAM lParam )
{
    PROGRESS_INFO *infoPtr;

    TRACE("hwnd %p, msg %04x, wparam %Ix, lParam %Ix\n", hwnd, message, wParam, lParam);

    infoPtr = (PROGRESS_INFO *)GetWindowLongPtrW( hwnd, 0 );

    if (!infoPtr && message != WM_CREATE)
        return DefWindowProcW( hwnd, message, wParam, lParam );

    switch (message)
    {
    case WM_CREATE:
    {
        COMCTL32_OpenThemeForWindow( hwnd, L"Progress" );
        PROGRESS_StripLegacyEdges( hwnd );
        SetWindowPos( hwnd, 0, 0, 0, 0, 0,
                      SWP_FRAMECHANGED | SWP_NOSIZE | SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );

        infoPtr = Alloc( sizeof(*infoPtr) );
        if (!infoPtr) return -1;
        SetWindowLongPtrW( hwnd, 0, (DWORD_PTR)infoPtr );

        infoPtr->Self = hwnd;
        infoPtr->MinVal = 0;
        infoPtr->MaxVal = 100;
        infoPtr->CurVal = 0;
        infoPtr->Step = 10;
        infoPtr->MarqueePos = 0;
        infoPtr->Marquee = FALSE;
        infoPtr->ColorBar = CLR_DEFAULT;
        infoPtr->ColorBk = CLR_DEFAULT;
        infoPtr->Font = 0;
        infoPtr->State = PBST_NORMAL;
        return 0;
    }

    case WM_DESTROY:
        if (infoPtr->Marquee)
            KillTimer( infoPtr->Self, ID_MARQUEE_TIMER );
        Free( infoPtr );
        SetWindowLongPtrW( hwnd, 0, 0 );
        COMCTL32_CloseThemeForWindow( hwnd );
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_GETFONT:
        return (LRESULT)infoPtr->Font;

    case WM_SETFONT:
        return (LRESULT)PROGRESS_SetFont( infoPtr, (HFONT)wParam, (BOOL)lParam );

    case WM_GETOBJECT:
        if ((LONG)lParam == OBJID_QUERYCLASSNAMEIDX)
            return 0x1000d;
        return DefWindowProcW( hwnd, message, wParam, lParam );

    case WM_PRINTCLIENT:
    case WM_PAINT:
        return PROGRESS_Paint( infoPtr, (HDC)wParam );

    case WM_TIMER:
        if (wParam == ID_MARQUEE_TIMER)
            PROGRESS_UpdateMarquee( infoPtr );
        return 0;

    case WM_THEMECHANGED:
        return PROGRESS_ThemeChanged( hwnd );

    case PBM_DELTAPOS:
    {
        INT oldVal = infoPtr->CurVal;
        if (wParam != 0)
        {
            infoPtr->CurVal += (INT)wParam;
            PROGRESS_CoercePos( infoPtr );
            PROGRESS_Invalidate( infoPtr, oldVal, infoPtr->CurVal );
            UpdateWindow( infoPtr->Self );
        }
        return oldVal;
    }

    case PBM_SETPOS:
        return PROGRESS_SetPos( infoPtr, wParam );

    case PBM_SETRANGE:
        return PROGRESS_SetRange( infoPtr, (int)LOWORD(lParam), (int)HIWORD(lParam) );

    case PBM_SETSTEP:
    {
        INT oldStep = infoPtr->Step;
        infoPtr->Step = (INT)wParam;
        return oldStep;
    }

    case PBM_GETSTEP:
        return infoPtr->Step;

    case PBM_STEPIT:
    {
        int oldVal = infoPtr->CurVal;
        if (infoPtr->MinVal != infoPtr->MaxVal)
        {
            infoPtr->CurVal += infoPtr->Step;
            if (infoPtr->CurVal > infoPtr->MaxVal)
                infoPtr->CurVal = (infoPtr->CurVal - infoPtr->MinVal) % (infoPtr->MaxVal - infoPtr->MinVal) + infoPtr->MinVal;
            if (infoPtr->CurVal < infoPtr->MinVal)
                infoPtr->CurVal = (infoPtr->CurVal - infoPtr->MinVal) % (infoPtr->MaxVal - infoPtr->MinVal) + infoPtr->MaxVal;

            if (oldVal != infoPtr->CurVal)
            {
                PROGRESS_Invalidate( infoPtr, oldVal, infoPtr->CurVal );
                UpdateWindow( infoPtr->Self );
            }
        }
        return oldVal;
    }

    case PBM_SETRANGE32:
        return PROGRESS_SetRange( infoPtr, (int)wParam, (int)lParam );

    case PBM_GETRANGE:
        if (lParam)
        {
            ((PPBRANGE)lParam)->iLow = infoPtr->MinVal;
            ((PPBRANGE)lParam)->iHigh = infoPtr->MaxVal;
        }
        return wParam ? infoPtr->MinVal : infoPtr->MaxVal;

    case PBM_GETPOS:
        return infoPtr->CurVal;

    case PBM_SETBARCOLOR:
    {
        COLORREF clr = infoPtr->ColorBar;
        infoPtr->ColorBar = (COLORREF)lParam;
        InvalidateRect( hwnd, NULL, FALSE );
        return clr;
    }

    case PBM_GETBARCOLOR:
        return infoPtr->ColorBar;

    case PBM_SETBKCOLOR:
    {
        COLORREF clr = infoPtr->ColorBk;
        infoPtr->ColorBk = (COLORREF)lParam;
        InvalidateRect( hwnd, NULL, FALSE );
        return clr;
    }

    case PBM_GETBKCOLOR:
        return infoPtr->ColorBk;

    case PBM_SETSTATE:
        return PROGRESS_SetState( hwnd, infoPtr, wParam );

    case PBM_GETSTATE:
        return infoPtr->State;

    case PBM_SETMARQUEE:
        if (wParam != 0)
        {
            UINT req = (UINT)lParam;
            /* Clamp default 30ms chunk period to smooth ~60fps unless caller asked for very slow custom tick */
            UINT period = (req == 0 || req == 30) ? DEFAULT_MARQUEE_PERIOD : min( req, 50U );
            infoPtr->Marquee = TRUE;
            SetTimer( infoPtr->Self, ID_MARQUEE_TIMER, period, NULL );
        }
        else
        {
            infoPtr->Marquee = FALSE;
            KillTimer( infoPtr->Self, ID_MARQUEE_TIMER );
        }
        return infoPtr->Marquee;

    default:
        if ((message >= WM_USER) && (message < WM_APP) && !COMCTL32_IsReflectedMessage(message))
            ERR("unknown msg %04x, wp %Ix, lp %Ix\n", message, wParam, lParam );
        return DefWindowProcW( hwnd, message, wParam, lParam );
    }
}

void PROGRESS_Register(void)
{
    WNDCLASSW wndClass;

    ZeroMemory( &wndClass, sizeof(wndClass) );
    wndClass.style         = CS_GLOBALCLASS | CS_VREDRAW | CS_HREDRAW;
    wndClass.lpfnWndProc   = ProgressWindowProc;
    wndClass.cbClsExtra    = 0;
    wndClass.cbWndExtra    = sizeof(PROGRESS_INFO *);
    wndClass.hCursor       = LoadCursorW( 0, (LPWSTR)IDC_ARROW );
    wndClass.lpszClassName = PROGRESS_CLASSW;

    RegisterClassW( &wndClass );
}
