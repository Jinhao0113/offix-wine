/*
 * Dwmapi
 *
 * Copyright 2007 Andras Kovacs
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

#include <stdarg.h>

#include "winternl.h"
#define COBJMACROS
#include "windef.h"
#include "winbase.h"
#include "wingdi.h"
#include "winuser.h"
#include "dwmapi.h"
#include "wine/debug.h"

WINE_DEFAULT_DEBUG_CHANNEL(dwmapi);

enum office_win_kind
{
    OFFICE_WIN_NONE,
    OFFICE_WIN_FRAME,
    OFFICE_WIN_BORDEREFFECT,
};

static const WCHAR office_orig_proc_prop[] = L"__office_border_orig_proc";
static const WCHAR office_orig_proc_outer_prop[] = L"__office_border_orig_proc_outer";
static DWORD office_hook_tls = TLS_OUT_OF_INDEXES;
static BOOL office_border_fix_enabled;

static BOOL is_env_eq_1(const char *name)
{
    char buf[16];
    DWORD n = GetEnvironmentVariableA(name, buf, sizeof(buf));
    return n == 1 && buf[0] == '1';
}

static BOOL is_office_main_exe(void)
{
    WCHAR path[MAX_PATH];
    const WCHAR *base;
    DWORD n = GetModuleFileNameW(NULL, path, ARRAY_SIZE(path));

    if (!n || n >= ARRAY_SIZE(path))
        return FALSE;
    base = wcsrchr(path, L'\\');
    base = base ? base + 1 : path;
    return !wcsicmp(base, L"WINWORD.EXE") ||
           !wcsicmp(base, L"EXCEL.EXE") ||
           !wcsicmp(base, L"POWERPNT.EXE");
}

static enum office_win_kind get_office_win_kind(HWND hwnd)
{
    WCHAR cls[64];

    if (!hwnd || !GetClassNameW(hwnd, cls, ARRAY_SIZE(cls)))
        return OFFICE_WIN_NONE;
    if (!wcscmp(cls, L"MSO_BORDEREFFECT_WINDOW_CLASS"))
        return OFFICE_WIN_BORDEREFFECT;
    if (!wcscmp(cls, L"OpusApp") || !wcscmp(cls, L"XLMAIN") || !wcscmp(cls, L"PPTFrameClass"))
        return OFFICE_WIN_FRAME;
    return OFFICE_WIN_NONE;
}

static LRESULT CALLBACK office_bordereffect_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    WNDPROC orig = (WNDPROC)GetPropW(hwnd, office_orig_proc_prop);

    switch (msg)
    {
    case WM_WINDOWPOSCHANGING:
    {
        WINDOWPOS *wp = (WINDOWPOS *)lparam;
        if (wp)
        {
            wp->flags &= ~SWP_SHOWWINDOW;
            wp->flags |= SWP_HIDEWINDOW | SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER;
            wp->cx = 0;
            wp->cy = 0;
        }
        return 0;
    }
    case WM_STYLECHANGING:
        if (wparam == GWL_STYLE && lparam)
            ((STYLESTRUCT *)lparam)->styleNew &= ~WS_VISIBLE;
        break;
    case WM_SHOWWINDOW:
        if (wparam)
            return 0;
        break;
    case WM_NCDESTROY:
        RemovePropW(hwnd, office_orig_proc_prop);
        if (orig)
        {
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)orig);
            return CallWindowProcW(orig, hwnd, msg, wparam, lparam);
        }
        return DefWindowProcW(hwnd, msg, wparam, lparam);
    }

    return orig ? CallWindowProcW(orig, hwnd, msg, wparam, lparam)
                : DefWindowProcW(hwnd, msg, wparam, lparam);
}

static LRESULT office_frame_wndproc_impl(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam,
                                         const WCHAR *prop, WNDPROC self_proc)
{
    WNDPROC orig = (WNDPROC)GetPropW(hwnd, prop);

    switch (msg)
    {
    case WM_NCCALCSIZE:
    {
        RECT orig_rect, target, clipped;
        LRESULT res;

        if (!lparam)
            break;
        orig_rect = wparam ? ((NCCALCSIZE_PARAMS *)lparam)->rgrc[0] : *(RECT *)lparam;
        res = orig ? CallWindowProcW(orig, hwnd, msg, wparam, lparam)
                   : DefWindowProcW(hwnd, msg, wparam, lparam);

        target = orig_rect;
        if (IsZoomed(hwnd))
        {
            HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi;
            mi.cbSize = sizeof(mi);
            if (mon && GetMonitorInfoW(mon, &mi) &&
                (orig_rect.left < mi.rcWork.left || orig_rect.top < mi.rcWork.top) &&
                IntersectRect(&clipped, &orig_rect, &mi.rcWork))
                target = clipped;
        }

        if (wparam)
            ((NCCALCSIZE_PARAMS *)lparam)->rgrc[0] = target;
        else
            *(RECT *)lparam = target;
        return res;
    }
    case WM_NCPAINT:
        return 0;
    case WM_SYSCOMMAND:
        if ((wparam & 0xFFF0) == SC_KEYMENU && lparam == 0 &&
            ((GetAsyncKeyState(VK_SHIFT) & 0x8000) || (GetAsyncKeyState(VK_CONTROL) & 0x8000)))
            return 0;
        break;
    case WM_NCDESTROY:
        RemovePropW(hwnd, prop);
        if (orig && (WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC) == self_proc)
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)orig);
        return orig ? CallWindowProcW(orig, hwnd, msg, wparam, lparam)
                    : DefWindowProcW(hwnd, msg, wparam, lparam);
    }

    return orig ? CallWindowProcW(orig, hwnd, msg, wparam, lparam)
                : DefWindowProcW(hwnd, msg, wparam, lparam);
}

static LRESULT CALLBACK office_frame_wndproc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return office_frame_wndproc_impl(hwnd, msg, wparam, lparam,
                                     office_orig_proc_prop, office_frame_wndproc);
}

static LRESULT CALLBACK office_frame_wndproc_outer(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    return office_frame_wndproc_impl(hwnd, msg, wparam, lparam,
                                     office_orig_proc_outer_prop, office_frame_wndproc_outer);
}

static void maybe_attach_office_window(HWND hwnd, BOOL from_create)
{
    enum office_win_kind kind;
    WNDPROC target_proc, prev;
    const WCHAR *prop;

    if (!office_border_fix_enabled || !hwnd)
        return;

    kind = get_office_win_kind(hwnd);
    if (kind == OFFICE_WIN_NONE)
        return;

    if (kind == OFFICE_WIN_BORDEREFFECT)
    {
        if (GetPropW(hwnd, office_orig_proc_prop))
            return;
        target_proc = office_bordereffect_wndproc;
        prop = office_orig_proc_prop;
    }
    else
    {
        WNDPROC cur = (WNDPROC)GetWindowLongPtrW(hwnd, GWLP_WNDPROC);
        if (!cur || cur == office_frame_wndproc || cur == office_frame_wndproc_outer)
            return;
        if (!GetPropW(hwnd, office_orig_proc_prop))
        {
            target_proc = office_frame_wndproc;
            prop = office_orig_proc_prop;
        }
        else if (!GetPropW(hwnd, office_orig_proc_outer_prop))
        {
            target_proc = office_frame_wndproc_outer;
            prop = office_orig_proc_outer_prop;
        }
        else
        {
            return;
        }
    }

    prev = (WNDPROC)SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)target_proc);
    if (!prev || prev == target_proc)
    {
        if (prev)
            SetWindowLongPtrW(hwnd, GWLP_WNDPROC, (LONG_PTR)prev);
        return;
    }
    SetPropW(hwnd, prop, (HANDLE)prev);

    if (!from_create)
    {
        if (kind == OFFICE_WIN_BORDEREFFECT)
            SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                         SWP_HIDEWINDOW | SWP_NOACTIVATE | SWP_NOZORDER | SWP_NOMOVE | SWP_NOSIZE);
        else
            SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
}

static LRESULT CALLBACK office_cbt_proc(int code, WPARAM wparam, LPARAM lparam)
{
    HHOOK hook = (office_hook_tls != TLS_OUT_OF_INDEXES) ? (HHOOK)TlsGetValue(office_hook_tls) : NULL;

    if (code == HCBT_CREATEWND && lparam)
    {
        HWND hwnd = (HWND)wparam;
        CBT_CREATEWNDW *cbt = (CBT_CREATEWNDW *)lparam;
        enum office_win_kind kind = get_office_win_kind(hwnd);

        if (kind == OFFICE_WIN_BORDEREFFECT && cbt->lpcs)
        {
            cbt->lpcs->style &= ~WS_VISIBLE;
            cbt->lpcs->cx = 0;
            cbt->lpcs->cy = 0;
            maybe_attach_office_window(hwnd, TRUE);
        }
    }
    else if (code == HCBT_ACTIVATE && wparam)
    {
        HWND hwnd = (HWND)wparam;
        if (get_office_win_kind(hwnd) == OFFICE_WIN_FRAME)
            maybe_attach_office_window(hwnd, FALSE);
    }

    if (hook == (HHOOK)1) hook = NULL;
    return CallNextHookEx(hook, code, wparam, lparam);
}

static BOOL CALLBACK enum_office_win_cb(HWND hwnd, LPARAM lparam)
{
    (void)lparam;
    maybe_attach_office_window(hwnd, FALSE);
    return TRUE;
}

static void ensure_office_border_hook(HWND hint_hwnd)
{
    if (!office_border_fix_enabled || office_hook_tls == TLS_OUT_OF_INDEXES)
        return;

    if (!TlsGetValue(office_hook_tls))
    {
        DWORD tid = GetCurrentThreadId();
        HHOOK hook;

        TlsSetValue(office_hook_tls, (void *)(ULONG_PTR)1);
        hook = SetWindowsHookExW(WH_CBT, office_cbt_proc, NULL, tid);
        if (hook)
            TlsSetValue(office_hook_tls, hook);
        EnumThreadWindows(tid, enum_office_win_cb, 0);
    }

    if (hint_hwnd && IsWindow(hint_hwnd) && GetWindowThreadProcessId(hint_hwnd, NULL) == GetCurrentThreadId())
        maybe_attach_office_window(hint_hwnd, FALSE);
}

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved)
{
    (void)hinst;
    (void)reserved;

    switch (reason)
    {
    case DLL_PROCESS_ATTACH:
        office_border_fix_enabled = is_env_eq_1("OFFICE_UNDECORATED") &&
                                    !is_env_eq_1("OFFICE_KEEP_BORDER") &&
                                    is_office_main_exe();
        if (office_border_fix_enabled)
            office_hook_tls = TlsAlloc();
        break;
    case DLL_THREAD_DETACH:
        if (office_hook_tls != TLS_OUT_OF_INDEXES)
        {
            HHOOK hook = (HHOOK)TlsGetValue(office_hook_tls);
            if (hook && hook != (HHOOK)1)
                UnhookWindowsHookEx(hook);
            TlsSetValue(office_hook_tls, NULL);
        }
        break;
    case DLL_PROCESS_DETACH:
        if (office_hook_tls != TLS_OUT_OF_INDEXES)
        {
            TlsFree(office_hook_tls);
            office_hook_tls = TLS_OUT_OF_INDEXES;
        }
        break;
    }
    return TRUE;
}


/**********************************************************************
 *           DwmIsCompositionEnabled         (DWMAPI.@)
 */
