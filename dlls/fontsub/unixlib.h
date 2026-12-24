/*
 * fontsub unixlib interface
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

#ifndef __WINE_FONTSUB_UNIXLIB_H
#define __WINE_FONTSUB_UNIXLIB_H

#include <stdarg.h>
#include "windef.h"
#include "winbase.h"
#include "winternl.h"
#include "wine/unixlib.h"

struct subset_create_params
{
    ULONGLONG src;
    ULONG src_len;
    ULONG flags;
    ULONG face_index;
    ULONGLONG keep_list;
    ULONG keep_len;
    ULONGLONG handle;
    ULONG out_len;
};

struct subset_read_params
{
    ULONGLONG handle;
    ULONGLONG dst;
    ULONG dst_len;
};

enum fontsub_funcs
{
    unix_subset_create,
    unix_subset_read,
    unix_funcs_count
};

#endif /* __WINE_FONTSUB_UNIXLIB_H */
