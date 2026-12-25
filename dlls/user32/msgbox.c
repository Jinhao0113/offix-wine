/*
 * Modern Message Boxes
 *
 * Copyright 1995 Bernd Schmidt
 * Copyright 2004 Ivan Leo Puoti, Juan Lang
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
#include <string.h>

#include "windef.h"
#include "winbase.h"
#include "wingdi.h"
#include "winternl.h"
#include "dlgs.h"
#include "user_private.h"
#include "resources.h"
#include "wine/modern_ui.h"
#include "wine/debug.h"

WINE_DEFAULT_DEBUG_CHANNEL(msgbox);

#ifndef MB_TIMEDOUT
#define MB_TIMEDOUT 32000
#endif

#define MSGBOX_TIMER_ID 0x4d42

struct ThreadWindows
{
    UINT numHandles;
    UINT numAllocs;
    HWND *handles;
};

struct msgbox_modern_ctx
{
    MSGBOXPARAMSW params;
    DWORD timeout_ms;
    HFONT font_body;
    HBRUSH br_card;
    HBRUSH br_footer;
    int footer_top;
    BOOL has_vector_badge;
    enum mui_badge_kind badge_kind;
    RECT badge_rc;
    BOOL has_cancel_key;
    int single_btn_id;
};

static BOOL CALLBACK MSGBOX_EnumProc(HWND hwnd, LPARAM lParam)
{
    struct ThreadWindows *threadWindows = (struct ThreadWindows *)lParam;

    if (!NtUserEnableWindow(hwnd, FALSE))
    {
        if (threadWindows->numHandles >= threadWindows->numAllocs)
        {
            threadWindows->handles = HeapReAlloc(GetProcessHeap(), 0, threadWindows->handles,
                                                 (threadWindows->numAllocs * 2) * sizeof(HWND));
            threadWindows->numAllocs *= 2;
        }
        threadWindows->handles[threadWindows->numHandles++] = hwnd;
    }
    return TRUE;
}

static void MSGBOX_CopyToClipboard(HWND hwnd)
{
    static const int buttonOrder[10] = { IDYES, IDNO, IDOK, IDABORT, IDRETRY,
                                         IDCANCEL, IDIGNORE, IDTRYAGAIN,
                                         IDCONTINUE, IDHELP };
    WCHAR title[256] = {0}, btns[512] = {0};
    HWND hText = GetDlgItem(hwnd, MSGBOX_IDTEXT);
    int text_len = hText ? GetWindowTextLengthW(hText) : 0;
    WCHAR *text_buf, *clip_buf;
    SIZE_T total_chars;
    HGLOBAL hMem;
    UINT i;

    GetWindowTextW(hwnd, title, ARRAY_SIZE(title));
    text_buf = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (text_len + 2) * sizeof(WCHAR));
    if (!text_buf) return;
    if (hText && text_len > 0) GetWindowTextW(hText, text_buf, text_len + 1);

    for (i = 0; i < ARRAY_SIZE(buttonOrder); i++)
    {
        HWND hBtn = GetDlgItem(hwnd, buttonOrder[i]);
        if (hBtn && (GetWindowLongW(hBtn, GWL_STYLE) & WS_VISIBLE))
        {
            WCHAR btxt[64];
            if (GetWindowTextW(hBtn, btxt, ARRAY_SIZE(btxt)))
            {
                if (btns[0]) lstrcatW(btns, L"   ");
                lstrcatW(btns, btxt);
            }
        }
    }

    total_chars = lstrlenW(title) + lstrlenW(text_buf) + lstrlenW(btns) + 128;
    hMem = GlobalAlloc(GMEM_MOVEABLE, total_chars * sizeof(WCHAR));
    if (hMem)
    {
        clip_buf = GlobalLock(hMem);
        if (clip_buf)
        {
            wsprintfW(clip_buf, L"---------------------------\r\n%s\r\n---------------------------\r\n%s\r\n---------------------------\r\n%s\r\n---------------------------\r\n",
                      title, text_buf, btns);
            GlobalUnlock(hMem);
            if (OpenClipboard(hwnd))
            {
                NtUserEmptyClipboard();
                SetClipboardData(CF_UNICODETEXT, hMem);
                NtUserCloseClipboard();
                hMem = NULL;
            }
        }
        if (hMem) GlobalFree(hMem);
    }
    HeapFree(GetProcessHeap(), 0, text_buf);
}

static void MSGBOX_OnInit(HWND hwnd, struct msgbox_modern_ctx *ctx)
{
    LPMSGBOXPARAMSW lpmb = &ctx->params;
    HFONT hPrevFont;
    RECT rect;
    HWND hItem;
    HDC hdc;
    int i, buttons, visible_ids[10], visible_widths[10];
    int bspace, bh, min_bw, total_bw;
    int pad_x, pad_top, pad_bot, footer_pad_v, icon_gap;
    int theight, tleft, wwidth, wheight, wleft, wtop, bpos;
    int borheight, borwidth, iheight, iwidth, twidth, body_height, footer_h;
    int min_client_w, max_text_w, dpi;
    HMONITOR monitor;
    MONITORINFO mon_info;
    LPCWSTR lpszText;
    WCHAR *buffer = NULL;
    const WCHAR *ptr;

    static const int buttonOrder[10] = { IDYES, IDNO, IDOK, IDABORT, IDRETRY,
                                         IDCANCEL, IDIGNORE, IDTRYAGAIN,
                                         IDCONTINUE, IDHELP };

    dpi = GetDpiForWindow(hwnd);
    ctx->font_body = mui_create_font(dpi, 95, FW_NORMAL);
    ctx->br_card   = CreateSolidBrush(MUI_SURFACE_CARD);
    ctx->br_footer = CreateSolidBrush(MUI_SURFACE_APP);

    if (!IS_INTRESOURCE(lpmb->lpszCaption))
    {
        SetWindowTextW(hwnd, lpmb->lpszCaption ? lpmb->lpszCaption : L"");
    }
    else
    {
        UINT len = LoadStringW(lpmb->hInstance, LOWORD(lpmb->lpszCaption), (LPWSTR)&ptr, 0);
        if (!len) len = LoadStringW(user32_module, IDS_ERROR, (LPWSTR)&ptr, 0);
        buffer = HeapAlloc(GetProcessHeap(), 0, (len + 1) * sizeof(WCHAR));
        if (buffer)
        {
            memcpy(buffer, ptr, len * sizeof(WCHAR));
            buffer[len] = 0;
            SetWindowTextW(hwnd, buffer);
            HeapFree(GetProcessHeap(), 0, buffer);
            buffer = NULL;
        }
    }

    if (IS_INTRESOURCE(lpmb->lpszText))
    {
        UINT len = LoadStringW(lpmb->hInstance, LOWORD(lpmb->lpszText), (LPWSTR)&ptr, 0);
        lpszText = buffer = HeapAlloc(GetProcessHeap(), 0, (len + 1) * sizeof(WCHAR));
        if (buffer)
        {
            memcpy(buffer, ptr, len * sizeof(WCHAR));
            buffer[len] = 0;
        }
    }
    else
    {
        lpszText = lpmb->lpszText ? lpmb->lpszText : L"";
    }

    if ((lpmb->dwStyle & MB_TASKMODAL) && lpmb->hwndOwner == NULL)
        NtUserSetWindowPos(hwnd, (lpmb->dwStyle & MB_TOPMOST) ? HWND_TOPMOST : HWND_TOP,
                           0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
    else if (lpmb->dwStyle & MB_SYSTEMMODAL)
        NtUserSetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_FRAMECHANGED);
    else if (lpmb->dwStyle & MB_TOPMOST)
        NtUserSetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

    TRACE("%s\n", debugstr_w(lpszText));
    SetWindowTextW(GetDlgItem(hwnd, MSGBOX_IDTEXT), lpszText);
    if (ctx->font_body)
        SendDlgItemMessageW(hwnd, MSGBOX_IDTEXT, WM_SETFONT, (WPARAM)ctx->font_body, FALSE);

    /* Remove unused buttons */
    hItem = 0;
    ctx->has_cancel_key = FALSE;
    switch (lpmb->dwStyle & MB_TYPEMASK)
    {
    case MB_OK:
        ctx->has_cancel_key = TRUE;
        NtUserDestroyWindow(GetDlgItem(hwnd, IDCANCEL));
        /* fall through */
    case MB_OKCANCEL:
        ctx->has_cancel_key = TRUE;
        hItem = GetDlgItem(hwnd, IDOK);
        NtUserDestroyWindow(GetDlgItem(hwnd, IDABORT));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDRETRY));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDIGNORE));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDYES));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDNO));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDTRYAGAIN));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDCONTINUE));
        break;
    case MB_ABORTRETRYIGNORE:
        hItem = GetDlgItem(hwnd, IDABORT);
        NtUserDestroyWindow(GetDlgItem(hwnd, IDOK));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDCANCEL));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDYES));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDNO));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDCONTINUE));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDTRYAGAIN));
        break;
    case MB_YESNO:
        NtUserDestroyWindow(GetDlgItem(hwnd, IDCANCEL));
        hItem = GetDlgItem(hwnd, IDYES);
        NtUserDestroyWindow(GetDlgItem(hwnd, IDOK));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDABORT));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDRETRY));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDIGNORE));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDCONTINUE));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDTRYAGAIN));
        break;
    case MB_YESNOCANCEL:
        ctx->has_cancel_key = TRUE;
        hItem = GetDlgItem(hwnd, IDYES);
        NtUserDestroyWindow(GetDlgItem(hwnd, IDOK));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDABORT));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDRETRY));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDIGNORE));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDCONTINUE));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDTRYAGAIN));
        break;
    case MB_RETRYCANCEL:
        ctx->has_cancel_key = TRUE;
        hItem = GetDlgItem(hwnd, IDRETRY);
        NtUserDestroyWindow(GetDlgItem(hwnd, IDOK));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDABORT));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDIGNORE));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDYES));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDNO));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDCONTINUE));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDTRYAGAIN));
        break;
    case MB_CANCELTRYCONTINUE:
        ctx->has_cancel_key = TRUE;
        hItem = GetDlgItem(hwnd, IDCANCEL);
        NtUserDestroyWindow(GetDlgItem(hwnd, IDOK));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDABORT));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDIGNORE));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDYES));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDNO));
        NtUserDestroyWindow(GetDlgItem(hwnd, IDRETRY));
        break;
    }

    if (hItem) SetWindowLongW(hItem, GWL_STYLE, GetWindowLongW(hItem, GWL_STYLE) | WS_GROUP);
    if (!(lpmb->dwStyle & MB_HELP))
        NtUserDestroyWindow(GetDlgItem(hwnd, IDHELP));
    if (!ctx->has_cancel_key)
        NtUserDeleteMenu(NtUserGetSystemMenu(hwnd, FALSE), SC_CLOSE, MF_BYCOMMAND);

    /* Configure procedural vector status badge vs custom user icon */
    ctx->has_vector_badge = FALSE;
    iwidth = iheight = 0;
    switch (lpmb->dwStyle & MB_ICONMASK)
    {
    case MB_ICONEXCLAMATION:
        ctx->has_vector_badge = TRUE;
        ctx->badge_kind = MUI_BADGE_WARNING;
        break;
    case MB_ICONQUESTION:
        ctx->has_vector_badge = TRUE;
        ctx->badge_kind = MUI_BADGE_QUESTION;
        break;
    case MB_ICONASTERISK:
        ctx->has_vector_badge = TRUE;
        ctx->badge_kind = MUI_BADGE_INFO;
        break;
    case MB_ICONHAND:
        ctx->has_vector_badge = TRUE;
        ctx->badge_kind = MUI_BADGE_ERROR;
        break;
    case MB_USERICON:
        SendDlgItemMessageW(hwnd, MSGBOX_IDICON, STM_SETICON,
                            (WPARAM)LoadIconW(lpmb->hInstance, lpmb->lpszIcon), 0);
        iwidth = iheight = mui_scale(32, dpi);
        break;
    default:
        break;
    }

    if (ctx->has_vector_badge)
    {
        NtUserShowWindow(GetDlgItem(hwnd, MSGBOX_IDICON), SW_HIDE);
        iwidth = iheight = mui_scale(32, dpi);
    }
    else if ((lpmb->dwStyle & MB_ICONMASK) != MB_USERICON)
    {
        NtUserShowWindow(GetDlgItem(hwnd, MSGBOX_IDICON), SW_HIDE);
    }

    /* Non-client border delta */
    GetWindowRect(hwnd, &rect);
    borheight = rect.bottom - rect.top;
    borwidth  = rect.right - rect.left;
    GetClientRect(hwnd, &rect);
    borheight -= rect.bottom - rect.top;
    borwidth  -= rect.right - rect.left;

    monitor = MonitorFromWindow(lpmb->hwndOwner ? lpmb->hwndOwner : GetActiveWindow(), MONITOR_DEFAULTTOPRIMARY);
    mon_info.cbSize = sizeof(mon_info);
    GetMonitorInfoW(monitor, &mon_info);

    pad_x        = mui_scale(18, dpi);
    pad_top      = mui_scale(20, dpi);
    pad_bot      = mui_scale(20, dpi);
    footer_pad_v = mui_scale(10, dpi);
    icon_gap     = mui_scale(14, dpi);
    bh           = mui_scale(mui_is_gnome_style() ? 28 : 24, dpi);
    min_bw       = mui_scale(86, dpi);
    bspace       = mui_scale(8,  dpi);
    min_client_w = mui_scale(336, dpi);
    max_text_w   = min(mui_scale(480, dpi), (int)((mon_info.rcWork.right - mon_info.rcWork.left) * 2 / 3));
    if (max_text_w < mui_scale(260, dpi)) max_text_w = mui_scale(260, dpi);

    hdc = NtUserGetDC(hwnd);
    hPrevFont = SelectObject(hdc, ctx->font_body ? ctx->font_body : (HFONT)SendMessageW(hwnd, WM_GETFONT, 0, 0));

    /* Measure visible buttons in display order */
    buttons = 0;
    total_bw = 0;
    ctx->single_btn_id = 0;
    for (i = 0; i < (int)ARRAY_SIZE(buttonOrder); i++)
    {
        hItem = GetDlgItem(hwnd, buttonOrder[i]);
        if (hItem && (GetWindowLongW(hItem, GWL_STYLE) & WS_VISIBLE))
        {
            WCHAR buttonText[256];
            int w = min_bw;
            if (ctx->font_body)
                SendMessageW(hItem, WM_SETFONT, (WPARAM)ctx->font_body, FALSE);
            if (GetWindowTextW(hItem, buttonText, ARRAY_SIZE(buttonText)))
            {
                SetRect(&rect, 0, 0, 0, 0);
                DrawTextW(hdc, buttonText, -1, &rect, DT_LEFT | DT_SINGLELINE | DT_CALCRECT);
                w = max(min_bw, (int)(rect.right - rect.left) + mui_scale(28, dpi));
            }
            visible_ids[buttons] = buttonOrder[i];
            visible_widths[buttons] = w;
            total_bw += w;
            buttons++;
        }
    }
    if (buttons > 1) total_bw += bspace * (buttons - 1);
    if (buttons == 1) ctx->single_btn_id = visible_ids[0];

    /* Measure wrapped message text */
    tleft = pad_x + (iwidth ? (iwidth + icon_gap) : 0);
    SetRect(&rect, 0, 0, max_text_w, 0);
    if (lpszText[0])
    {
        DrawTextW(hdc, lpszText, -1, &rect,
                  DT_LEFT | DT_EXPANDTABS | DT_WORDBREAK | DT_EDITCONTROL | DT_CALCRECT | DT_NOPREFIX);
        twidth  = max(1, (int)rect.right);
        theight = max(mui_scale(18, dpi), (int)rect.bottom);
    }
    else
    {
        twidth  = mui_scale(120, dpi);
        theight = mui_scale(18, dpi);
    }

    SelectObject(hdc, hPrevFont);
    NtUserReleaseDC(hwnd, hdc);

    {
        int content_h = max(iheight, theight);
        int client_w = max(min_client_w, max(tleft + twidth + pad_x, total_bw + pad_x * 2));
        int text_y;

        body_height = pad_top + content_h + pad_bot;
        footer_h    = footer_pad_v * 2 + bh;
        ctx->footer_top = body_height;

        wwidth  = client_w + borwidth;
        wheight = body_height + footer_h + borheight;
        wleft   = (mon_info.rcWork.left + mon_info.rcWork.right - wwidth) / 2;
        wtop    = (mon_info.rcWork.top + mon_info.rcWork.bottom - wheight) / 2;

        NtUserSetWindowPos(hwnd, 0, wleft, wtop, wwidth, wheight,
                           SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);

        /* Align icon with top of text (or vertically center if 1-2 lines) */
        if (theight <= iheight)
        {
            int iy = pad_top + (content_h - iheight) / 2;
            SetRect(&ctx->badge_rc, pad_x, iy, pad_x + iwidth, iy + iheight);
            text_y = pad_top + (content_h - theight) / 2;
        }
        else
        {
            SetRect(&ctx->badge_rc, pad_x, pad_top, pad_x + iwidth, pad_top + iheight);
            text_y = pad_top + mui_scale(2, dpi);
        }

        if ((lpmb->dwStyle & MB_ICONMASK) == MB_USERICON)
        {
            NtUserSetWindowPos(GetDlgItem(hwnd, MSGBOX_IDICON), 0,
                               ctx->badge_rc.left, ctx->badge_rc.top, iwidth, iheight,
                               SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
        }

        NtUserSetWindowPos(GetDlgItem(hwnd, MSGBOX_IDTEXT), 0,
                           tleft, text_y, client_w - tleft - pad_x, theight + mui_scale(2, dpi),
                           SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);

        /* Right-align buttons in modern footer strip */
        bpos = client_w - pad_x - total_bw;
        if (bpos < pad_x) bpos = pad_x;
        {
            int def_idx = (int)((lpmb->dwStyle & MB_DEFMASK) >> 8);
            if (def_idx >= buttons) def_idx = 0;
            for (i = 0; i < buttons; i++)
            {
                hItem = GetDlgItem(hwnd, visible_ids[i]);
                if (i == def_idx)
                {
                    NtUserSetFocus(hItem);
                    SendMessageW(hItem, BM_SETSTYLE, BS_DEFPUSHBUTTON, TRUE);
                }
                NtUserSetWindowPos(hItem, 0, bpos, ctx->footer_top + footer_pad_v,
                                   visible_widths[i], bh,
                                   SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
                bpos += visible_widths[i] + bspace;
            }
        }
    }

    if (ctx->timeout_ms && ctx->timeout_ms != INFINITE)
        SetTimer(hwnd, MSGBOX_TIMER_ID, ctx->timeout_ms, NULL);

    HeapFree(GetProcessHeap(), 0, buffer);
}

static INT_PTR CALLBACK MSGBOX_DlgProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    struct msgbox_modern_ctx *ctx = (struct msgbox_modern_ctx *)GetPropA(hwnd, "WINE_MSGBOX_CTX");

    switch (message)
    {
    case WM_INITDIALOG:
    {
        ctx = (struct msgbox_modern_ctx *)lParam;
        SetPropA(hwnd, "WINE_MSGBOX_CTX", ctx);
        NtUserSetWindowContextHelpId(hwnd, ctx->params.dwContextHelpId);
        SetPropA(hwnd, "WINE_MSGBOX_HELPCALLBACK", ctx->params.lpfnMsgBoxCallback);
        MSGBOX_OnInit(hwnd, ctx);
        return FALSE;
    }

    case WM_ERASEBKGND:
    {
        HDC hdc = (HDC)wParam;
        RECT rc, top_rc, bot_rc;
        HPEN pen, oldp;
        if (!ctx) break;
        GetClientRect(hwnd, &rc);
        top_rc = rc;
        top_rc.bottom = min(rc.bottom, ctx->footer_top);
        bot_rc = rc;
        bot_rc.top = top_rc.bottom;

        FillRect(hdc, &top_rc, ctx->br_card);
        if (bot_rc.bottom > bot_rc.top)
        {
            FillRect(hdc, &bot_rc, ctx->br_footer);
            pen = CreatePen(PS_SOLID, 1, MUI_BORDER_SUBTLE);
            oldp = SelectObject(hdc, pen);
            MoveToEx(hdc, rc.left, bot_rc.top, NULL);
            LineTo(hdc, rc.right, bot_rc.top);
            SelectObject(hdc, oldp);
            DeleteObject(pen);
        }
        if (ctx->has_vector_badge)
            mui_draw_status_badge(hdc, &ctx->badge_rc, ctx->badge_kind);
        SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, 1);
        return TRUE;
    }

    case WM_CTLCOLORSTATIC:
        if (ctx)
        {
            HDC hdc = (HDC)wParam;
            SetTextColor(hdc, MUI_TEXT_PRIMARY);
            SetBkColor(hdc, MUI_SURFACE_CARD);
            SetBkMode(hdc, TRANSPARENT);
            return (INT_PTR)ctx->br_card;
        }
        break;

    case WM_CTLCOLORBTN:
        if (ctx)
        {
            HDC hdc = (HDC)wParam;
            SetBkColor(hdc, MUI_SURFACE_APP);
            return (INT_PTR)ctx->br_footer;
        }
        break;

    case WM_COPY:
        MSGBOX_CopyToClipboard(hwnd);
        return TRUE;

    case WM_TIMER:
        if (wParam == MSGBOX_TIMER_ID)
        {
            NtUserKillTimer(hwnd, MSGBOX_TIMER_ID);
            EndDialog(hwnd, MB_TIMEDOUT);
            return TRUE;
        }
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
        case IDABORT:
        case IDRETRY:
        case IDIGNORE:
        case IDYES:
        case IDNO:
        case IDTRYAGAIN:
        case IDCONTINUE:
            EndDialog(hwnd, LOWORD(wParam));
            return TRUE;
        case IDCANCEL:
            if (ctx && ctx->has_cancel_key)
            {
                EndDialog(hwnd, ctx->single_btn_id == IDOK ? IDOK : IDCANCEL);
                return TRUE;
            }
            break;
        case IDHELP:
        {
            HELPINFO hi;
            memset(&hi, 0, sizeof(hi));
            hi.cbSize = sizeof(hi);
            hi.iContextType = HELPINFO_WINDOW;
            hi.iCtrlId = IDHELP;
            hi.hItemHandle = GetDlgItem(hwnd, IDHELP);
            hi.dwContextId = NtUserGetWindowContextHelpId(hwnd);
            SendMessageW(hwnd, WM_HELP, 0, (LPARAM)&hi);
            return TRUE;
        }
        }
        break;

    case WM_HELP:
    {
        MSGBOXCALLBACK callback = (MSGBOXCALLBACK)GetPropA(hwnd, "WINE_MSGBOX_HELPCALLBACK");
        HELPINFO hi;

        memcpy(&hi, (void *)lParam, sizeof(hi));
        hi.dwContextId = NtUserGetWindowContextHelpId(hwnd);

        if (callback)
            callback(&hi);
        else
            SendMessageW(GetWindow(hwnd, GW_OWNER), WM_HELP, 0, (LPARAM)&hi);
        return TRUE;
    }

    case WM_DESTROY:
        if (ctx)
        {
            if (ctx->timeout_ms && ctx->timeout_ms != INFINITE)
                NtUserKillTimer(hwnd, MSGBOX_TIMER_ID);
            if (ctx->font_body) DeleteObject(ctx->font_body);
            if (ctx->br_card) DeleteObject(ctx->br_card);
            if (ctx->br_footer) DeleteObject(ctx->br_footer);
            RemovePropA(hwnd, "WINE_MSGBOX_CTX");
        }
        RemovePropA(hwnd, "WINE_MSGBOX_HELPCALLBACK");
        break;

    default:
        break;
    }
    return 0;
}

