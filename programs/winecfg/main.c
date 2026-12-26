/*
 * WineCfg Dual-Style Desktop Configuration Window
 * - Windows 10 Classic Mode: Single-Row Top-Tab PropertySheet Dialog
 * - GNOME Adwaita Mode: Clean GtkStackSidebar Preferences Window
 *
 * Copyright 2002 Jaco Greeff
 * Copyright 2003 Dimitrie O. Paun
 * Copyright 2003 Mike Hearn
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
 *
 */

#define WIN32_LEAN_AND_MEAN

#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <commctrl.h>
#include <objbase.h>
#include <wine/debug.h>
#include <wine/modern_ui.h>

#define MUI_X_LP(lp) ((int)(short)LOWORD(lp))
#define MUI_Y_LP(lp) ((int)(short)HIWORD(lp))

#include "resource.h"
#include "winecfg.h"

WINE_DEFAULT_DEBUG_CHANNEL(winecfg);

#define NUM_SETTINGS_PAGES 7
#define MAX_PAGE_GROUPS    8

struct page_spec
{
    UINT dlg_id;
    UINT title_id;
    DLGPROC dlg_proc;
};

static const struct page_spec g_page_specs[NUM_SETTINGS_PAGES] =
{
    { IDD_APPCFG,              IDS_TAB_APPLICATIONS,        AppDlgProc },
    { IDD_GRAPHCFG,            IDS_TAB_GRAPHICS,            GraphDlgProc },
    { IDD_DESKTOP_INTEGRATION, IDS_TAB_DESKTOP_INTEGRATION, ThemeDlgProc },
    { IDD_DLLCFG,              IDS_TAB_DLLS,                LibrariesDlgProc },
    { IDD_DRIVECFG,            IDS_TAB_DRIVES,              DriveDlgProc },
    { IDD_AUDIOCFG,            IDS_TAB_AUDIO,               AudioDlgProc },
    { IDD_ABOUTCFG,            IDS_TAB_ABOUT,               AboutDlgProc },
};

struct group_section
{
    RECT rc;
    RECT box_rc; /* inner white box in GNOME mode */
    WCHAR title[128];
};

struct page_modern_ctx
{
    struct settings_shell *shell;
    int group_count;
    struct group_section groups[MAX_PAGE_GROUPS];
};

struct settings_shell
{
    HINSTANCE hInst;
    HWND hwnd;
    HWND pages[NUM_SETTINGS_PAGES];
    struct page_modern_ctx page_ctx[NUM_SETTINGS_PAGES];
    WCHAR *titles[NUM_SETTINGS_PAGES];
    RECT nav_rects[NUM_SETTINGS_PAGES];
    HWND btn_ok;
    HWND btn_cancel;
    HWND btn_apply;
    int active_idx;
    int hover_idx;
    BOOL tracking_mouse;
    BOOL dirty;
    BOOL done;
    BOOL gnome_mode;
    INT_PTR modal_result;
    UINT def_id;
    int dpi;

    /* Layout metrics (client coordinates) */
    int client_w;
    int client_h;
    int page_w;
    int page_h;
    int sidebar_w;
    int footer_h;
    RECT pane_rect;
    RECT page_rect;

    /* Shared GDI resources */
    HFONT font_nav;
    HFONT font_nav_active;
    HFONT font_group_title;
    HFONT font_body;
    HBRUSH br_app;
    HBRUSH br_sidebar;
    HBRUSH br_card;
    HBRUSH br_footer;
};

static BOOL ctrl_inside_gnome_box(HWND page, HWND ctrl, const struct page_modern_ctx *pctx)
{
    RECT r;
    POINT pt;
    int i;
    if (!pctx || pctx->group_count <= 0) return FALSE;
    GetWindowRect(ctrl, &r);
    MapWindowPoints(0, page, (POINT *)&r, 2);
    pt.x = (r.left + r.right) / 2;
    pt.y = (r.top + r.bottom) / 2;
    for (i = 0; i < pctx->group_count; i++)
        if (PtInRect(&pctx->groups[i].box_rc, pt)) return TRUE;
    return FALSE;
}

