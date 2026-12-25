/*
 * WAYLANDDRV initialization code
 *
 * Copyright 2020 Alexandre Frantzis for Collabora Ltd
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

#if 0
#pragma makedep unix
#endif

#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ntstatus.h"
#include "winternl.h"

#include "waylanddrv.h"

char *process_name = NULL;
char *process_app_id = NULL;

static const struct user_driver_funcs waylanddrv_funcs =
{
    .pActivateWindow = WAYLAND_ActivateWindow,
    .pClipboardWindowProc = WAYLAND_ClipboardWindowProc,
    .pClipCursor = WAYLAND_ClipCursor,
    .pDesktopWindowProc = WAYLAND_DesktopWindowProc,
    .pDestroyWindow = WAYLAND_DestroyWindow,
    .pSetIMECompositionRect = WAYLAND_SetIMECompositionRect,
    .pKbdLayerDescriptor = WAYLAND_KbdLayerDescriptor,
    .pReleaseKbdTables = WAYLAND_ReleaseKbdTables,
    .pSetCursor = WAYLAND_SetCursor,
    .pSetCursorPos = WAYLAND_SetCursorPos,
    .pSetLayeredWindowAttributes = WAYLAND_SetLayeredWindowAttributes,
    .pSetWindowIcons = WAYLAND_SetWindowIcons,
    .pSetWindowStyle = WAYLAND_SetWindowStyle,
    .pSetWindowText = WAYLAND_SetWindowText,
    .pSysCommand = WAYLAND_SysCommand,
    .pUpdateLayeredWindow = WAYLAND_UpdateLayeredWindow,
    .pUpdateDisplayDevices = WAYLAND_UpdateDisplayDevices,
    .pWindowMessage = WAYLAND_WindowMessage,
    .pWindowPosChanged = WAYLAND_WindowPosChanged,
    .pWindowPosChanging = WAYLAND_WindowPosChanging,
    .pCreateClientSurface = WAYLAND_CreateClientSurface,
    .pCreateWindowSurface = WAYLAND_CreateWindowSurface,
    .pVulkanInit = WAYLAND_VulkanInit,
    .pOpenGLInit = WAYLAND_OpenGLInit,
};

static void wayland_init_process_name(void)
{
    WCHAR *p, *appname;
    WCHAR appname_lower[MAX_PATH];
    DWORD appname_len;
    DWORD appnamez_size;
    DWORD utf8_size;
    int i;

    appname = RtlGetCurrentPeb()->ProcessParameters->ImagePathName.Buffer;
    if ((p = wcsrchr(appname, '/'))) appname = p + 1;
    if ((p = wcsrchr(appname, '\\'))) appname = p + 1;
    appname_len = lstrlenW(appname);

    if (appname_len == 0 || appname_len >= MAX_PATH) return;

    for (i = 0; appname[i]; i++) appname_lower[i] = RtlDowncaseUnicodeChar(appname[i]);
    appname_lower[i] = 0;

    appnamez_size = (appname_len + 1) * sizeof(WCHAR);

    if (!RtlUnicodeToUTF8N(NULL, 0, &utf8_size, appname_lower, appnamez_size) &&
        (process_name = malloc(utf8_size)))
    {
        RtlUnicodeToUTF8N(process_name, utf8_size, &utf8_size, appname_lower, appnamez_size);
    }
}

static ULONG ascii_to_wstr(WCHAR *dst, const char *src)
{
    ULONG i = 0;
    while (src[i])
    {
        dst[i] = (unsigned char)src[i];
        i++;
    }
    dst[i] = 0;
    return i;
}

static HKEY reg_open_subkey(HKEY root, const WCHAR *name, ULONG name_chars)
{
    UNICODE_STRING nameW = { name_chars * sizeof(WCHAR), name_chars * sizeof(WCHAR), (WCHAR *)name };
    OBJECT_ATTRIBUTES attr = { sizeof(attr), root, &nameW };
    HANDLE ret = 0;

    return NtOpenKeyEx(&ret, MAXIMUM_ALLOWED, &attr, 0) ? 0 : ret;
}

static char *query_reg_utf8(HKEY hkey, const char *value_name)
{
    WCHAR valW[64];
    ULONG val_chars = ascii_to_wstr(valW, value_name);
    UNICODE_STRING nameW = { val_chars * sizeof(WCHAR), val_chars * sizeof(WCHAR), valW };
    char buf[1024];
    KEY_VALUE_PARTIAL_INFORMATION *info = (KEY_VALUE_PARTIAL_INFORMATION *)buf;
    ULONG size = sizeof(buf), utf8_size = 0;
    char *out;

    if (NtQueryValueKey(hkey, &nameW, KeyValuePartialInformation, info, size, &size))
        return NULL;
    if (info->Type != REG_SZ || info->DataLength < sizeof(WCHAR))
        return NULL;
    if (RtlUnicodeToUTF8N(NULL, 0, &utf8_size, (const WCHAR *)info->Data, info->DataLength))
        return NULL;
    if (!(out = malloc(utf8_size + 1)))
        return NULL;
    RtlUnicodeToUTF8N(out, utf8_size, &utf8_size, (const WCHAR *)info->Data, info->DataLength);
    out[utf8_size] = '\0';
    if (!out[0])
    {
        free(out);
        return NULL;
    }
    return out;
}

static void wayland_init_app_id(void)
{
    const char *env_id = getenv("OFFICE_WAYLAND_APP_ID");
    char sid_buf[256], sub_buf[384];
    WCHAR pathW[384];
    DWORD_PTR sid_data[(sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE) / sizeof(DWORD_PTR)];
    DWORD i, len = sizeof(sid_data);
    HKEY hkcu = 0, subkey;

    if (env_id && env_id[0])
    {
        process_app_id = strdup(env_id);
        return;
    }

    if (!NtQueryInformationToken(GetCurrentThreadEffectiveToken(), TokenUser, sid_data, len, &len))
    {
        SID *sid = ((TOKEN_USER *)sid_data)->User.Sid;
        int n = snprintf(sid_buf, sizeof(sid_buf), "\\Registry\\User\\S-%u-%u", sid->Revision,
                         MAKELONG(MAKEWORD(sid->IdentifierAuthority.Value[5],
                                           sid->IdentifierAuthority.Value[4]),
                                  MAKEWORD(sid->IdentifierAuthority.Value[3],
                                           sid->IdentifierAuthority.Value[2])));
        for (i = 0; i < sid->SubAuthorityCount && n > 0 && (size_t)n < sizeof(sid_buf); i++)
            n += snprintf(sid_buf + n, sizeof(sid_buf) - n, "-%u", sid->SubAuthority[i]);
        if (n > 0 && (size_t)n < sizeof(sid_buf))
            hkcu = reg_open_subkey(NULL, pathW, ascii_to_wstr(pathW, sid_buf));
    }

    if (hkcu)
    {
        if (process_name)
        {
            snprintf(sub_buf, sizeof(sub_buf), "Software\\Wine\\AppDefaults\\%s\\Wayland Driver", process_name);
            if ((subkey = reg_open_subkey(hkcu, pathW, ascii_to_wstr(pathW, sub_buf))))
            {
                process_app_id = query_reg_utf8(subkey, "AppId");
                NtClose(subkey);
            }
        }
        if (!process_app_id && (subkey = reg_open_subkey(hkcu, pathW, ascii_to_wstr(pathW, "Software\\Wine\\Wayland Driver"))))
        {
            process_app_id = query_reg_utf8(subkey, "AppId");
            NtClose(subkey);
        }
        NtClose(hkcu);
    }

    if (!process_app_id && process_name && getenv("OFFICE_WAYLAND"))
    {
        if (!strcmp(process_name, "winword.exe"))
            process_app_id = strdup("office-for-linux-word");
        else if (!strcmp(process_name, "excel.exe"))
            process_app_id = strdup("office-for-linux-excel");
        else if (!strcmp(process_name, "powerpnt.exe"))
            process_app_id = strdup("office-for-linux-powerpoint");
        else if (!strcmp(process_name, "winecfg.exe"))
            process_app_id = strdup("office-for-linux-settings");
    }
}

static NTSTATUS waylanddrv_unix_init(void *arg)
{
    /* Set the user driver functions now so that they are available during
     * our initialization. We clear them on error. */
    __wine_set_user_driver(&waylanddrv_funcs, WINE_GDI_DRIVER_VERSION);

    wayland_init_process_name();
    wayland_init_app_id();

    if (!wayland_process_init()) goto err;

    return 0;