static INT MSGBOX_ShowIndirectTimeoutW(const MSGBOXPARAMSW *msgbox, DWORD timeout_ms)
{
    LPVOID tmplate;
    HRSRC hRes;
    int ret;
    UINT i;
    struct ThreadWindows threadWindows;
    struct msgbox_modern_ctx ctx;

    if (!(hRes = FindResourceExW(user32_module, (LPWSTR)RT_DIALOG, L"MSGBOX", msgbox->dwLanguageId)))
    {
        if (!msgbox->dwLanguageId ||
            !(hRes = FindResourceExW(user32_module, (LPWSTR)RT_DIALOG, L"MSGBOX", LANG_NEUTRAL)))
            return 0;
    }
    if (!(tmplate = LoadResource(user32_module, hRes)))
        return 0;

    memset(&ctx, 0, sizeof(ctx));
    ctx.params = *msgbox;
    ctx.timeout_ms = timeout_ms;

    if ((msgbox->dwStyle & MB_TASKMODAL) && (msgbox->hwndOwner == NULL))
    {
        threadWindows.numHandles = 0;
        threadWindows.numAllocs = 10;
        threadWindows.handles = HeapAlloc(GetProcessHeap(), 0, 10 * sizeof(HWND));
        EnumThreadWindows(GetCurrentThreadId(), MSGBOX_EnumProc, (LPARAM)&threadWindows);
    }

    NtUserModifyUserStartupInfoFlags(STARTF_USESHOWWINDOW, 0);
    ret = DialogBoxIndirectParamW(msgbox->hInstance, tmplate,
                                  msgbox->hwndOwner, MSGBOX_DlgProc, (LPARAM)&ctx);

    if ((msgbox->dwStyle & MB_TASKMODAL) && (msgbox->hwndOwner == NULL))
    {
        for (i = 0; i < threadWindows.numHandles; i++)
            NtUserEnableWindow(threadWindows.handles[i], TRUE);
        HeapFree(GetProcessHeap(), 0, threadWindows.handles);
    }
    return ret;
}

