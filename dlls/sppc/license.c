/*
 * Software Licensing Client license file storage.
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

#define COBJMACROS
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <wctype.h>
#include "windef.h"
#include "winbase.h"
#include "winreg.h"
#include "ole2.h"
#include "shlwapi.h"
#include "bcrypt.h"
#include "initguid.h"
#include "xmllite.h"
#include "slpublic.h"
#include "slerror.h"
#include "wine/debug.h"
#include "wine/list.h"
#include "sppc_private.h"

WINE_DEFAULT_DEBUG_CHANNEL(slc);

static const WCHAR store_path[] = L"Software\\Wine\\Sppc\\Licenses";
static SRWLOCK contexts_lock = SRWLOCK_INIT;
static struct list contexts = LIST_INIT(contexts);
static ULONG_PTR next_id;

struct sl_context
{
    struct list entry;
    HSLC id;
};

static struct sl_context *find_context(HSLC id)
{
    struct sl_context *ctx;
    LIST_FOR_EACH_ENTRY(ctx, &contexts, struct sl_context, entry)
        if (id == ctx->id) return ctx;
    return NULL;
}

BOOL sppc_valid_context(HSLC id)
{
    BOOL ret;
    AcquireSRWLockShared(&contexts_lock);
    ret = find_context(id) != NULL;
    ReleaseSRWLockShared(&contexts_lock);
    return ret;
}

HRESULT WINAPI SLOpen(HSLC *handle)
{
    struct sl_context *ctx;

    if (!handle) return E_INVALIDARG;
    if (!(ctx = malloc(sizeof(*ctx)))) return E_OUTOFMEMORY;
    AcquireSRWLockExclusive(&contexts_lock);
    do ctx->id = (HSLC)++next_id;
    while (!ctx->id || find_context(ctx->id));
    list_add_tail(&contexts, &ctx->entry);
    *handle = ctx->id;
    ReleaseSRWLockExclusive(&contexts_lock);
    return S_OK;
}

HRESULT WINAPI SLClose(HSLC handle)
{
    struct sl_context *ctx;

    if (!handle) return S_OK;
    AcquireSRWLockExclusive(&contexts_lock);
    ctx = find_context(handle);
    if (ctx) list_remove(&ctx->entry);
    ReleaseSRWLockExclusive(&contexts_lock);
    if (!ctx) return E_INVALIDARG;
    sppc_release_handle_policies(handle);
    free(ctx);
    return S_OK;
}

/* Windows uses the first 16 bytes of the SHA-256 of the original file,
 * including the BOM. The file ID is distinct from each XML licenseId. */
static HRESULT file_id(const BYTE *data, UINT size, SLID *id)
{
    BYTE hash[32];
    NTSTATUS status;

    status = BCryptHash(BCRYPT_SHA256_ALG_HANDLE, NULL, 0, (BYTE *)data, size, hash, sizeof(hash));
    if (status) return HRESULT_FROM_NT(status);
    memcpy(id, hash, sizeof(*id));
    return S_OK;
}

static BOOL is_element(IXmlReader *reader, const WCHAR *ns, const WCHAR *name)
{
    const WCHAR *str;

    return IXmlReader_GetLocalName(reader, &str, NULL) == S_OK && !wcscmp(str, name) &&
           IXmlReader_GetNamespaceUri(reader, &str, NULL) == S_OK && !wcscmp(str, ns);
}

struct id_list
{
    UINT count, capacity;
    SLID *ids;
};

static HRESULT add_id(struct id_list *list, const SLID *id)
{
    SLID *ids;
    UINT capacity;

    if (list->count == list->capacity)
    {
        capacity = list->capacity ? list->capacity * 2 : 4;
        if (capacity < list->capacity || capacity > ~(SIZE_T)0 / sizeof(*ids)) return E_OUTOFMEMORY;
        if (!(ids = LocalAlloc(LMEM_FIXED, capacity * sizeof(*ids)))) return E_OUTOFMEMORY;
        if (list->count) memcpy(ids, list->ids, list->count * sizeof(*ids));
        LocalFree(list->ids);
        list->ids = ids;
        list->capacity = capacity;
    }
    list->ids[list->count++] = *id;
    return S_OK;
}

struct property
{
    const SLID *id;
    const WCHAR *name;
    WCHAR *value;
};

