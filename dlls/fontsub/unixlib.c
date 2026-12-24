/*
 * fontsub HarfBuzz-subset Unix backend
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

#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <dlfcn.h>
#include <pthread.h>

#include "ntstatus.h"
#include "unixlib.h"
#include "fontsub.h"
#include "wine/debug.h"

WINE_DEFAULT_DEBUG_CHANNEL(fontsub);

/* Minimal HarfBuzz / HarfBuzz-subset declarations loaded via dlopen */
typedef struct hb_blob_t hb_blob_t;
typedef struct hb_face_t hb_face_t;
typedef struct hb_set_t hb_set_t;
typedef struct hb_subset_input_t hb_subset_input_t;
typedef uint32_t hb_codepoint_t;
typedef int hb_bool_t;
typedef void (*hb_destroy_func_t)(void *user_data);

#define HB_MEMORY_MODE_READONLY 1
#define HB_SUBSET_FLAGS_RETAIN_GIDS              0x00000002u
#define HB_SUBSET_FLAGS_PASSTHROUGH_UNRECOGNIZED 0x00000020u
#define HB_SUBSET_FLAGS_NOTDEF_OUTLINE           0x00000040u

static pthread_mutex_t hb_init_lock = PTHREAD_MUTEX_INITIALIZER;
static int hb_init_state = 0; /* 0=uninit, 1=ok, -1=failed */
static void *hb_lib = NULL;
static void *hb_subset_lib = NULL;

static hb_blob_t *(*p_hb_blob_create)(const char *data, unsigned int length, int mode, void *user_data, hb_destroy_func_t destroy);
static void (*p_hb_blob_destroy)(hb_blob_t *blob);
static const char *(*p_hb_blob_get_data)(hb_blob_t *blob, unsigned int *length);
static unsigned int (*p_hb_face_count)(hb_blob_t *blob);
static hb_face_t *(*p_hb_face_create)(hb_blob_t *blob, unsigned int index);
static void (*p_hb_face_destroy)(hb_face_t *face);
static hb_blob_t *(*p_hb_face_reference_blob)(hb_face_t *face);
static void (*p_hb_set_add)(hb_set_t *set, hb_codepoint_t codepoint);
static hb_subset_input_t *(*p_hb_subset_input_create_or_fail)(void);
static void (*p_hb_subset_input_destroy)(hb_subset_input_t *input);
static void (*p_hb_subset_input_set_flags)(hb_subset_input_t *input, unsigned int value);
static hb_set_t *(*p_hb_subset_input_glyph_set)(hb_subset_input_t *input);
static hb_set_t *(*p_hb_subset_input_unicode_set)(hb_subset_input_t *input);
static hb_face_t *(*p_hb_subset_or_fail)(hb_face_t *source, const hb_subset_input_t *input);