/**************************************************************************
 *		MessageBoxA (USER32.@)
 */
INT WINAPI MessageBoxA(HWND hWnd, LPCSTR text, LPCSTR title, UINT type)
{
    return MessageBoxExA(hWnd, text, title, type, LANG_NEUTRAL);
}

/**************************************************************************
 *		MessageBoxW (USER32.@)
 */
INT WINAPI MessageBoxW(HWND hwnd, LPCWSTR text, LPCWSTR title, UINT type)
{
    return MessageBoxExW(hwnd, text, title, type, LANG_NEUTRAL);
}

/**************************************************************************
 *		MessageBoxExA (USER32.@)
 */
INT WINAPI MessageBoxExA(HWND hWnd, LPCSTR text, LPCSTR title, UINT type, WORD langid)
{
    MSGBOXPARAMSA msgbox;

    msgbox.cbSize = sizeof(msgbox);
    msgbox.hwndOwner = hWnd;
    msgbox.hInstance = 0;
    msgbox.lpszText = text;
    msgbox.lpszCaption = title;
    msgbox.dwStyle = type;
    msgbox.lpszIcon = NULL;
    msgbox.dwContextHelpId = 0;
    msgbox.lpfnMsgBoxCallback = NULL;
    msgbox.dwLanguageId = langid;

    return MessageBoxIndirectA(&msgbox);
}