static BOOL match_property(IXmlReader *reader, UINT depth, const WCHAR *name)
{
    static const WCHAR tm[] = L"http://www.microsoft.com/DRM/XrML2/TM/v2";
    static const WCHAR rel[] = L"urn:mpeg:mpeg21:2003:01-REL-R-NS";
    const WCHAR *str;
    BOOL match;

    if (depth == 1 && !wcsicmp(name, L"Description")) return is_element(reader, rel, L"title");
    if (depth != 4 || !is_element(reader, tm, L"infoStr")) return FALSE;
    if (IXmlReader_MoveToAttributeByName(reader, L"name", NULL) != S_OK) return FALSE;
    match = IXmlReader_GetValue(reader, &str, NULL) == S_OK &&
            ((!wcsicmp(name, L"LicenseType") && !wcscmp(str, L"licenseType")) ||
             (!wcsicmp(name, L"productSkuId") && !wcscmp(str, L"productSkuId")) ||
             (!wcsicmp(name, L"Version") && !wcscmp(str, L"licenseVersion")));
    IXmlReader_MoveToElement(reader);
    return match;
}

/* Check the XrML container before storing opaque bytes. This is not a
 * signature verification or a decision to grant a licensing right. */
static HRESULT parse_container(const BYTE *data, UINT size, struct id_list *list, struct property *prop)
{
    static const WCHAR rel[] = L"urn:mpeg:mpeg21:2003:01-REL-R-NS";
    static const WCHAR ds[] = L"http://www.w3.org/2000/09/xmldsig#";
    BOOL group = FALSE, found = FALSE, signature = FALSE;
    const WCHAR *str;
    SLID license = {0};
    IXmlReader *reader;
    XmlNodeType type;
    IStream *stream;
    HRESULT hr;
    UINT depth, len;

    if (!(stream = SHCreateMemStream(data, size))) return E_OUTOFMEMORY;
    hr = CreateXmlReader(&IID_IXmlReader, (void **)&reader, NULL);
    if (SUCCEEDED(hr))
    {
        hr = IXmlReader_SetInput(reader, (IUnknown *)stream);
        while (hr == S_OK && (hr = IXmlReader_Read(reader, &type)) == S_OK)
        {
            if (type != XmlNodeType_Element && type != XmlNodeType_EndElement) continue;
            if (IXmlReader_GetDepth(reader, &depth) != S_OK) break;
            if (type == XmlNodeType_EndElement)
            {
                if (depth == group && !signature) break;
                continue;
            }
            if (!depth && is_element(reader, rel, L"licenseGroup"))
            {
                group = TRUE;
                continue;
            }
            if (depth == group)
            {
                if (!is_element(reader, rel, L"license") || IXmlReader_IsEmptyElement(reader)) break;
                if (IXmlReader_MoveToAttributeByName(reader, L"licenseId", NULL) != S_OK) break;
                if (IXmlReader_GetValue(reader, &str, NULL) != S_OK ||
                    wcslen(str) != 38 || str[0] != '{' || FAILED(CLSIDFromString(str, &license))) break;
                if (list && FAILED(hr = add_id(list, &license))) break;
                IXmlReader_MoveToElement(reader);
                found = TRUE;
                signature = FALSE;
            }
            else if (prop && !prop->value && IsEqualGUID(prop->id, &license) &&
                     match_property(reader, depth - group, prop->name) && !IXmlReader_IsEmptyElement(reader))
            {
                if (IXmlReader_Read(reader, &type) != S_OK || type != XmlNodeType_Text ||
                    IXmlReader_GetValue(reader, &str, &len) != S_OK) break;
                if (!(prop->value = LocalAlloc(LMEM_FIXED, (len + 1) * sizeof(WCHAR))))
                {
                    hr = E_OUTOFMEMORY;
                    break;
                }
                memcpy(prop->value, str, (len + 1) * sizeof(WCHAR));
            }
            else if (is_element(reader, ds, L"SignatureValue") && !IXmlReader_IsEmptyElement(reader))
                signature = TRUE;
        }
        IXmlReader_Release(reader);
        if (hr != E_OUTOFMEMORY)
            hr = hr == S_FALSE && found && signature ? S_OK : SL_E_INVALID_LICENSE;
    }
    IStream_Release(stream);
    return hr;
}

static HRESULT store_error(LONG err)
{
    if (err == ERROR_FILE_NOT_FOUND || err == ERROR_PATH_NOT_FOUND) return SL_E_LICENSE_FILE_NOT_INSTALLED;
    if (err == ERROR_ACCESS_DENIED) return SL_E_LUA_ACCESSDENIED;
    return HRESULT_FROM_WIN32(err);
}