err:
    __wine_set_user_driver(NULL, WINE_GDI_DRIVER_VERSION);
    return STATUS_UNSUCCESSFUL;
}

static NTSTATUS waylanddrv_unix_read_events(void *arg)
{
    while (wl_display_dispatch_queue(process_wayland.wl_display,
                                     process_wayland.wl_event_queue) != -1)
        continue;
    /* This function only returns on a fatal error, e.g., if our connection
     * to the Wayland server is lost. */
    return STATUS_UNSUCCESSFUL;
}

static NTSTATUS waylanddrv_unix_init_clipboard(void *arg)
{
    /* If the compositor supports zwlr_data_control_manager_v1, we don't need
     * per-process clipboard window and handling, we can use the default clipboard
     * window from the desktop process. */
    if (process_wayland.zwlr_data_control_manager_v1) return STATUS_UNSUCCESSFUL;
    return STATUS_SUCCESS;
}

const unixlib_entry_t __wine_unix_call_funcs[] =
{
    waylanddrv_unix_init,
    waylanddrv_unix_read_events,
    waylanddrv_unix_init_clipboard,
};

C_ASSERT(ARRAYSIZE(__wine_unix_call_funcs) == waylanddrv_unix_func_count);

#ifdef _WIN64

const unixlib_entry_t __wine_unix_call_wow64_funcs[] =
{
    waylanddrv_unix_init,
    waylanddrv_unix_read_events,
    waylanddrv_unix_init_clipboard,
};

C_ASSERT(ARRAYSIZE(__wine_unix_call_wow64_funcs) == waylanddrv_unix_func_count);

#endif /* _WIN64 */