static int load_harfbuzz_subset(void)
{
    int state;
    pthread_mutex_lock(&hb_init_lock);
    if (hb_init_state != 0)
    {
        state = hb_init_state;
        pthread_mutex_unlock(&hb_init_lock);
        return state == 1;
    }

    hb_subset_lib = dlopen("libharfbuzz-subset.so.0", RTLD_LAZY | RTLD_LOCAL);
    hb_lib = dlopen("libharfbuzz.so.0", RTLD_LAZY | RTLD_LOCAL);
    if (!hb_subset_lib || !hb_lib)
    {
        WARN("libharfbuzz-subset.so.0 or libharfbuzz.so.0 unavailable (%s)\n", dlerror());
        hb_init_state = -1;
        pthread_mutex_unlock(&hb_init_lock);
        return 0;
    }

#define LOAD_SYM(lib, name) \
    do { \
        p_##name = dlsym(lib, #name); \
        if (!p_##name) { \
            WARN("missing symbol %s in harfbuzz\n", #name); \
            hb_init_state = -1; \
            pthread_mutex_unlock(&hb_init_lock); \
            return 0; \
        } \
    } while (0)

    LOAD_SYM(hb_lib, hb_blob_create);
    LOAD_SYM(hb_lib, hb_blob_destroy);
    LOAD_SYM(hb_lib, hb_blob_get_data);
    LOAD_SYM(hb_lib, hb_face_count);
    LOAD_SYM(hb_lib, hb_face_create);
    LOAD_SYM(hb_lib, hb_face_destroy);
    LOAD_SYM(hb_lib, hb_face_reference_blob);
    LOAD_SYM(hb_lib, hb_set_add);
    LOAD_SYM(hb_subset_lib, hb_subset_input_create_or_fail);
    LOAD_SYM(hb_subset_lib, hb_subset_input_destroy);
    LOAD_SYM(hb_subset_lib, hb_subset_input_set_flags);
    LOAD_SYM(hb_subset_lib, hb_subset_input_glyph_set);
    LOAD_SYM(hb_subset_lib, hb_subset_input_unicode_set);
    LOAD_SYM(hb_subset_lib, hb_subset_or_fail);
#undef LOAD_SYM

    hb_init_state = 1;
    pthread_mutex_unlock(&hb_init_lock);
    return 1;
}

static NTSTATUS subset_create(void *args)
{
    struct subset_create_params *params = args;
    const unsigned char *src = (const unsigned char *)(ULONG_PTR)params->src;
    const unsigned short *keep_list = (const unsigned short *)(ULONG_PTR)params->keep_list;
    hb_blob_t *in_blob = NULL, *out_blob = NULL;
    hb_face_t *face = NULL, *subset = NULL;
    hb_subset_input_t *input = NULL;
    hb_set_t *target_set;
    unsigned int idx = 0, count, out_len = 0, i;
    const char *out_data;

    params->handle = 0;
    params->out_len = 0;

    if (!src || !params->src_len || !keep_list || !params->keep_len)
        return STATUS_INVALID_PARAMETER;
    if (!load_harfbuzz_subset())
        return STATUS_DLL_NOT_FOUND;

    in_blob = p_hb_blob_create((const char *)src, params->src_len, HB_MEMORY_MODE_READONLY, NULL, NULL);
    if (!in_blob)
        return STATUS_UNSUCCESSFUL;

    count = p_hb_face_count(in_blob);
    if (params->flags & TTFCFP_FLAGS_TTC)
        idx = params->face_index;
    if (count > 0 && idx >= count)
        idx = 0;

    face = p_hb_face_create(in_blob, idx);
    p_hb_blob_destroy(in_blob);
    if (!face)
        return STATUS_UNSUCCESSFUL;

    input = p_hb_subset_input_create_or_fail();
    if (!input)
    {
        p_hb_face_destroy(face);
        return STATUS_NO_MEMORY;
    }

    p_hb_subset_input_set_flags(input,
        HB_SUBSET_FLAGS_RETAIN_GIDS |
        HB_SUBSET_FLAGS_NOTDEF_OUTLINE |
        HB_SUBSET_FLAGS_PASSTHROUGH_UNRECOGNIZED);

    if (params->flags & TTFCFP_FLAGS_GLYPHLIST)
    {
        target_set = p_hb_subset_input_glyph_set(input);
        p_hb_set_add(target_set, 0); /* always keep .notdef */
    }
    else
    {
        target_set = p_hb_subset_input_unicode_set(input);
    }

    for (i = 0; i < params->keep_len; i++)
        p_hb_set_add(target_set, keep_list[i]);

    subset = p_hb_subset_or_fail(face, input);
    p_hb_subset_input_destroy(input);
    p_hb_face_destroy(face);
    if (!subset)
        return STATUS_UNSUCCESSFUL;

    out_blob = p_hb_face_reference_blob(subset);
    p_hb_face_destroy(subset);
    if (!out_blob)
        return STATUS_UNSUCCESSFUL;

    out_data = p_hb_blob_get_data(out_blob, &out_len);
    if (!out_data || !out_len)
    {
        p_hb_blob_destroy(out_blob);
        return STATUS_UNSUCCESSFUL;
    }

    TRACE("subsetted %u -> %u bytes (flags=%#x keep=%u glyphlist=%d)\n",
          (unsigned int)params->src_len, out_len, (unsigned int)params->flags,
          (unsigned int)params->keep_len, !!(params->flags & TTFCFP_FLAGS_GLYPHLIST));

    params->handle = (ULONGLONG)(ULONG_PTR)out_blob;
    params->out_len = out_len;
    return STATUS_SUCCESS;
}

static NTSTATUS subset_read(void *args)
{
    struct subset_read_params *params = args;
    hb_blob_t *out_blob = (hb_blob_t *)(ULONG_PTR)params->handle;
    unsigned char *dst = (unsigned char *)(ULONG_PTR)params->dst;
    unsigned int out_len = 0;
    const char *out_data;

    if (!out_blob)
        return STATUS_INVALID_PARAMETER;

    out_data = p_hb_blob_get_data(out_blob, &out_len);
    if (dst && out_data && params->dst_len >= out_len)
        memcpy(dst, out_data, out_len);

    p_hb_blob_destroy(out_blob);
    return (dst && out_data && params->dst_len >= out_len) ? STATUS_SUCCESS : STATUS_BUFFER_TOO_SMALL;
}

const unixlib_entry_t __wine_unix_call_funcs[] =
{
    subset_create,
    subset_read,
};

C_ASSERT(ARRAYSIZE(__wine_unix_call_funcs) == unix_funcs_count);

#ifdef _WIN64
const unixlib_entry_t __wine_unix_call_wow64_funcs[] =
{
    subset_create,
    subset_read,
};

C_ASSERT(ARRAYSIZE(__wine_unix_call_wow64_funcs) == unix_funcs_count);
#endif