static LRESULT CALLBACK PageSubclassProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam,
                                         UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
{
    struct page_modern_ctx *pctx = (struct page_modern_ctx *)dwRefData;
    struct settings_shell *shell = pctx ? pctx->shell : NULL;

    (void)uIdSubclass;

    switch (uMsg)
    {
    case WM_ERASEBKGND:
        if (shell)
        {
            HDC hdc = (HDC)wParam;
            RECT rc;
            int i, dpi = shell->dpi;
            HFONT old_font;

            GetClientRect(hDlg, &rc);
            /* Win10 tab page interior is #FFFFFF; GNOME preference canvas is #FAFAFA */
            FillRect(hdc, &rc, shell->gnome_mode ? shell->br_app : shell->br_card);

            SetBkMode(hdc, TRANSPARENT);

            if (shell->gnome_mode)
            {
                /* GNOME Adwaita: compact semibold section title above flat #FFFFFF 6px-rounded group box */
                old_font = SelectObject(hdc, shell->font_group_title);
                for (i = 0; i < pctx->group_count; i++)
                {
                    RECT box_rc = pctx->groups[i].box_rc;
                    mui_draw_round_rect(hdc, &box_rc, (float)mui_scale(6, dpi),
                                        MUI_SURFACE_CARD, MUI_SURFACE_CARD, 1.0f,
                                        MUI_BORDER_SUBTLE, 1.0f, 1.0f);
                    if (pctx->groups[i].title[0])
                    {
                        RECT hdr_rc = { pctx->groups[i].rc.left + mui_scale(2, dpi),
                                        pctx->groups[i].rc.top,
                                        pctx->groups[i].rc.right,
                                        box_rc.top - mui_scale(2, dpi) };
                        SetTextColor(hdc, MUI_TEXT_PRIMARY);
                        DrawTextW(hdc, pctx->groups[i].title, -1, &hdr_rc,
                                  DT_LEFT | DT_SINGLELINE | DT_BOTTOM | DT_NOPREFIX | DT_END_ELLIPSIS);
                    }
                }
                SelectObject(hdc, old_font);
            }
            else
            {
                /* Authentic Windows 10 GroupBox: sharp 1px wireframe with inline title breaking top wire */
                HPEN pen = CreatePen(PS_SOLID, 1, MUI_BORDER_SUBTLE);
                HPEN old_pen = SelectObject(hdc, pen);
                old_font = SelectObject(hdc, shell->font_body);
                for (i = 0; i < pctx->group_count; i++)
                {
                    RECT grp = pctx->groups[i].rc;
                    int wire_y = grp.top + mui_scale(8, dpi);
                    RECT wire = { grp.left, wire_y, grp.right, grp.bottom };
                    MoveToEx(hdc, wire.left, wire.top, NULL);
                    LineTo(hdc, wire.right - 1, wire.top);
                    LineTo(hdc, wire.right - 1, wire.bottom - 1);
                    LineTo(hdc, wire.left, wire.bottom - 1);
                    LineTo(hdc, wire.left, wire.top);

                    if (pctx->groups[i].title[0])
                    {
                        RECT calc = { 0, 0, 0, 0 }, lbl;
                        int tw;
                        DrawTextW(hdc, pctx->groups[i].title, -1, &calc, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX | DT_CALCRECT);
                        tw = min((int)(grp.right - grp.left - mui_scale(20, dpi)), (int)(calc.right - calc.left));
                        SetRect(&lbl, grp.left + mui_scale(8, dpi), grp.top,
                                grp.left + mui_scale(8, dpi) + tw + mui_scale(8, dpi),
                                grp.top + mui_scale(17, dpi));
                        FillRect(hdc, &lbl, shell->br_card);
                        InflateRect(&lbl, -mui_scale(4, dpi), 0);
                        SetTextColor(hdc, MUI_TEXT_PRIMARY);
                        DrawTextW(hdc, pctx->groups[i].title, -1, &lbl,
                                  DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
                    }
                }
                SelectObject(hdc, old_font);
                SelectObject(hdc, old_pen);
                DeleteObject(pen);
            }
            return 1;
        }
        break;

    case WM_CTLCOLORSTATIC:
        if (shell)
        {
            HDC hdc = (HDC)wParam;
            HWND ctrl = (HWND)lParam;
            BOOL on_card = !shell->gnome_mode || ctrl_inside_gnome_box(hDlg, ctrl, pctx);
            int id = GetDlgCtrlID(ctrl);
            SetBkMode(hdc, TRANSPARENT);
            if (!IsWindowEnabled(ctrl))
                SetTextColor(hdc, MUI_TEXT_DISABLED);
            else if (id == IDC_ABT_LICENSE_TEXT || id == IDC_RES_FONT_PREVIEW)
                SetTextColor(hdc, MUI_TEXT_SECONDARY);
            else
                SetTextColor(hdc, MUI_TEXT_PRIMARY);
            SetBkColor(hdc, on_card ? MUI_SURFACE_CARD : MUI_SURFACE_APP);
            return (LRESULT)(on_card ? shell->br_card : shell->br_app);
        }
        break;

    case WM_CTLCOLORBTN:
        if (shell)
        {
            HDC hdc = (HDC)wParam;
            HWND ctrl = (HWND)lParam;
            BOOL on_card = !shell->gnome_mode || ctrl_inside_gnome_box(hDlg, ctrl, pctx);
            SetBkColor(hdc, on_card ? MUI_SURFACE_CARD : MUI_SURFACE_APP);
            return (LRESULT)(on_card ? shell->br_card : shell->br_app);
        }
        break;

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        if (shell)
        {
            HDC hdc = (HDC)wParam;
            HWND ctrl = (HWND)lParam;
            SetTextColor(hdc, IsWindowEnabled(ctrl) ? MUI_TEXT_PRIMARY : MUI_TEXT_DISABLED);
            SetBkColor(hdc, MUI_SURFACE_CARD);
            return (LRESULT)shell->br_card;
        }
        break;

    case WM_NCDESTROY:
        RemoveWindowSubclass(hDlg, PageSubclassProc, uIdSubclass);
        break;
    }

    return DefSubclassProc(hDlg, uMsg, wParam, lParam);
}

static void prepare_page_controls(struct settings_shell *shell, int idx, HWND hPage)
{
    struct page_modern_ctx *pctx = &shell->page_ctx[idx];
    RECT orig_rc;
    int orig_w, orig_h, dst_w, dst_h;
    HWND child;
    HWND children[96];
    RECT child_rects[96];
    int n_children = 0, i;

    pctx->shell = shell;
    pctx->group_count = 0;

    GetClientRect(hPage, &orig_rc);
    orig_w = max(1, (int)(orig_rc.right - orig_rc.left));
    orig_h = max(1, (int)(orig_rc.bottom - orig_rc.top));
    dst_w  = shell->page_w;
    dst_h  = shell->page_h;

    for (child = GetWindow(hPage, GW_CHILD); child && n_children < (int)ARRAY_SIZE(children);
         child = GetWindow(child, GW_HWNDNEXT))
    {
        RECT r;
        GetWindowRect(child, &r);
        MapWindowPoints(0, hPage, (POINT *)&r, 2);
        children[n_children] = child;
        child_rects[n_children] = r;
        n_children++;
    }

    SetWindowPos(hPage, 0, shell->page_rect.left, shell->page_rect.top, dst_w, dst_h,
                 SWP_NOZORDER | SWP_NOACTIVATE);

    for (i = 0; i < n_children; i++)
    {
        WCHAR cls[64] = {0};
        RECT sr;
        int sw, sh;
        LONG style;

        child = children[i];
        sr.left   = MulDiv(child_rects[i].left,   dst_w, orig_w);
        sr.top    = MulDiv(child_rects[i].top,    dst_h, orig_h);
        sr.right  = MulDiv(child_rects[i].right,  dst_w, orig_w);
        sr.bottom = MulDiv(child_rects[i].bottom, dst_h, orig_h);
        sw = max(1, (int)(sr.right - sr.left));
        sh = max(1, (int)(sr.bottom - sr.top));

        GetClassNameW(child, cls, ARRAY_SIZE(cls));
        style = GetWindowLongW(child, GWL_STYLE);

        if (!wcsicmp(cls, L"Button") && (style & BS_TYPEMASK) == BS_GROUPBOX)
        {
            if (pctx->group_count < MAX_PAGE_GROUPS)
            {
                struct group_section *gs = &pctx->groups[pctx->group_count++];
                gs->rc = sr;
                GetWindowTextW(child, gs->title, ARRAY_SIZE(gs->title));
                gs->box_rc = sr;
                gs->box_rc.top += gs->title[0] ? mui_scale(17, shell->dpi) : mui_scale(4, shell->dpi);
            }
            ShowWindow(child, SW_HIDE);
            continue;
        }

        if (GetDlgCtrlID(child) != IDC_ABT_TITLE_TEXT && GetDlgCtrlID(child) != IDC_RES_FONT_PREVIEW)
            SendMessageW(child, WM_SETFONT, (WPARAM)shell->font_body, FALSE);

        if (!wcsicmp(cls, L"ComboBox"))
        {
            SendMessageW(child, CB_SETITEMHEIGHT, (WPARAM)-1, mui_scale(18, shell->dpi));
            SendMessageW(child, CB_SETITEMHEIGHT, 0, mui_scale(18, shell->dpi));
            SetWindowPos(child, 0, sr.left, sr.top, sw, sh + mui_scale(160, shell->dpi),
                         SWP_NOZORDER | SWP_NOACTIVATE);
        }
        else
        {
            SetWindowPos(child, 0, sr.left, sr.top, sw, sh, SWP_NOZORDER | SWP_NOACTIVATE);
        }

        if (!wcsicmp(cls, L"SysListView32"))
        {
            RECT lv_rc;
            HWND hdr;
            int col_cnt;
            SendMessageW(child, LVM_SETEXTENDEDLISTVIEWSTYLE,
                         LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER,
                         LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
            GetClientRect(child, &lv_rc);
            hdr = (HWND)SendMessageW(child, LVM_GETHEADER, 0, 0);
            col_cnt = hdr ? (int)SendMessageW(hdr, HDM_GETITEMCOUNT, 0, 0) : 0;
            if (GetDlgCtrlID(child) == IDC_APP_LISTVIEW || col_cnt == 1)
            {
                SendMessageW(child, LVM_SETCOLUMNWIDTH, 0,
                             max(120, (int)(lv_rc.right - lv_rc.left - mui_scale(6, shell->dpi))));
            }
            else if (col_cnt >= 2)
            {
                int used = 0, c;
                for (c = 0; c < col_cnt - 1; c++)
                    used += (int)SendMessageW(child, LVM_GETCOLUMNWIDTH, c, 0);
                SendMessageW(child, LVM_SETCOLUMNWIDTH, col_cnt - 1,
                             max(80, (int)(lv_rc.right - lv_rc.left - used - mui_scale(6, shell->dpi))));
            }
        }
    }

    SetWindowSubclass(hPage, PageSubclassProc, 1, (DWORD_PTR)pctx);
}

static void shell_refresh_gdi_resources(struct settings_shell *shell)
{
    if (shell->font_nav)         DeleteObject(shell->font_nav);
    if (shell->font_nav_active)  DeleteObject(shell->font_nav_active);
    if (shell->font_group_title) DeleteObject(shell->font_group_title);
    if (shell->font_body)        DeleteObject(shell->font_body);
    if (shell->br_app)           DeleteObject(shell->br_app);
    if (shell->br_sidebar)       DeleteObject(shell->br_sidebar);
    if (shell->br_card)          DeleteObject(shell->br_card);
    if (shell->br_footer)        DeleteObject(shell->br_footer);

    shell->gnome_mode       = mui_is_gnome_style();
    shell->font_nav         = mui_create_font(shell->dpi, 90, FW_NORMAL);
    shell->font_nav_active  = mui_create_font(shell->dpi, 90, shell->gnome_mode ? 600 : FW_NORMAL);
    shell->font_group_title = mui_create_font(shell->dpi, 95, 600);
    shell->font_body        = mui_create_font(shell->dpi, 90, FW_NORMAL);

    shell->br_app     = CreateSolidBrush(MUI_SURFACE_APP);
    shell->br_sidebar = CreateSolidBrush(MUI_SURFACE_SIDEBAR);
    shell->br_card    = CreateSolidBrush(MUI_SURFACE_CARD);
    shell->br_footer  = CreateSolidBrush(shell->gnome_mode ? MUI_SURFACE_SIDEBAR : MUI_SURFACE_APP);
}

static void shell_compute_layout(struct settings_shell *shell)
{
    int dpi = shell->dpi;
    int i;

    shell->page_w = mui_scale(544, dpi);
    shell->page_h = mui_scale(400, dpi);

    if (shell->gnome_mode)
    {
        /* GNOME Adwaita GtkStackSidebar Preferences Layout */
        int item_h = mui_scale(32, dpi);
        int gap    = mui_scale(3,  dpi);
        int pad_x  = mui_scale(6,  dpi);
        int top_y  = mui_scale(10, dpi);

        shell->sidebar_w = mui_scale(156, dpi);
        shell->footer_h  = mui_scale(44,  dpi);
        shell->client_w  = shell->sidebar_w + mui_scale(20, dpi) + shell->page_w;
        shell->client_h  = mui_scale(14, dpi) + shell->page_h + shell->footer_h;

        SetRect(&shell->page_rect,
                shell->sidebar_w + mui_scale(10, dpi),
                mui_scale(8, dpi),
                shell->sidebar_w + mui_scale(10, dpi) + shell->page_w,
                mui_scale(8, dpi) + shell->page_h);
        shell->pane_rect = shell->page_rect;

        for (i = 0; i < NUM_SETTINGS_PAGES; i++)
        {
            SetRect(&shell->nav_rects[i],
                    pad_x,
                    top_y + i * (item_h + gap),
                    shell->sidebar_w - pad_x - 1,
                    top_y + i * (item_h + gap) + item_h);
        }
    }
    else
    {
        /* Authentic Windows 10 Single-Row Top-Tab PropertySheet Layout */
        int margin_x = mui_scale(10, dpi);
        int tab_top  = mui_scale(10, dpi);
        int tab_h    = mui_scale(24, dpi);
        int pane_pad = mui_scale(4,  dpi);
        HDC hdc      = GetDC(NULL);
        HFONT oldf   = hdc ? SelectObject(hdc, shell->font_nav) : NULL;
        int cur_x    = margin_x;

        shell->sidebar_w = 0;
        shell->footer_h  = mui_scale(40, dpi);
        shell->client_w  = margin_x * 2 + pane_pad * 2 + shell->page_w;
        shell->client_h  = tab_top + tab_h + pane_pad * 2 + shell->page_h + shell->footer_h;

        SetRect(&shell->pane_rect,
                margin_x,
                tab_top + tab_h,
                shell->client_w - margin_x,
                tab_top + tab_h + pane_pad * 2 + shell->page_h);
        SetRect(&shell->page_rect,
                shell->pane_rect.left + pane_pad,
                shell->pane_rect.top + pane_pad,
                shell->pane_rect.left + pane_pad + shell->page_w,
                shell->pane_rect.top + pane_pad + shell->page_h);

        for (i = 0; i < NUM_SETTINGS_PAGES; i++)
        {
            RECT calc = { 0, 0, 0, 0 };
            int tw = mui_scale(64, dpi);
            if (hdc && shell->titles[i])
            {
                DrawTextW(hdc, shell->titles[i], -1, &calc, DT_LEFT | DT_SINGLELINE | DT_NOPREFIX | DT_CALCRECT);
                tw = max(mui_scale(54, dpi), (int)(calc.right - calc.left) + mui_scale(20, dpi));
            }
            SetRect(&shell->nav_rects[i], cur_x, tab_top + mui_scale(2, dpi), cur_x + tw, tab_top + tab_h);
            cur_x += tw;
        }
        if (hdc)
        {
            if (oldf) SelectObject(hdc, oldf);
            ReleaseDC(NULL, hdc);
        }
    }
}

static void shell_position_footer_buttons(struct settings_shell *shell)
{
    int dpi     = shell->dpi;
    int btn_w   = mui_scale(shell->gnome_mode ? 82 : 76, dpi);
    int btn_h   = mui_scale(shell->gnome_mode ? 28 : 24, dpi);
    int btn_gap = mui_scale(shell->gnome_mode ? 8  : 6,  dpi);
    int right_x = shell->gnome_mode ? (shell->client_w - mui_scale(12, dpi)) : shell->pane_rect.right;
    int y       = shell->client_h - shell->footer_h + (shell->footer_h - btn_h) / 2;

    if (shell->btn_apply)
        SetWindowPos(shell->btn_apply, 0, right_x - btn_w, y, btn_w, btn_h, SWP_NOZORDER | SWP_NOACTIVATE);
    if (shell->btn_cancel)
        SetWindowPos(shell->btn_cancel, 0, right_x - btn_w * 2 - btn_gap, y, btn_w, btn_h, SWP_NOZORDER | SWP_NOACTIVATE);
    if (shell->btn_ok)
        SetWindowPos(shell->btn_ok, 0, right_x - btn_w * 3 - btn_gap * 2, y, btn_w, btn_h, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void shell_apply_live_restyle(struct settings_shell *shell)
{
    DWORD style = (DWORD)GetWindowLongW(shell->hwnd, GWL_STYLE);
    RECT win_rc, cur_win;
    int i, win_w, win_h, nx, ny;

    mui_invalidate_style_cache();
    shell_refresh_gdi_resources(shell);
    shell_compute_layout(shell);

    SetRect(&win_rc, 0, 0, shell->client_w, shell->client_h);
    AdjustWindowRect(&win_rc, style, FALSE);
    win_w = win_rc.right - win_rc.left;
    win_h = win_rc.bottom - win_rc.top;

    GetWindowRect(shell->hwnd, &cur_win);
    nx = cur_win.left + ((cur_win.right - cur_win.left) - win_w) / 2;
    ny = cur_win.top  + ((cur_win.bottom - cur_win.top) - win_h) / 2;

    SetWindowPos(shell->hwnd, 0, nx, ny, win_w, win_h,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);

    if (shell->btn_ok)     SendMessageW(shell->btn_ok,     WM_SETFONT, (WPARAM)shell->font_body, FALSE);
    if (shell->btn_cancel) SendMessageW(shell->btn_cancel, WM_SETFONT, (WPARAM)shell->font_body, FALSE);
    if (shell->btn_apply)  SendMessageW(shell->btn_apply,  WM_SETFONT, (WPARAM)shell->font_body, FALSE);
    shell_position_footer_buttons(shell);

    for (i = 0; i < NUM_SETTINGS_PAGES; i++)
    {
        if (shell->pages[i])
        {
            HWND child;
            SetWindowPos(shell->pages[i], 0, shell->page_rect.left, shell->page_rect.top,
                         shell->page_w, shell->page_h, SWP_NOZORDER | SWP_NOACTIVATE);
            for (child = GetWindow(shell->pages[i], GW_CHILD); child; child = GetWindow(child, GW_HWNDNEXT))
            {
                WCHAR cls[32] = {0};
                if (GetDlgCtrlID(child) != IDC_ABT_TITLE_TEXT && GetDlgCtrlID(child) != IDC_RES_FONT_PREVIEW)
                    SendMessageW(child, WM_SETFONT, (WPARAM)shell->font_body, FALSE);
                SendMessageW(child, WM_THEMECHANGED, 0, 0);
                GetClassNameW(child, cls, ARRAY_SIZE(cls));
                if (!wcsicmp(cls, L"SysListView32"))
                {
                    HWND hdr = (HWND)SendMessageW(child, LVM_GETHEADER, 0, 0);
                    if (hdr) SendMessageW(hdr, WM_THEMECHANGED, 0, 0);
                }
            }
            RedrawWindow(shell->pages[i], NULL, NULL, RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN);
        }
    }

    RedrawWindow(shell->hwnd, NULL, NULL, RDW_FRAME | RDW_ERASE | RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

static LRESULT send_psn_notify(HWND shell_hwnd, HWND page_hwnd, UINT code, LPARAM lp)
{
    PSHNOTIFY pshn;
    memset(&pshn, 0, sizeof(pshn));
    pshn.hdr.hwndFrom = shell_hwnd;
    pshn.hdr.idFrom   = 0;
    pshn.hdr.code     = code;
    pshn.lParam       = lp;
    SetWindowLongPtrW(page_hwnd, DWLP_MSGRESULT, 0);
    SendMessageW(page_hwnd, WM_NOTIFY, 0, (LPARAM)&pshn);
    return GetWindowLongPtrW(page_hwnd, DWLP_MSGRESULT);
}

static void shell_select_page(struct settings_shell *shell, int new_idx)
{
    HWND old_page, new_page;

    if (new_idx < 0 || new_idx >= NUM_SETTINGS_PAGES) return;
    if (new_idx == shell->active_idx && shell->pages[new_idx]) return;

    old_page = (shell->active_idx >= 0) ? shell->pages[shell->active_idx] : NULL;
    if (old_page)
    {
        if (send_psn_notify(shell->hwnd, old_page, PSN_KILLACTIVE, 0))
            return;
    }

    if (!shell->pages[new_idx])
    {
        BOOL was_dirty = shell->dirty;
        HWND hPage = CreateDialogParamW(shell->hInst,
                                        MAKEINTRESOURCEW(g_page_specs[new_idx].dlg_id),
                                        shell->hwnd,
                                        g_page_specs[new_idx].dlg_proc, 0);
        if (!hPage) return;
        shell->pages[new_idx] = hPage;
        prepare_page_controls(shell, new_idx, hPage);
        if (was_dirty && !shell->dirty)
        {
            shell->dirty = TRUE;
            EnableWindow(shell->btn_apply, TRUE);
        }
    }

    new_page = shell->pages[new_idx];
    shell->active_idx = new_idx;
    send_psn_notify(shell->hwnd, new_page, PSN_SETACTIVE, 0);

    ShowWindow(new_page, SW_SHOW);
    if (old_page && old_page != new_page)
        ShowWindow(old_page, SW_HIDE);

    {
        HWND first_tab = GetNextDlgTabItem(new_page, NULL, FALSE);
        if (first_tab) SetFocus(first_tab);
    }

    InvalidateRect(shell->hwnd, NULL, FALSE);
}

static BOOL shell_apply_all(struct settings_shell *shell, BOOL is_ok)
{
    int i;
    if (shell->active_idx >= 0 && shell->pages[shell->active_idx])
    {
        if (send_psn_notify(shell->hwnd, shell->pages[shell->active_idx], PSN_KILLACTIVE, 0))
            return FALSE;
    }
    for (i = 0; i < NUM_SETTINGS_PAGES; i++)
    {
        if (shell->pages[i])
            send_psn_notify(shell->hwnd, shell->pages[i], PSN_APPLY, is_ok);
    }
    apply();
    shell->dirty = FALSE;
    if (GetFocus() == shell->btn_apply && shell->btn_ok)
        SetFocus(shell->btn_ok);
    EnableWindow(shell->btn_apply, FALSE);
    return TRUE;
}

static int shell_hit_test_nav(const struct settings_shell *shell, int x, int y)
{
    POINT pt = { x, y };
    int i;
    for (i = 0; i < NUM_SETTINGS_PAGES; i++)
    {
        RECT r = shell->nav_rects[i];
        if (!shell->gnome_mode && i == shell->active_idx)
            r.top -= mui_scale(2, shell->dpi);
        if (PtInRect(&r, pt)) return i;
    }
    return -1;
}

static void shell_paint(struct settings_shell *shell, HDC target_dc)
{
    RECT client;
    HDC hdc;
    HBITMAP mem_bmp, old_bmp;
    HPEN pen, old_pen;
    HFONT old_font;
    int w, h, dpi = shell->dpi, i;

    GetClientRect(shell->hwnd, &client);
    w = client.right - client.left;
    h = client.bottom - client.top;
    if (w <= 0 || h <= 0) return;

    hdc = CreateCompatibleDC(target_dc);
    mem_bmp = CreateCompatibleBitmap(target_dc, w, h);
    old_bmp = SelectObject(hdc, mem_bmp);
    SetBkMode(hdc, TRANSPARENT);

    if (shell->gnome_mode)
    {
        /* GNOME Adwaita GtkStackSidebar Preferences Shell (no web badges, no logo tiles) */
        RECT side_rc = { 0, 0, shell->sidebar_w, h };
        RECT main_rc = { shell->sidebar_w, 0, w, h - shell->footer_h };
        RECT foot_rc = { shell->sidebar_w, h - shell->footer_h, w, h };

        FillRect(hdc, &side_rc, shell->br_sidebar);
        FillRect(hdc, &main_rc, shell->br_app);
        FillRect(hdc, &foot_rc, shell->br_footer);

        pen = CreatePen(PS_SOLID, 1, MUI_BORDER_SUBTLE);
        old_pen = SelectObject(hdc, pen);
        MoveToEx(hdc, shell->sidebar_w - 1, 0, NULL);
        LineTo(hdc, shell->sidebar_w - 1, h);
        MoveToEx(hdc, shell->sidebar_w, foot_rc.top, NULL);
        LineTo(hdc, w, foot_rc.top);
        SelectObject(hdc, old_pen);
        DeleteObject(pen);

        for (i = 0; i < NUM_SETTINGS_PAGES; i++)
        {
            RECT item_rc = shell->nav_rects[i];
            RECT txt_rc  = item_rc;
            BOOL active  = (i == shell->active_idx);
            BOOL hover   = (i == shell->hover_idx);

            if (active || hover)
            {
                COLORREF bg = active ? MUI_SURFACE_PRESSED : MUI_SURFACE_HOVER;
                mui_draw_round_rect(hdc, &item_rc, (float)mui_scale(5, dpi),
                                    bg, bg, 1.0f, 0, 0.0f, 0.0f);
            }

            txt_rc.left  += mui_scale(10, dpi);
            txt_rc.right -= mui_scale(8,  dpi);
            old_font = SelectObject(hdc, active ? shell->font_nav_active : shell->font_nav);
            SetTextColor(hdc, MUI_TEXT_PRIMARY);
            if (shell->titles[i])
                DrawTextW(hdc, shell->titles[i], -1, &txt_rc,
                          DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
            SelectObject(hdc, old_font);
        }

        if (current_app && current_app[0])
        {
            WCHAR fmt[64] = {0}, scope_text[160] = {0};
            RECT scope_rc = { mui_scale(12, dpi), h - mui_scale(28, dpi),
                              shell->sidebar_w - mui_scale(10, dpi), h - mui_scale(8, dpi) };
            LoadStringW(shell->hInst, IDS_SCOPE_APP, fmt, ARRAY_SIZE(fmt));
            swprintf(scope_text, ARRAY_SIZE(scope_text), fmt[0] ? fmt : L"%s", current_app);
            old_font = SelectObject(hdc, shell->font_body);
            SetTextColor(hdc, MUI_TEXT_MUTED);
            DrawTextW(hdc, scope_text, -1, &scope_rc,
                      DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
            SelectObject(hdc, old_font);
        }
    }
    else
    {
        /* Authentic Windows 10 Single-Row Top-Tab PropertySheet Shell */
        FillRect(hdc, &client, shell->br_app);

        /* Tab pane with 1px subtle border */
        mui_draw_round_rect(hdc, &shell->pane_rect, 0.0f,
                            MUI_SURFACE_CARD, MUI_SURFACE_CARD, 1.0f,
                            MUI_BORDER_SUBTLE, 1.0f, 1.0f);

        old_font = SelectObject(hdc, shell->font_nav);

        /* Draw inactive tabs first */
        for (i = 0; i < NUM_SETTINGS_PAGES; i++)
        {
            RECT tr;
            BOOL hover;
            HBRUSH tbr;
            if (i == shell->active_idx) continue;
            tr = shell->nav_rects[i];
            hover = (i == shell->hover_idx);
            tbr = CreateSolidBrush(hover ? MUI_SURFACE_HOVER : MUI_SURFACE_APP);
            FillRect(hdc, &tr, tbr);
            DeleteObject(tbr);

            pen = CreatePen(PS_SOLID, 1, hover ? MUI_ACCENT : MUI_BORDER_SUBTLE);
            old_pen = SelectObject(hdc, pen);
            MoveToEx(hdc, tr.left, tr.bottom - 1, NULL);
            LineTo(hdc, tr.left, tr.top);
            LineTo(hdc, tr.right - 1, tr.top);
            LineTo(hdc, tr.right - 1, tr.bottom);
            SelectObject(hdc, old_pen);
            DeleteObject(pen);

            SetTextColor(hdc, MUI_TEXT_PRIMARY);
            if (shell->titles[i])
                DrawTextW(hdc, shell->titles[i], -1, &tr,
                          DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        }

        /* Draw active tab raised 2px and seamlessly open into the pane */
        if (shell->active_idx >= 0 && shell->active_idx < NUM_SETTINGS_PAGES)
        {
            RECT tr = shell->nav_rects[shell->active_idx];
            tr.top    -= mui_scale(2, dpi);
            tr.bottom += 1; /* erase pane top 1px border under active tab */
            if (shell->active_idx > 0) tr.left -= 1;
            if (shell->active_idx < NUM_SETTINGS_PAGES - 1) tr.right += 1;

            FillRect(hdc, &tr, shell->br_card);
            pen = CreatePen(PS_SOLID, 1, MUI_BORDER_SUBTLE);
            old_pen = SelectObject(hdc, pen);
            MoveToEx(hdc, tr.left, tr.bottom - 1, NULL);
            LineTo(hdc, tr.left, tr.top);
            LineTo(hdc, tr.right - 1, tr.top);
            LineTo(hdc, tr.right - 1, tr.bottom);
            SelectObject(hdc, old_pen);
            DeleteObject(pen);

            tr.bottom -= 1;
            SetTextColor(hdc, MUI_TEXT_PRIMARY);
            if (shell->titles[shell->active_idx])
                DrawTextW(hdc, shell->titles[shell->active_idx], -1, &tr,
                          DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        }

        SelectObject(hdc, old_font);
    }

    BitBlt(target_dc, 0, 0, w, h, hdc, 0, 0, SRCCOPY);
    SelectObject(hdc, old_bmp);
    DeleteObject(mem_bmp);
    DeleteDC(hdc);
}

static LRESULT CALLBACK ModernShellWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    struct settings_shell *shell = (struct settings_shell *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (uMsg)
    {
    case WM_NCCREATE:
    {
        CREATESTRUCTW *cs = (CREATESTRUCTW *)lParam;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)cs->lpCreateParams);
        return TRUE;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        if (shell) shell_paint(shell, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_CTLCOLORBTN:
        if (shell)
        {
            SetBkColor((HDC)wParam, shell->gnome_mode ? MUI_SURFACE_SIDEBAR : MUI_SURFACE_APP);
            return (LRESULT)shell->br_footer;
        }
        break;

    case WM_MOUSEMOVE:
        if (shell)
        {
            int idx = shell_hit_test_nav(shell, MUI_X_LP(lParam), MUI_Y_LP(lParam));
            if (!shell->tracking_mouse)
            {
                TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
                TrackMouseEvent(&tme);
                shell->tracking_mouse = TRUE;
            }
            if (idx != shell->hover_idx)
            {
                shell->hover_idx = idx;
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;

    case WM_MOUSELEAVE:
        if (shell)
        {
            shell->tracking_mouse = FALSE;
            if (shell->hover_idx != -1)
            {
                shell->hover_idx = -1;
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;

    case WM_LBUTTONDOWN:
        if (shell)
        {
            int idx = shell_hit_test_nav(shell, MUI_X_LP(lParam), MUI_Y_LP(lParam));
            if (idx >= 0)
                shell_select_page(shell, idx);
        }
        return 0;

    case WM_WINECFG_RESTYLE:
        if (shell)
            shell_apply_live_restyle(shell);
        return 0;

    case PSM_CHANGED:
        if (shell)
        {
            shell->dirty = TRUE;
            if (shell->btn_apply) EnableWindow(shell->btn_apply, TRUE);
        }
        return 0;

    case PSM_UNCHANGED:
        if (shell)
        {
            shell->dirty = FALSE;
            if (shell->btn_apply) EnableWindow(shell->btn_apply, FALSE);
        }
        return 0;

    case PSM_SETTITLEW:
        if (shell)
        {
            if (lParam) SetWindowTextW(hwnd, (const WCHAR *)lParam);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;

    case DM_GETDEFID:
        if (shell) return MAKELRESULT(shell->def_id, DC_HASDEFID);
        break;

    case DM_SETDEFID:
        if (shell)
        {
            shell->def_id = (UINT)wParam;
            if (shell->btn_ok)
                SendMessageW(shell->btn_ok, BM_SETSTYLE,
                             shell->def_id == IDOK ? BS_DEFPUSHBUTTON : BS_PUSHBUTTON, TRUE);
            return TRUE;
        }
        break;

    case WM_COMMAND:
        if (shell)
        {
            switch (LOWORD(wParam))
            {
            case IDOK:
                if (shell_apply_all(shell, TRUE))
                {
                    shell->modal_result = 1;
                    shell->done = TRUE;
                }
                return 0;

            case IDCANCEL:
                shell->modal_result = 0;
                shell->done = TRUE;
                return 0;

            case IDC_APPLY_BTN:
                shell_apply_all(shell, FALSE);
                return 0;
            }
        }
        break;

    case WM_CLOSE:
        if (shell)
        {
            shell->modal_result = 0;
            shell->done = TRUE;
            return 0;
        }
        break;
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

static INT_PTR doDesktopSettingsWindow(HINSTANCE hInstance, HWND hOwner)
{
    static const WCHAR cls_name[] = L"WineCfgDesktopShell";
    struct settings_shell shell;
    WNDCLASSEXW wc;
    HMONITOR mon;
    MONITORINFO mi;
    RECT win_rc;
    HDC screen_dc;
    int win_w, win_h, x, y, i;
    WCHAR *win_title, *s_ok, *s_cancel, *s_apply;
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    MSG msg;

    memset(&shell, 0, sizeof(shell));
    shell.hInst = hInstance;
    shell.active_idx = -1;
    shell.hover_idx = -1;
    shell.def_id = IDOK;

    screen_dc = GetDC(NULL);
    shell.dpi = screen_dc ? GetDeviceCaps(screen_dc, LOGPIXELSY) : 96;
    if (screen_dc) ReleaseDC(NULL, screen_dc);
    if (shell.dpi <= 0) shell.dpi = 96;

    memset(&wc, 0, sizeof(wc));
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = ModernShellWndProc;
    wc.hInstance     = hInstance;
    wc.hIcon         = LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_WINECFG), IMAGE_ICON,
                                  GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON), LR_SHARED);
    wc.hIconSm       = LoadImageW(hInstance, MAKEINTRESOURCEW(IDI_WINECFG), IMAGE_ICON,
                                  GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED);
    wc.hCursor       = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.lpszClassName = cls_name;
    RegisterClassExW(&wc);

    for (i = 0; i < NUM_SETTINGS_PAGES; i++)
        shell.titles[i] = load_string(g_page_specs[i].title_id);

    shell_refresh_gdi_resources(&shell);
    shell_compute_layout(&shell);

    mon = MonitorFromWindow(hOwner ? hOwner : GetDesktopWindow(), MONITOR_DEFAULTTOPRIMARY);
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(mon, &mi);

    SetRect(&win_rc, 0, 0, shell.client_w, shell.client_h);
    AdjustWindowRect(&win_rc, style, FALSE);
    win_w = win_rc.right - win_rc.left;
    win_h = win_rc.bottom - win_rc.top;
    x = (mi.rcWork.left + mi.rcWork.right - win_w) / 2;
    y = (mi.rcWork.top + mi.rcWork.bottom - win_h) / 2;

    win_title = load_string(IDS_WINECFG_TITLE);
    shell.hwnd = CreateWindowExW(WS_EX_CONTROLPARENT, cls_name, win_title, style,
                                 x, y, win_w, win_h, hOwner, NULL, hInstance, &shell);
    free(win_title);
    if (!shell.hwnd) return 0;

    SendMessageW(shell.hwnd, WM_SETICON, ICON_BIG, (LPARAM)wc.hIcon);
    SendMessageW(shell.hwnd, WM_SETICON, ICON_SMALL, (LPARAM)wc.hIconSm);

    s_ok     = load_string(IDS_BTN_OK);
    s_cancel = load_string(IDS_BTN_CANCEL);
    s_apply  = load_string(IDS_BTN_APPLY);

    shell.btn_ok = CreateWindowW(L"Button", s_ok,
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                 0, 0, 10, 10,
                                 shell.hwnd, (HMENU)(INT_PTR)IDOK, hInstance, NULL);
    shell.btn_cancel = CreateWindowW(L"Button", s_cancel,
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                     0, 0, 10, 10,
                                     shell.hwnd, (HMENU)(INT_PTR)IDCANCEL, hInstance, NULL);
    shell.btn_apply = CreateWindowW(L"Button", s_apply,
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_DISABLED | BS_PUSHBUTTON,
                                    0, 0, 10, 10,
                                    shell.hwnd, (HMENU)(INT_PTR)IDC_APPLY_BTN, hInstance, NULL);

    free(s_ok);
    free(s_cancel);
    free(s_apply);

    SendMessageW(shell.btn_ok,     WM_SETFONT, (WPARAM)shell.font_body, FALSE);
    SendMessageW(shell.btn_cancel, WM_SETFONT, (WPARAM)shell.font_body, FALSE);
    SendMessageW(shell.btn_apply,  WM_SETFONT, (WPARAM)shell.font_body, FALSE);
    shell_position_footer_buttons(&shell);

    shell_select_page(&shell, 0);
    ShowWindow(shell.hwnd, SW_SHOWNORMAL);
    UpdateWindow(shell.hwnd);

    while (!shell.done && GetMessageW(&msg, NULL, 0, 0) > 0)
    {
        if (msg.message == WM_KEYDOWN)
        {
            if (msg.wParam == VK_TAB && (GetKeyState(VK_CONTROL) & 0x8000))
            {
                int dir = (GetKeyState(VK_SHIFT) & 0x8000) ? -1 : 1;
                int next = (shell.active_idx + dir + NUM_SETTINGS_PAGES) % NUM_SETTINGS_PAGES;
                shell_select_page(&shell, next);
                continue;
            }
            if (msg.wParam == VK_ESCAPE)
            {
                SendMessageW(shell.hwnd, WM_COMMAND, IDCANCEL, 0);
                continue;
            }
            if (msg.wParam == VK_RETURN)
            {
                HWND focus = GetFocus();
                UINT dlgc = focus ? (UINT)SendMessageW(focus, WM_GETDLGCODE, 0, 0) : 0;
                if (!(dlgc & (DLGC_WANTALLKEYS | DLGC_UNDEFPUSHBUTTON | DLGC_DEFPUSHBUTTON)))
                {
                    HWND active_page = (shell.active_idx >= 0) ? shell.pages[shell.active_idx] : NULL;
                    if (shell.def_id != IDOK && active_page && GetDlgItem(active_page, shell.def_id))
                        SendMessageW(active_page, WM_COMMAND, MAKEWPARAM(shell.def_id, BN_CLICKED),
                                     (LPARAM)GetDlgItem(active_page, shell.def_id));
                    else
                        SendMessageW(shell.hwnd, WM_COMMAND, IDOK, 0);
                    continue;
                }
            }
        }

        if (IsDialogMessageW(shell.hwnd, &msg))
            continue;

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    for (i = 0; i < NUM_SETTINGS_PAGES; i++)
    {
        if (shell.pages[i]) DestroyWindow(shell.pages[i]);
        free(shell.titles[i]);
    }
    DestroyWindow(shell.hwnd);

    if (shell.font_nav)         DeleteObject(shell.font_nav);
    if (shell.font_nav_active)  DeleteObject(shell.font_nav_active);
    if (shell.font_group_title) DeleteObject(shell.font_group_title);
    if (shell.font_body)        DeleteObject(shell.font_body);
    if (shell.br_sidebar)       DeleteObject(shell.br_sidebar);
    if (shell.br_app)           DeleteObject(shell.br_app);
    if (shell.br_card)          DeleteObject(shell.br_card);
    if (shell.br_footer)        DeleteObject(shell.br_footer);

    return shell.modal_result;
}

static int
ProcessCmdLine(LPWSTR lpCmdLine)
{
    if (!(lpCmdLine[0] == '/' || lpCmdLine[0] == '-'))
        return -1;

    setlocale(LC_ALL, "en-US");

    if (lpCmdLine[1] == 'V' || lpCmdLine[1] == 'v')
    {
        if (wcslen(lpCmdLine) > 4)
            return set_winver_from_string(&lpCmdLine[3]) ? 0 : 1;

        print_current_winver();
        return 0;
    }
    if (lpCmdLine[1] != '?')
        MESSAGE("Unsupported option '%ls'\n", lpCmdLine);

    MESSAGE("Usage: winecfg [options]\n\n");
    MESSAGE("Options:\n");
    MESSAGE("  [no option] Launch the graphical version of this program.\n");
    MESSAGE("  /v          Display the current global Windows version.\n");
    MESSAGE("  /v version  Set global Windows version to 'version'.\n");
    MESSAGE("  /?          Display this information and exit.\n\n");
    MESSAGE("Valid versions for 'version':\n\n");
    print_windows_versions();

    return 0;
}

int WINAPI
wWinMain (HINSTANCE hInstance, HINSTANCE hPrev, LPWSTR cmdline, int nShow)
{
    BOOL is_wow64;
    int cmd_ret;

    (void)hPrev;
    (void)nShow;

    if (IsWow64Process( GetCurrentProcess(), &is_wow64 ) && is_wow64)
    {
        STARTUPINFOW si;
        PROCESS_INFORMATION pi;
        WCHAR filename[] = L"C:\\windows\\system32\\winecfg.exe";
        void *redir;
        DWORD exit_code;

        memset( &si, 0, sizeof(si) );
        si.cb = sizeof(si);

        Wow64DisableWow64FsRedirection( &redir );
        if (CreateProcessW( filename, GetCommandLineW(), NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi ))
        {
            WINE_TRACE( "restarting %s\n", wine_dbgstr_w(filename) );
            WaitForSingleObject( pi.hProcess, INFINITE );
            GetExitCodeProcess( pi.hProcess, &exit_code );
            ExitProcess( exit_code );
        }
        else WINE_ERR( "failed to restart 64-bit %s, err %ld\n", wine_dbgstr_w(filename), GetLastError() );
        Wow64RevertWow64FsRedirection( redir );
    }

    if (initialize(hInstance))
    {
        WINE_ERR("initialization failed, aborting\n");
        ExitProcess(1);
    }

    cmd_ret = ProcessCmdLine(cmdline);
    if (cmd_ret >= 0) return cmd_ret;

    InitCommonControls();
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (doDesktopSettingsWindow(hInstance, NULL) > 0)
        WINE_TRACE("OK\n");
    else
        WINE_TRACE("Cancel\n");
    CoUninitialize();
    ExitProcess(0);

    return 0;
}
