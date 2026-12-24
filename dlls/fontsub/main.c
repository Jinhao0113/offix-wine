/*
 * Copyright 2014 Nikolay Sivov for CodeWeavers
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
#include "ntstatus.h"
#include "windef.h"
#include "winbase.h"
#include "winternl.h"
#include "fontsub.h"
#include "unixlib.h"

#include "wine/debug.h"

WINE_DEFAULT_DEBUG_CHANNEL(fontsub);

static BOOL unix_ready = FALSE;

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, void *reserved)
{
    if (reason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hinst);
        unix_ready = !__wine_init_unix_call();
    }
    return TRUE;
}

ULONG __cdecl CreateFontPackage(const unsigned char *src, const ULONG src_len, unsigned char **dest,
    ULONG *dest_len, ULONG *written, const unsigned short flags, const unsigned short face_index,
    const unsigned short format, const unsigned short lang, const unsigned short platform, const unsigned short encoding,
    const unsigned short *keep_list, const unsigned short keep_len, CFP_ALLOCPROC allocproc,
    CFP_REALLOCPROC reallocproc, CFP_FREEPROC freeproc, void *reserved)
{
    TRACE("(%p %lu %p %p %p %#x %u %u %u %u %u %p %u %p %p %p %p)\n", src, src_len, dest, dest_len,
        written, flags, face_index, format, lang, platform, encoding, keep_list, keep_len, allocproc,
        reallocproc, freeproc, reserved);

    if (format != TTFCFP_SUBSET)
        return ERR_GENERIC;

    if (unix_ready && src && src_len && keep_list && keep_len && (flags & TTFCFP_FLAGS_SUBSET))
    {
        struct subset_create_params create_params;
        NTSTATUS status;

        create_params.src = (ULONGLONG)(ULONG_PTR)src;
        create_params.src_len = src_len;
        create_params.flags = flags;
        create_params.face_index = face_index;
        create_params.keep_list = (ULONGLONG)(ULONG_PTR)keep_list;
        create_params.keep_len = keep_len;
        create_params.handle = 0;
        create_params.out_len = 0;

        status = WINE_UNIX_CALL(unix_subset_create, &create_params);
        if (status == STATUS_SUCCESS && create_params.handle && create_params.out_len)
        {
            struct subset_read_params read_params;
            unsigned char *buf = allocproc(create_params.out_len);

            read_params.handle = create_params.handle;
            read_params.dst = (ULONGLONG)(ULONG_PTR)buf;
            read_params.dst_len = buf ? create_params.out_len : 0;

            status = WINE_UNIX_CALL(unix_subset_read, &read_params);
            if (!buf)
                return ERR_MEM;
            if (status == STATUS_SUCCESS)
            {
                *dest = buf;
                *dest_len = create_params.out_len;
                *written = create_params.out_len;
                return NO_ERROR;
            }
            if (freeproc)
                freeproc(buf);
        }
        else
        {
            WARN("font subsetting failed (status=%#lx), falling back to full font copy\n", status);
        }
    }

    *dest = allocproc(src_len);
    if (!*dest)
        return ERR_MEM;

    memcpy(*dest, src, src_len);
    *dest_len = src_len;
    *written = src_len;

    return NO_ERROR;
}