/**************************************************************************
 *		MessageBoxExW (USER32.@)
 */
INT WINAPI MessageBoxExW(HWND hWnd, LPCWSTR text, LPCWSTR title, UINT type, WORD langid)
{
    MSGBOXPARAMSW msgbox;

    msgbox.cbSize = sizeof(msgbox);
    msgbox.hwndOwner = hWnd;
    msgbox.hInstance = 0;
    msgbox.lpszText = text;
    msgbox.lpszCaption = title;
    msgbox.dwStyle = type;
    msgbox.lpszIcon = NULL;
    msgbox.dwContextHelpId = 0;
    msgbox.lpfnMsgBoxCallback = NULL;
    msgbox.dwLanguageId = langid;

    return MessageBoxIndirectW(&msgbox);
}

/**************************************************************************
 *      MessageBoxTimeoutA (USER32.@)
 */
INT WINAPI MessageBoxTimeoutA(HWND hWnd, LPCSTR text, LPCSTR title,
                              UINT type, WORD langid, DWORD timeout)
{
    UNICODE_STRING textW, captionW;
    MSGBOXPARAMSW msgboxW;
    INT ret;

    if (IS_INTRESOURCE(text)) textW.Buffer = (LPWSTR)text;
    else RtlCreateUnicodeStringFromAsciiz(&textW, text);
    if (IS_INTRESOURCE(title)) captionW.Buffer = (LPWSTR)title;
    else RtlCreateUnicodeStringFromAsciiz(&captionW, title);

    memset(&msgboxW, 0, sizeof(msgboxW));
    msgboxW.cbSize = sizeof(msgboxW);
    msgboxW.hwndOwner = hWnd;
    msgboxW.lpszText = textW.Buffer;
    msgboxW.lpszCaption = captionW.Buffer;
    msgboxW.dwStyle = type;
    msgboxW.dwLanguageId = langid;

    ret = MSGBOX_ShowIndirectTimeoutW(&msgboxW, timeout);

    if (!IS_INTRESOURCE(textW.Buffer)) RtlFreeUnicodeString(&textW);
    if (!IS_INTRESOURCE(captionW.Buffer)) RtlFreeUnicodeString(&captionW);
    return ret;
}