HRESULT WINAPI SLInstallLicense(HSLC handle, UINT size, const BYTE *data, SLID *id)
{
    WCHAR name[39];
    SLID file;
    HRESULT hr;
    LONG err;
    HKEY key;

    if (!sppc_valid_context(handle) || !data || !size || !id) return E_INVALIDARG;
    if (FAILED(hr = parse_container(data, size, NULL, NULL))) return hr;
    if (FAILED(hr = file_id(data, size, &file))) return hr;
    StringFromGUID2(&file, name, ARRAY_SIZE(name));
    TRACE("store %s, %u bytes\n", debugstr_w(name), size);
    err = RegCreateKeyExW(HKEY_LOCAL_MACHINE, store_path, 0, NULL, 0,
                          KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &key, NULL);
    if (err) return store_error(err);
    err = RegSetValueExW(key, name, 0, REG_BINARY, data, size);
    RegCloseKey(key);
    if (!err) *id = file;
    return store_error(err);
}

HRESULT WINAPI SLGetLicense(HSLC handle, const SLID *id, UINT *size, BYTE **data)
{
    WCHAR name[39];
    DWORD len, type;
    BYTE *buf = NULL;
    SLID actual;
    HRESULT hr;
    HKEY key;
    LONG err;

    if (!sppc_valid_context(handle) || !id || !size || !data) return E_INVALIDARG;
    StringFromGUID2(id, name, ARRAY_SIZE(name));
    err = RegOpenKeyExW(HKEY_LOCAL_MACHINE, store_path, 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key);
    if (err) return store_error(err);
    err = RegQueryValueExW(key, name, NULL, &type, NULL, &len);
    if (!err && (!len || type != REG_BINARY)) err = ERROR_INVALID_DATA;
    if (!err && !(buf = LocalAlloc(LMEM_FIXED, len))) err = ERROR_OUTOFMEMORY;
    if (!err) err = RegQueryValueExW(key, name, NULL, &type, buf, &len);
    RegCloseKey(key);
    hr = store_error(err);
    if (SUCCEEDED(hr) && SUCCEEDED(hr = file_id(buf, len, &actual)) &&
        (type != REG_BINARY || !IsEqualGUID(id, &actual))) hr = SL_E_INVALID_LICENSE;
    if (FAILED(hr))
    {
        LocalFree(buf);
        return hr;
    }
    *data = buf;
    *size = len;
    return S_OK;
}

HRESULT WINAPI SLGetLicenseFileId(HSLC handle, UINT size, const BYTE *data, SLID *id)
{
    BYTE *stored;
    UINT len;
    SLID file;
    HRESULT hr;

    if (!sppc_valid_context(handle) || !data || !size || !id) return E_INVALIDARG;
    if (FAILED(hr = file_id(data, size, &file))) return hr;
    if (FAILED(hr = SLGetLicense(handle, &file, &len, &stored))) return hr;
    if (len != size || memcmp(stored, data, size)) hr = SL_E_LICENSE_FILE_NOT_INSTALLED;
    else *id = file;
    LocalFree(stored);
    return hr;
}

HRESULT WINAPI SLUninstallLicense(HSLC handle, const SLID *id)
{
    WCHAR name[39];
    HKEY key;
    LONG err;

    if (!sppc_valid_context(handle) || !id) return E_INVALIDARG;
    StringFromGUID2(id, name, ARRAY_SIZE(name));
    err = RegOpenKeyExW(HKEY_LOCAL_MACHINE, store_path, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, &key);
    if (err) return store_error(err);
    err = RegDeleteValueW(key, name);
    RegCloseKey(key);
    return store_error(err);
}

static HRESULT get_license_ids(HSLC handle, const SLID *file, struct id_list *result)
{
    BYTE *data;
    UINT size;
    HRESULT hr;

    hr = SLGetLicense(handle, file, &size, &data);
    if (hr == SL_E_LICENSE_FILE_NOT_INSTALLED) return SL_E_VALUE_NOT_FOUND;
    if (FAILED(hr)) return hr;
    hr = parse_container(data, size, result, NULL);
    LocalFree(data);
    return hr;
}