HRESULT WINAPI DwmIsCompositionEnabled(BOOL *enabled)
{
    RTL_OSVERSIONINFOEXW version;

    TRACE("%p\n", enabled);

    ensure_office_border_hook(NULL);

    if (!enabled)
        return E_INVALIDARG;

    *enabled = FALSE;
    version.dwOSVersionInfoSize = sizeof(version);
    if (!RtlGetVersion(&version))
        *enabled = (version.dwMajorVersion > 6 || (version.dwMajorVersion == 6 && version.dwMinorVersion >= 3));

    return S_OK;
}

/**********************************************************************
 *           DwmEnableComposition         (DWMAPI.102)
 */
HRESULT WINAPI DwmEnableComposition(UINT uCompositionAction)
{
    FIXME("(%d) stub\n", uCompositionAction);

    return S_OK;
}

/**********************************************************************
 *           DwmExtendFrameIntoClientArea    (DWMAPI.@)
 */
HRESULT WINAPI DwmExtendFrameIntoClientArea(HWND hwnd, const MARGINS* margins)
{
    FIXME("(%p, %p) stub\n", hwnd, margins);

    ensure_office_border_hook(hwnd);
    return S_OK;
}

/**********************************************************************
 *           DwmGetColorizationColor      (DWMAPI.@)
 */