/**************************************************************************
 *      MessageBoxTimeoutW (USER32.@)
 */
INT WINAPI MessageBoxTimeoutW(HWND hWnd, LPCWSTR text, LPCWSTR title,
                              UINT type, WORD langid, DWORD timeout)
{
    MSGBOXPARAMSW msgbox;

    memset(&msgbox, 0, sizeof(msgbox));
    msgbox.cbSize = sizeof(msgbox);
    msgbox.hwndOwner = hWnd;
    msgbox.lpszText = text;
    msgbox.lpszCaption = title;
    msgbox.dwStyle = type;
    msgbox.dwLanguageId = langid;

    return MSGBOX_ShowIndirectTimeoutW(&msgbox, timeout);
}

/**************************************************************************
 *		MessageBoxIndirectA (USER32.@)
 */
INT WINAPI MessageBoxIndirectA(LPMSGBOXPARAMSA msgbox)
{
    MSGBOXPARAMSW msgboxW;
    UNICODE_STRING textW, captionW, iconW;
    int ret;

    if (IS_INTRESOURCE(msgbox->lpszText))
        textW.Buffer = (LPWSTR)msgbox->lpszText;
    else
        RtlCreateUnicodeStringFromAsciiz(&textW, msgbox->lpszText);
    if (IS_INTRESOURCE(msgbox->lpszCaption))
        captionW.Buffer = (LPWSTR)msgbox->lpszCaption;
    else
        RtlCreateUnicodeStringFromAsciiz(&captionW, msgbox->lpszCaption);

    if (msgbox->dwStyle & MB_USERICON)
    {
        if (IS_INTRESOURCE(msgbox->lpszIcon))
            iconW.Buffer = (LPWSTR)msgbox->lpszIcon;
        else
            RtlCreateUnicodeStringFromAsciiz(&iconW, msgbox->lpszIcon);
    }
    else
        iconW.Buffer = NULL;

    msgboxW.cbSize = sizeof(msgboxW);
    msgboxW.hwndOwner = msgbox->hwndOwner;
    msgboxW.hInstance = msgbox->hInstance;
    msgboxW.lpszText = textW.Buffer;
    msgboxW.lpszCaption = captionW.Buffer;
    msgboxW.dwStyle = msgbox->dwStyle;
    msgboxW.lpszIcon = iconW.Buffer;
    msgboxW.dwContextHelpId = msgbox->dwContextHelpId;
    msgboxW.lpfnMsgBoxCallback = msgbox->lpfnMsgBoxCallback;
    msgboxW.dwLanguageId = msgbox->dwLanguageId;

    ret = MessageBoxIndirectW(&msgboxW);

    if (!IS_INTRESOURCE(textW.Buffer)) RtlFreeUnicodeString(&textW);
    if (!IS_INTRESOURCE(captionW.Buffer)) RtlFreeUnicodeString(&captionW);
    if (!IS_INTRESOURCE(iconW.Buffer)) RtlFreeUnicodeString(&iconW);
    return ret;
}

/**************************************************************************
 *		MessageBoxIndirectW (USER32.@)
 */
INT WINAPI MessageBoxIndirectW(LPMSGBOXPARAMSW msgbox)
{
    return MSGBOX_ShowIndirectTimeoutW(msgbox, 0);
}