static HRESULT get_file_ids(HSLC handle, const SLID *license, struct id_list *result)
{
    WCHAR name[39];
    DWORD index, len;
    HRESULT hr = S_OK;
    HKEY key;
    LONG err;
    SLID file;
    UINT i;

    err = RegOpenKeyExW(HKEY_LOCAL_MACHINE, store_path, 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key);
    if (err == ERROR_FILE_NOT_FOUND) return SL_E_VALUE_NOT_FOUND;
    if (err) return store_error(err);
    for (index = 0; ; index++)
    {
        struct id_list list = {0};

        len = ARRAY_SIZE(name);
        err = RegEnumValueW(key, index, name, &len, NULL, NULL, NULL, NULL);
        if (err == ERROR_NO_MORE_ITEMS) break;
        if (err == ERROR_MORE_DATA) continue;
        if (err)
        {
            hr = store_error(err);
            break;
        }
        if (len != 38 || name[0] != '{' || FAILED(CLSIDFromString(name, &file))) continue;
        hr = get_license_ids(handle, &file, &list);
        if (hr == SL_E_VALUE_NOT_FOUND) hr = S_OK; /* removed while enumerating */
        for (i = 0; SUCCEEDED(hr) && i < list.count; i++)
        {
            if (!IsEqualGUID(license, list.ids + i)) continue;
            hr = add_id(result, &file);
            break;
        }
        LocalFree(list.ids);
        if (FAILED(hr)) break;
    }
    RegCloseKey(key);
    return hr;
}

HRESULT WINAPI SLGetSLIDList(HSLC handle, SLIDTYPE query_type, const SLID *query,
                             SLIDTYPE return_type, UINT *count, SLID **ids)
{
    struct id_list list = {0};
    HRESULT hr;

    TRACE("query %u %s -> %u\n", query_type, debugstr_guid(query), return_type);
    if (!sppc_valid_context(handle) || !count || !ids || (UINT)query_type >= SL_ID_LAST ||
        (UINT)return_type >= SL_ID_LAST) return E_INVALIDARG;
    *count = 0;
    *ids = NULL;
    if (query_type == SL_ID_LICENSE_FILE && return_type == SL_ID_LICENSE)
        hr = query ? get_license_ids(handle, query, &list) : E_INVALIDARG;
    else if (query_type == SL_ID_LICENSE && return_type == SL_ID_LICENSE_FILE)
        hr = query ? get_file_ids(handle, query, &list) : E_INVALIDARG;
    else
        return sppc_get_slid_list_ext(query_type, query, return_type, count, ids);
    if (FAILED(hr) || !list.count)
    {
        LocalFree(list.ids);
        return FAILED(hr) ? hr : SL_E_VALUE_NOT_FOUND;
    }
    *count = list.count;
    *ids = list.ids;
    return S_OK;
}

HRESULT WINAPI SLGetLicenseInformation(HSLC handle, const SLID *license, LPCWSTR name,
                                       SLDATATYPE *type, UINT *size, BYTE **data)
{
    struct property prop = {license, name, NULL};
    struct id_list files = {0};
    BYTE *blob;
    UINT len;
    HRESULT hr;

    if (!sppc_valid_context(handle) || !license || !name || !size || !data) return E_INVALIDARG;
    TRACE("%s, %s\n", debugstr_guid(license), debugstr_w(name));
    hr = get_file_ids(handle, license, &files);
    if (SUCCEEDED(hr) && !files.count) hr = SL_E_VALUE_NOT_FOUND;
    if (SUCCEEDED(hr) && SUCCEEDED(hr = SLGetLicense(handle, files.ids, &len, &blob)))
    {
        hr = parse_container(blob, len, NULL, &prop);
        LocalFree(blob);
    }
    LocalFree(files.ids);
    if (FAILED(hr) || !prop.value)
    {
        LocalFree(prop.value);
        return FAILED(hr) ? hr : SL_E_VALUE_NOT_FOUND;
    }
    if (!wcsicmp(name, L"productSkuId"))
    {
        SLID sku;
        WCHAR guid[39];
        UINT i;

        if (wcslen(prop.value) != 38 || prop.value[0] != '{' || FAILED(CLSIDFromString(prop.value, &sku)))
        {
            LocalFree(prop.value);
            return SL_E_INVALID_LICENSE;
        }
        StringFromGUID2(&sku, guid, ARRAY_SIZE(guid));
        for (i = 0; i < 36; ++i) prop.value[i] = towlower(guid[i + 1]);
        prop.value[i] = 0;
    }
    if (type) *type = SL_DATA_SZ;
    *size = (wcslen(prop.value) + 1) * sizeof(WCHAR);
    *data = (BYTE *)prop.value;
    return S_OK;
}