HRESULT WINAPI DwmGetColorizationColor(DWORD *colorization, BOOL *opaque_blend)
{
    FIXME("(%p, %p) stub\n", colorization, opaque_blend);

    return E_NOTIMPL;
}

/**********************************************************************
 *        DwmInvalidateIconicBitmaps      (DWMAPI.@)
 */
HRESULT WINAPI DwmInvalidateIconicBitmaps(HWND hwnd)
{
    static BOOL once;

    if (!once++) FIXME("(%p) stub\n", hwnd);

    return E_NOTIMPL;
}

/**********************************************************************
 *           DwmSetWindowAttribute         (DWMAPI.@)
 */
HRESULT WINAPI DwmSetWindowAttribute(HWND hwnd, DWORD attributenum, LPCVOID attribute, DWORD size)
{
    static BOOL once;

    TRACE("(%p, %lx, %p, %lx)\n", hwnd, attributenum, attribute, size);

    ensure_office_border_hook(hwnd);

    if (attributenum == 19 || attributenum == 20)
    {
        BOOL dark;
        if (!IsWindow(hwnd))
            return E_HANDLE;
        if (!attribute || size < sizeof(BOOL))
            return E_INVALIDARG;
        dark = *(const BOOL *)attribute != 0;
        SetPropW(hwnd, L"__WINE_DARK_MODE", (HANDLE)(ULONG_PTR)(dark ? 1 : 2));
        RedrawWindow(hwnd, NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
        return S_OK;
    }

    if (!once++) FIXME("(%p, %lx, %p, %lx) stub\n", hwnd, attributenum, attribute, size);

    return S_OK;
}

/**********************************************************************
 *           DwmGetGraphicsStreamClient         (DWMAPI.@)
 */
HRESULT WINAPI DwmGetGraphicsStreamClient(UINT uIndex, UUID *pClientUuid)
{
    FIXME("(%d, %p) stub\n", uIndex, pClientUuid);

    return E_NOTIMPL;
}

/**********************************************************************
 *           DwmGetTransportAttributes         (DWMAPI.@)
 */
HRESULT WINAPI DwmGetTransportAttributes(BOOL *pfIsRemoting, BOOL *pfIsConnected, DWORD *pDwGeneration)
{
    FIXME("(%p, %p, %p) stub\n", pfIsRemoting, pfIsConnected, pDwGeneration);

    return DWM_E_COMPOSITIONDISABLED;
}

/**********************************************************************
 *           DwmUnregisterThumbnail         (DWMAPI.@)
 */
HRESULT WINAPI DwmUnregisterThumbnail(HTHUMBNAIL thumbnail)
{
    FIXME("(%p) stub\n", thumbnail);

    return E_NOTIMPL;
}

/**********************************************************************
 *           DwmEnableMMCSS         (DWMAPI.@)
 */
HRESULT WINAPI DwmEnableMMCSS(BOOL enableMMCSS)
{
    FIXME("(%d) stub\n", enableMMCSS);

    return S_OK;
}

/**********************************************************************
 *           DwmGetGraphicsStreamTransformHint         (DWMAPI.@)
 */
HRESULT WINAPI DwmGetGraphicsStreamTransformHint(UINT uIndex, MilMatrix3x2D *pTransform)
{
    FIXME("(%d, %p) stub\n", uIndex, pTransform);

    return E_NOTIMPL;
}

/**********************************************************************
 *           DwmEnableBlurBehindWindow         (DWMAPI.@)
 */
HRESULT WINAPI DwmEnableBlurBehindWindow(HWND hWnd, const DWM_BLURBEHIND *pBlurBuf)
{
    FIXME("%p %p\n", hWnd, pBlurBuf);

    return E_NOTIMPL;
}

/**********************************************************************
 *           DwmDefWindowProc         (DWMAPI.@)
 */
BOOL WINAPI DwmDefWindowProc(HWND hWnd, UINT Msg, WPARAM wParam, LPARAM lParam, LRESULT *plResult)
{
    static int i;

    if (!i++) FIXME("stub\n");

    return FALSE;
}

static BOOL dwmapi_global_dark_mode(void)
{
    WCHAR env[32];
    HANDLE hkcu, hkey;
    OBJECT_ATTRIBUTES attr;
    UNICODE_STRING name;
    char buf[64];
    DWORD len;
    BOOL dark = FALSE;

    if (GetEnvironmentVariableW(L"WINE_DARK_MODE", env, ARRAY_SIZE(env)) > 0 && env[0])
    {
        if (!wcsicmp(env, L"1") || !wcsicmp(env, L"true") || !wcsicmp(env, L"dark"))
            return TRUE;
        return FALSE;
    }

    if (RtlOpenCurrentUser(KEY_READ, &hkcu))
        return FALSE;
    RtlInitUnicodeString(&name, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize");
    InitializeObjectAttributes(&attr, &name, OBJ_CASE_INSENSITIVE, hkcu, NULL);
    if (!NtOpenKey(&hkey, KEY_READ, &attr))
    {
        KEY_VALUE_PARTIAL_INFORMATION *info = (KEY_VALUE_PARTIAL_INFORMATION *)buf;
        RtlInitUnicodeString(&name, L"AppsUseLightTheme");
        if (!NtQueryValueKey(hkey, &name, KeyValuePartialInformation, info, sizeof(buf), &len) &&
            info->Type == REG_DWORD && info->DataLength >= sizeof(DWORD))
        {
            dark = (*(const DWORD *)info->Data == 0);
        }
        NtClose(hkey);
    }
    NtClose(hkcu);
    return dark;
}

/**********************************************************************
 *           DwmGetWindowAttribute         (DWMAPI.@)
 */
HRESULT WINAPI DwmGetWindowAttribute(HWND hwnd, DWORD attribute, PVOID pv_attribute, DWORD size)
{
    BOOL enabled = FALSE;
    HRESULT hr;

    TRACE("(%p %ld %p %ld)\n", hwnd, attribute, pv_attribute, size);

    ensure_office_border_hook(hwnd);

    if (DwmIsCompositionEnabled(&enabled) == S_OK && !enabled)
        return E_HANDLE;
    if (!IsWindow(hwnd))
        return E_HANDLE;

    switch (attribute) {
    case DWMWA_EXTENDED_FRAME_BOUNDS:
    {
        RECT *rect = (RECT *)pv_attribute;
        DPI_AWARENESS_CONTEXT context;

        if (!rect)
            return E_INVALIDARG;
        if (size < sizeof(*rect))
            return E_NOT_SUFFICIENT_BUFFER;
        if (GetWindowLongW(hwnd, GWL_STYLE) & WS_CHILD)
            return E_HANDLE;

        /* DWM frame bounds are always in physical coords */
        context = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE);
        if (GetWindowRect(hwnd, rect))
            hr = S_OK;
        else
            hr = HRESULT_FROM_WIN32(GetLastError());

        SetThreadDpiAwarenessContext(context);
        break;
    }
    case 19:
    case 20:
    {
        BOOL *val = (BOOL *)pv_attribute;
        ULONG_PTR prop;

        if (!val)
            return E_INVALIDARG;
        if (size < sizeof(*val))
            return E_NOT_SUFFICIENT_BUFFER;

        prop = (ULONG_PTR)GetPropW(hwnd, L"__WINE_DARK_MODE");
        if (prop == 1)
            *val = TRUE;
        else if (prop == 2)
            *val = FALSE;
        else
            *val = dwmapi_global_dark_mode();
        hr = S_OK;
        break;
    }
    default:
        FIXME("attribute %ld not implemented.\n", attribute);
        hr = E_NOTIMPL;
        break;
    }

    return hr;
}

/**********************************************************************
 *           DwmRegisterThumbnail         (DWMAPI.@)
 */
HRESULT WINAPI DwmRegisterThumbnail(HWND dest, HWND src, PHTHUMBNAIL thumbnail_id)
{
    FIXME("(%p %p %p) stub\n", dest, src, thumbnail_id);

    return E_NOTIMPL;
}

static int get_display_frequency(void)
{
    DEVMODEW mode;
    BOOL ret;

    memset(&mode, 0, sizeof(mode));
    mode.dmSize = sizeof(mode);
    ret = EnumDisplaySettingsExW(NULL, ENUM_CURRENT_SETTINGS, &mode, 0);
    if (ret && mode.dmFields & DM_DISPLAYFREQUENCY && mode.dmDisplayFrequency)
    {
        return mode.dmDisplayFrequency;
    }
    else
    {
        WARN("Failed to query display frequency, returning a fallback value.\n");
        return 60;
    }
}

/**********************************************************************
 *           DwmGetCompositionTimingInfo         (DWMAPI.@)
 */
HRESULT WINAPI DwmGetCompositionTimingInfo(HWND hwnd, DWM_TIMING_INFO *info)
{
    LARGE_INTEGER performance_frequency, qpc;
    static int i, display_frequency;

    if (!info)
        return E_INVALIDARG;

    if (info->cbSize != sizeof(DWM_TIMING_INFO))
        return MILERR_MISMATCHED_SIZE;

    if(!i++) FIXME("(%p %p)\n", hwnd, info);

    memset(info, 0, info->cbSize);
    info->cbSize = sizeof(DWM_TIMING_INFO);

    display_frequency = get_display_frequency();
    info->rateRefresh.uiNumerator = display_frequency;
    info->rateRefresh.uiDenominator = 1;
    info->rateCompose.uiNumerator = display_frequency;
    info->rateCompose.uiDenominator = 1;

    QueryPerformanceFrequency(&performance_frequency);
    info->qpcRefreshPeriod = performance_frequency.QuadPart / display_frequency;

    QueryPerformanceCounter(&qpc);
    info->qpcVBlank = (qpc.QuadPart / info->qpcRefreshPeriod) * info->qpcRefreshPeriod;

    return S_OK;
}

/**********************************************************************
 *                  DwmFlush              (DWMAPI.@)
 */
HRESULT WINAPI DwmFlush(void)
{
    LARGE_INTEGER qpf, qpc, delay;
    LONG64 qpc_refresh_period;
    int display_frequency;
    static BOOL once;

    if (!once++)
        FIXME("stub.\n");
    else
        TRACE("stub.\n");

    display_frequency = get_display_frequency();
    NtQueryPerformanceCounter(&qpc, &qpf);
    qpc_refresh_period = qpf.QuadPart / display_frequency;
    delay.QuadPart = (qpc.QuadPart - ((qpc.QuadPart + qpc_refresh_period - 1) / qpc_refresh_period) * qpc_refresh_period)
            * 10000000 / qpf.QuadPart;
    NtDelayExecution(FALSE, &delay);

    return S_OK;
}

/**********************************************************************
 *           DwmAttachMilContent         (DWMAPI.@)
 */
HRESULT WINAPI DwmAttachMilContent(HWND hwnd)
{
    FIXME("(%p) stub\n", hwnd);
    return E_NOTIMPL;
}

/**********************************************************************
 *           DwmDetachMilContent         (DWMAPI.@)
 */
HRESULT WINAPI DwmDetachMilContent(HWND hwnd)
{
    FIXME("(%p) stub\n", hwnd);
    return E_NOTIMPL;
}

/**********************************************************************
 *           DwmUpdateThumbnailProperties         (DWMAPI.@)
 */
HRESULT WINAPI DwmUpdateThumbnailProperties(HTHUMBNAIL thumbnail, const DWM_THUMBNAIL_PROPERTIES *props)
{
    FIXME("(%p, %p) stub\n", thumbnail, props);
    return E_NOTIMPL;
}

/**********************************************************************
 *           DwmSetPresentParameters         (DWMAPI.@)
 */
HRESULT WINAPI DwmSetPresentParameters(HWND hwnd, DWM_PRESENT_PARAMETERS *params)
{
    FIXME("(%p %p) stub\n", hwnd, params);
    return S_OK;
};

/**********************************************************************
 *           DwmSetIconicLivePreviewBitmap         (DWMAPI.@)
 */
HRESULT WINAPI DwmSetIconicLivePreviewBitmap(HWND hwnd, HBITMAP hbmp, POINT *pos, DWORD flags)
{
    FIXME("(%p %p %p %lx) stub\n", hwnd, hbmp, pos, flags);
    return S_OK;
};

/**********************************************************************
 *           DwmSetIconicThumbnail         (DWMAPI.@)
 */
HRESULT WINAPI DwmSetIconicThumbnail(HWND hwnd, HBITMAP hbmp, DWORD flags)
{
    FIXME("(%p %p %lx) stub\n", hwnd, hbmp, flags);
    return S_OK;
};

/**********************************************************************
 *           DwmpGetColorizationParameters         (DWMAPI.@)
 */
HRESULT WINAPI DwmpGetColorizationParameters(void *params)
{
    FIXME("(%p) stub\n", params);
    return E_NOTIMPL;
}

/**********************************************************************
 *           DwmShowContact         (DWMAPI.@)
 */
HRESULT WINAPI DwmShowContact(DWORD pointer_id, enum DWM_SHOWCONTACT showcontact)
{
    FIXME("pointer_id %#lx, showcontact %#x stub\n", pointer_id, showcontact);
    return S_OK;
}
