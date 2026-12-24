/* WinRT Windows.Web.Http.Filters.HttpBaseProtocolFilter stub implementation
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

#include "private.h"
#include "wine/debug.h"

WINE_DEFAULT_DEBUG_CHANNEL(web);

static const IID IID_IHttpFilter_local =
    {0xa4cb6dd5, 0x0902, 0x439e, {0xbf, 0xd7, 0xe1, 0x25, 0x52, 0xb1, 0x65, 0xce}};
static const IID IID_IHttpBaseProtocolFilter_local =
    {0x71c89b09, 0xe131, 0x4b54, {0xa5, 0x3c, 0xeb, 0x43, 0xff, 0x37, 0xe9, 0xbb}};
static const IID IID_IHttpCacheControl_local =
    {0xc77e1cb4, 0x3cea, 0x4eb5, {0xac, 0x85, 0x04, 0xe1, 0x86, 0xe6, 0x3a, 0xb7}};

typedef struct IHttpCacheControl_stub IHttpCacheControl_stub;
typedef struct IHttpCacheControl_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IHttpCacheControl_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpCacheControl_stub *);
    ULONG   (WINAPI *Release)(IHttpCacheControl_stub *);
    HRESULT (WINAPI *GetIids)(IHttpCacheControl_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpCacheControl_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpCacheControl_stub *, TrustLevel *);
    HRESULT (WINAPI *get_ReadBehavior)(IHttpCacheControl_stub *, INT32 *);
    HRESULT (WINAPI *put_ReadBehavior)(IHttpCacheControl_stub *, INT32);
    HRESULT (WINAPI *get_WriteBehavior)(IHttpCacheControl_stub *, INT32 *);
    HRESULT (WINAPI *put_WriteBehavior)(IHttpCacheControl_stub *, INT32);
} IHttpCacheControl_stubVtbl;

struct IHttpCacheControl_stub
{
    const IHttpCacheControl_stubVtbl *lpVtbl;
};

typedef struct IHttpFilter_stub IHttpFilter_stub;
typedef struct IHttpFilter_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IHttpFilter_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpFilter_stub *);
    ULONG   (WINAPI *Release)(IHttpFilter_stub *);
    HRESULT (WINAPI *GetIids)(IHttpFilter_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpFilter_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpFilter_stub *, TrustLevel *);
    HRESULT (WINAPI *SendRequestAsync)(IHttpFilter_stub *, void *, void **);
} IHttpFilter_stubVtbl;

struct IHttpFilter_stub
{
    const IHttpFilter_stubVtbl *lpVtbl;
};

typedef struct IHttpBaseProtocolFilter_stub IHttpBaseProtocolFilter_stub;
typedef struct IHttpBaseProtocolFilter_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IHttpBaseProtocolFilter_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpBaseProtocolFilter_stub *);
    ULONG   (WINAPI *Release)(IHttpBaseProtocolFilter_stub *);
    HRESULT (WINAPI *GetIids)(IHttpBaseProtocolFilter_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpBaseProtocolFilter_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpBaseProtocolFilter_stub *, TrustLevel *);
    HRESULT (WINAPI *get_AllowAutoRedirect)(IHttpBaseProtocolFilter_stub *, boolean *);
    HRESULT (WINAPI *put_AllowAutoRedirect)(IHttpBaseProtocolFilter_stub *, boolean);
    HRESULT (WINAPI *get_AllowUI)(IHttpBaseProtocolFilter_stub *, boolean *);
    HRESULT (WINAPI *put_AllowUI)(IHttpBaseProtocolFilter_stub *, boolean);
    HRESULT (WINAPI *get_AutomaticDecompression)(IHttpBaseProtocolFilter_stub *, boolean *);
    HRESULT (WINAPI *put_AutomaticDecompression)(IHttpBaseProtocolFilter_stub *, boolean);
    HRESULT (WINAPI *get_CacheControl)(IHttpBaseProtocolFilter_stub *, IHttpCacheControl_stub **);
    HRESULT (WINAPI *get_CookieManager)(IHttpBaseProtocolFilter_stub *, void **);
    HRESULT (WINAPI *get_ClientCertificate)(IHttpBaseProtocolFilter_stub *, void **);
    HRESULT (WINAPI *put_ClientCertificate)(IHttpBaseProtocolFilter_stub *, void *);
    HRESULT (WINAPI *get_IgnorableServerCertificateErrors)(IHttpBaseProtocolFilter_stub *, void **);
    HRESULT (WINAPI *get_MaxConnectionsPerServer)(IHttpBaseProtocolFilter_stub *, UINT32 *);
    HRESULT (WINAPI *put_MaxConnectionsPerServer)(IHttpBaseProtocolFilter_stub *, UINT32);
    HRESULT (WINAPI *get_ProxyCredential)(IHttpBaseProtocolFilter_stub *, void **);
    HRESULT (WINAPI *put_ProxyCredential)(IHttpBaseProtocolFilter_stub *, void *);
    HRESULT (WINAPI *get_ServerCredential)(IHttpBaseProtocolFilter_stub *, void **);
    HRESULT (WINAPI *put_ServerCredential)(IHttpBaseProtocolFilter_stub *, void *);
    HRESULT (WINAPI *get_UseProxy)(IHttpBaseProtocolFilter_stub *, boolean *);
    HRESULT (WINAPI *put_UseProxy)(IHttpBaseProtocolFilter_stub *, boolean);
    HRESULT (WINAPI *add_ServerCustomValidationRequested)(IHttpBaseProtocolFilter_stub *, void *, EventRegistrationToken *);
    HRESULT (WINAPI *remove_ServerCustomValidationRequested)(IHttpBaseProtocolFilter_stub *, EventRegistrationToken);
} IHttpBaseProtocolFilter_stubVtbl;

struct IHttpBaseProtocolFilter_stub
{
    const IHttpBaseProtocolFilter_stubVtbl *lpVtbl;
};

struct http_cache_control
{
    IHttpCacheControl_stub IHttpCacheControl_iface;
    LONG ref;
    INT32 read_behavior;
    INT32 write_behavior;
};

struct http_base_protocol_filter
{
    IHttpBaseProtocolFilter_stub IHttpBaseProtocolFilter_iface;
    IHttpFilter_stub IHttpFilter_iface;
    IClosable IClosable_iface;
    LONG ref;
    boolean allow_auto_redirect;
    boolean allow_ui;
    boolean automatic_decompression;
    boolean use_proxy;
    UINT32 max_connections_per_server;
    struct http_cache_control *cache_control;
};

static inline struct http_cache_control *impl_from_IHttpCacheControl(IHttpCacheControl_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_cache_control, IHttpCacheControl_iface);
}

static HRESULT WINAPI cache_QueryInterface(IHttpCacheControl_stub *iface, REFIID iid, void **out)
{
    struct http_cache_control *impl = impl_from_IHttpCacheControl(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IHttpCacheControl_local))
    {
        *out = &impl->IHttpCacheControl_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI cache_AddRef(IHttpCacheControl_stub *iface)
{
    struct http_cache_control *impl = impl_from_IHttpCacheControl(iface);
    return InterlockedIncrement(&impl->ref);
}

static ULONG WINAPI cache_Release(IHttpCacheControl_stub *iface)
{
    struct http_cache_control *impl = impl_from_IHttpCacheControl(iface);
    ULONG ref = InterlockedDecrement(&impl->ref);
    if (!ref) free(impl);
    return ref;
}

static HRESULT WINAPI cache_GetIids(IHttpCacheControl_stub *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI cache_GetRuntimeClassName(IHttpCacheControl_stub *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI cache_GetTrustLevel(IHttpCacheControl_stub *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI cache_get_ReadBehavior(IHttpCacheControl_stub *iface, INT32 *value)
{
    struct http_cache_control *impl = impl_from_IHttpCacheControl(iface);
    TRACE("iface %p, value %p.\n", iface, value);
    if (!value) return E_POINTER;
    *value = impl->read_behavior;
    return S_OK;
}

static HRESULT WINAPI cache_put_ReadBehavior(IHttpCacheControl_stub *iface, INT32 value)
{
    struct http_cache_control *impl = impl_from_IHttpCacheControl(iface);
    TRACE("iface %p, value %d.\n", iface, value);
    impl->read_behavior = value;
    return S_OK;
}

static HRESULT WINAPI cache_get_WriteBehavior(IHttpCacheControl_stub *iface, INT32 *value)
{
    struct http_cache_control *impl = impl_from_IHttpCacheControl(iface);
    TRACE("iface %p, value %p.\n", iface, value);
    if (!value) return E_POINTER;
    *value = impl->write_behavior;
    return S_OK;
}

static HRESULT WINAPI cache_put_WriteBehavior(IHttpCacheControl_stub *iface, INT32 value)
{
    struct http_cache_control *impl = impl_from_IHttpCacheControl(iface);
    TRACE("iface %p, value %d.\n", iface, value);
    impl->write_behavior = value;
    return S_OK;
}

static const IHttpCacheControl_stubVtbl cache_control_vtbl =
{
    cache_QueryInterface,
    cache_AddRef,
    cache_Release,
    cache_GetIids,
    cache_GetRuntimeClassName,
    cache_GetTrustLevel,
    cache_get_ReadBehavior,
    cache_put_ReadBehavior,
    cache_get_WriteBehavior,
    cache_put_WriteBehavior,
};

static inline struct http_base_protocol_filter *impl_from_IHttpBaseProtocolFilter(IHttpBaseProtocolFilter_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_base_protocol_filter, IHttpBaseProtocolFilter_iface);
}

static HRESULT WINAPI bpf_QueryInterface(IHttpBaseProtocolFilter_stub *iface, REFIID iid, void **out)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IHttpBaseProtocolFilter_local))
    {
        *out = &impl->IHttpBaseProtocolFilter_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    if (IsEqualGUID(iid, &IID_IHttpFilter_local))
    {
        *out = &impl->IHttpFilter_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    if (IsEqualGUID(iid, &IID_IClosable))
    {
        *out = &impl->IClosable_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI bpf_AddRef(IHttpBaseProtocolFilter_stub *iface)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    return InterlockedIncrement(&impl->ref);
}

static ULONG WINAPI bpf_Release(IHttpBaseProtocolFilter_stub *iface)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    ULONG ref = InterlockedDecrement(&impl->ref);
    if (!ref)
    {
        if (impl->cache_control)
            cache_Release(&impl->cache_control->IHttpCacheControl_iface);
        free(impl);
    }
    return ref;
}

static HRESULT WINAPI bpf_GetIids(IHttpBaseProtocolFilter_stub *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI bpf_GetRuntimeClassName(IHttpBaseProtocolFilter_stub *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI bpf_GetTrustLevel(IHttpBaseProtocolFilter_stub *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI bpf_get_AllowAutoRedirect(IHttpBaseProtocolFilter_stub *iface, boolean *value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    if (!value) return E_POINTER;
    *value = impl->allow_auto_redirect;
    return S_OK;
}

static HRESULT WINAPI bpf_put_AllowAutoRedirect(IHttpBaseProtocolFilter_stub *iface, boolean value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    impl->allow_auto_redirect = value;
    return S_OK;
}

static HRESULT WINAPI bpf_get_AllowUI(IHttpBaseProtocolFilter_stub *iface, boolean *value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    if (!value) return E_POINTER;
    *value = impl->allow_ui;
    return S_OK;
}

static HRESULT WINAPI bpf_put_AllowUI(IHttpBaseProtocolFilter_stub *iface, boolean value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    impl->allow_ui = value;
    return S_OK;
}

static HRESULT WINAPI bpf_get_AutomaticDecompression(IHttpBaseProtocolFilter_stub *iface, boolean *value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    if (!value) return E_POINTER;
    *value = impl->automatic_decompression;
    return S_OK;
}

static HRESULT WINAPI bpf_put_AutomaticDecompression(IHttpBaseProtocolFilter_stub *iface, boolean value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    impl->automatic_decompression = value;
    return S_OK;
}

static HRESULT WINAPI bpf_get_CacheControl(IHttpBaseProtocolFilter_stub *iface, IHttpCacheControl_stub **value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    TRACE("iface %p, value %p.\n", iface, value);
    if (!value) return E_POINTER;
    cache_AddRef(&impl->cache_control->IHttpCacheControl_iface);
    *value = &impl->cache_control->IHttpCacheControl_iface;
    return S_OK;
}

static HRESULT WINAPI bpf_get_CookieManager(IHttpBaseProtocolFilter_stub *iface, void **value)
{
    FIXME("iface %p, value %p stub!\n", iface, value);
    if (value) *value = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI bpf_get_ClientCertificate(IHttpBaseProtocolFilter_stub *iface, void **value)
{
    FIXME("iface %p, value %p stub!\n", iface, value);
    if (value) *value = NULL;
    return S_OK;
}

static HRESULT WINAPI bpf_put_ClientCertificate(IHttpBaseProtocolFilter_stub *iface, void *value)
{
    FIXME("iface %p, value %p stub!\n", iface, value);
    return S_OK;
}

static HRESULT WINAPI bpf_get_IgnorableServerCertificateErrors(IHttpBaseProtocolFilter_stub *iface, void **value)
{
    FIXME("iface %p, value %p stub!\n", iface, value);
    if (value) *value = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI bpf_get_MaxConnectionsPerServer(IHttpBaseProtocolFilter_stub *iface, UINT32 *value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    if (!value) return E_POINTER;
    *value = impl->max_connections_per_server;
    return S_OK;
}

static HRESULT WINAPI bpf_put_MaxConnectionsPerServer(IHttpBaseProtocolFilter_stub *iface, UINT32 value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    impl->max_connections_per_server = value;
    return S_OK;
}

static HRESULT WINAPI bpf_get_ProxyCredential(IHttpBaseProtocolFilter_stub *iface, void **value)
{
    FIXME("iface %p, value %p stub!\n", iface, value);
    if (value) *value = NULL;
    return S_OK;
}

static HRESULT WINAPI bpf_put_ProxyCredential(IHttpBaseProtocolFilter_stub *iface, void *value)
{
    FIXME("iface %p, value %p stub!\n", iface, value);
    return S_OK;
}

static HRESULT WINAPI bpf_get_ServerCredential(IHttpBaseProtocolFilter_stub *iface, void **value)
{
    FIXME("iface %p, value %p stub!\n", iface, value);
    if (value) *value = NULL;
    return S_OK;
}

static HRESULT WINAPI bpf_put_ServerCredential(IHttpBaseProtocolFilter_stub *iface, void *value)
{
    FIXME("iface %p, value %p stub!\n", iface, value);
    return S_OK;
}

static HRESULT WINAPI bpf_get_UseProxy(IHttpBaseProtocolFilter_stub *iface, boolean *value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    if (!value) return E_POINTER;
    *value = impl->use_proxy;
    return S_OK;
}

static HRESULT WINAPI bpf_put_UseProxy(IHttpBaseProtocolFilter_stub *iface, boolean value)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpBaseProtocolFilter(iface);
    impl->use_proxy = value;
    return S_OK;
}

static HRESULT WINAPI bpf_add_ServerCustomValidationRequested(IHttpBaseProtocolFilter_stub *iface, void *handler, EventRegistrationToken *token)
{
    FIXME("iface %p, handler %p, token %p stub!\n", iface, handler, token);
    if (token) token->value = 0;
    return S_OK;
}

static HRESULT WINAPI bpf_remove_ServerCustomValidationRequested(IHttpBaseProtocolFilter_stub *iface, EventRegistrationToken token)
{
    FIXME("iface %p, token %I64d stub!\n", iface, token.value);
    return S_OK;
}

static const IHttpBaseProtocolFilter_stubVtbl bpf_vtbl =
{
    bpf_QueryInterface,
    bpf_AddRef,
    bpf_Release,
    bpf_GetIids,
    bpf_GetRuntimeClassName,
    bpf_GetTrustLevel,
    bpf_get_AllowAutoRedirect,
    bpf_put_AllowAutoRedirect,
    bpf_get_AllowUI,
    bpf_put_AllowUI,
    bpf_get_AutomaticDecompression,
    bpf_put_AutomaticDecompression,
    bpf_get_CacheControl,
    bpf_get_CookieManager,
    bpf_get_ClientCertificate,
    bpf_put_ClientCertificate,
    bpf_get_IgnorableServerCertificateErrors,
    bpf_get_MaxConnectionsPerServer,
    bpf_put_MaxConnectionsPerServer,
    bpf_get_ProxyCredential,
    bpf_put_ProxyCredential,
    bpf_get_ServerCredential,
    bpf_put_ServerCredential,
    bpf_get_UseProxy,
    bpf_put_UseProxy,
    bpf_add_ServerCustomValidationRequested,
    bpf_remove_ServerCustomValidationRequested,
};

static inline struct http_base_protocol_filter *impl_from_IHttpFilter(IHttpFilter_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_base_protocol_filter, IHttpFilter_iface);
}

static HRESULT WINAPI filter_QueryInterface(IHttpFilter_stub *iface, REFIID iid, void **out)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpFilter(iface);
    return bpf_QueryInterface(&impl->IHttpBaseProtocolFilter_iface, iid, out);
}

static ULONG WINAPI filter_AddRef(IHttpFilter_stub *iface)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpFilter(iface);
    return bpf_AddRef(&impl->IHttpBaseProtocolFilter_iface);
}

static ULONG WINAPI filter_Release(IHttpFilter_stub *iface)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpFilter(iface);
    return bpf_Release(&impl->IHttpBaseProtocolFilter_iface);
}

static HRESULT WINAPI filter_GetIids(IHttpFilter_stub *iface, ULONG *iid_count, IID **iids)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpFilter(iface);
    return bpf_GetIids(&impl->IHttpBaseProtocolFilter_iface, iid_count, iids);
}

static HRESULT WINAPI filter_GetRuntimeClassName(IHttpFilter_stub *iface, HSTRING *class_name)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpFilter(iface);
    return bpf_GetRuntimeClassName(&impl->IHttpBaseProtocolFilter_iface, class_name);
}

static HRESULT WINAPI filter_GetTrustLevel(IHttpFilter_stub *iface, TrustLevel *trust_level)
{
    struct http_base_protocol_filter *impl = impl_from_IHttpFilter(iface);
    return bpf_GetTrustLevel(&impl->IHttpBaseProtocolFilter_iface, trust_level);
}

static HRESULT WINAPI filter_SendRequestAsync(IHttpFilter_stub *iface, void *request, void **operation)
{
    FIXME("iface %p, request %p, operation %p stub!\n", iface, request, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static const IHttpFilter_stubVtbl http_filter_vtbl =
{
    filter_QueryInterface,
    filter_AddRef,
    filter_Release,
    filter_GetIids,
    filter_GetRuntimeClassName,
    filter_GetTrustLevel,
    filter_SendRequestAsync,
};

static inline struct http_base_protocol_filter *impl_from_IClosable(IClosable *iface)
{
    return CONTAINING_RECORD(iface, struct http_base_protocol_filter, IClosable_iface);
}

static HRESULT WINAPI closable_QueryInterface(IClosable *iface, REFIID iid, void **out)
{
    struct http_base_protocol_filter *impl = impl_from_IClosable(iface);
    return bpf_QueryInterface(&impl->IHttpBaseProtocolFilter_iface, iid, out);
}

static ULONG WINAPI closable_AddRef(IClosable *iface)
{
    struct http_base_protocol_filter *impl = impl_from_IClosable(iface);
    return bpf_AddRef(&impl->IHttpBaseProtocolFilter_iface);
}

static ULONG WINAPI closable_Release(IClosable *iface)
{
    struct http_base_protocol_filter *impl = impl_from_IClosable(iface);
    return bpf_Release(&impl->IHttpBaseProtocolFilter_iface);
}

static HRESULT WINAPI closable_GetIids(IClosable *iface, ULONG *iid_count, IID **iids)
{
    struct http_base_protocol_filter *impl = impl_from_IClosable(iface);
    return bpf_GetIids(&impl->IHttpBaseProtocolFilter_iface, iid_count, iids);
}

static HRESULT WINAPI closable_GetRuntimeClassName(IClosable *iface, HSTRING *class_name)
{
    struct http_base_protocol_filter *impl = impl_from_IClosable(iface);
    return bpf_GetRuntimeClassName(&impl->IHttpBaseProtocolFilter_iface, class_name);
}

static HRESULT WINAPI closable_GetTrustLevel(IClosable *iface, TrustLevel *trust_level)
{
    struct http_base_protocol_filter *impl = impl_from_IClosable(iface);
    return bpf_GetTrustLevel(&impl->IHttpBaseProtocolFilter_iface, trust_level);
}

static HRESULT WINAPI closable_Close(IClosable *iface)
{
    TRACE("iface %p.\n", iface);
    return S_OK;
}

static const IClosableVtbl closable_vtbl =
{
    closable_QueryInterface,
    closable_AddRef,
    closable_Release,
    closable_GetIids,
    closable_GetRuntimeClassName,
    closable_GetTrustLevel,
    closable_Close,
};

struct http_bpf_factory
{
    IActivationFactory IActivationFactory_iface;
    LONG ref;
};

static inline struct http_bpf_factory *impl_from_IActivationFactory(IActivationFactory *iface)
{
    return CONTAINING_RECORD(iface, struct http_bpf_factory, IActivationFactory_iface);
}

static HRESULT WINAPI factory_QueryInterface(IActivationFactory *iface, REFIID iid, void **out)
{
    struct http_bpf_factory *impl = impl_from_IActivationFactory(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IActivationFactory))
    {
        *out = &impl->IActivationFactory_iface;
        IInspectable_AddRef(*out);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI factory_AddRef(IActivationFactory *iface)
{
    struct http_bpf_factory *impl = impl_from_IActivationFactory(iface);
    return InterlockedIncrement(&impl->ref);
}

static ULONG WINAPI factory_Release(IActivationFactory *iface)
{
    struct http_bpf_factory *impl = impl_from_IActivationFactory(iface);
    return InterlockedDecrement(&impl->ref);
}

static HRESULT WINAPI factory_GetIids(IActivationFactory *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI factory_GetRuntimeClassName(IActivationFactory *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI factory_GetTrustLevel(IActivationFactory *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI factory_ActivateInstance(IActivationFactory *iface, IInspectable **instance)
{
    struct http_base_protocol_filter *impl;
    struct http_cache_control *cc;

    TRACE("iface %p, instance %p.\n", iface, instance);

    if (!instance) return E_POINTER;
    *instance = NULL;

    if (!(cc = calloc(1, sizeof(*cc))))
        return E_OUTOFMEMORY;
    cc->IHttpCacheControl_iface.lpVtbl = &cache_control_vtbl;
    cc->ref = 1;

    if (!(impl = calloc(1, sizeof(*impl))))
    {
        free(cc);
        return E_OUTOFMEMORY;
    }
    impl->IHttpBaseProtocolFilter_iface.lpVtbl = &bpf_vtbl;
    impl->IHttpFilter_iface.lpVtbl = &http_filter_vtbl;
    impl->IClosable_iface.lpVtbl = &closable_vtbl;
    impl->ref = 1;
    impl->allow_auto_redirect = TRUE;
    impl->allow_ui = TRUE;
    impl->use_proxy = TRUE;
    impl->max_connections_per_server = 6;
    impl->cache_control = cc;

    *instance = (IInspectable *)&impl->IHttpBaseProtocolFilter_iface;
    return S_OK;
}

static const IActivationFactoryVtbl factory_vtbl =
{
    factory_QueryInterface,
    factory_AddRef,
    factory_Release,
    factory_GetIids,
    factory_GetRuntimeClassName,
    factory_GetTrustLevel,
    factory_ActivateInstance,
};

static struct http_bpf_factory http_bpf_factory =
{
    {&factory_vtbl},
    1,
};

IActivationFactory *http_base_protocol_filter_factory = &http_bpf_factory.IActivationFactory_iface;

static const IID IID_IHttpClient_local =
    {0x7fda1151, 0x3574, 0x4880, {0xa8, 0xba, 0xe6, 0xb1, 0xe0, 0x06, 0x1f, 0x3d}};
static const IID IID_IHttpClientFactory_local =
    {0xc30c4eca, 0xe3fa, 0x4f99, {0xaf, 0xb4, 0x63, 0xcc, 0x65, 0x00, 0x94, 0x62}};

typedef struct IHttpClient_stub IHttpClient_stub;
typedef struct IHttpClient_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IHttpClient_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpClient_stub *);
    ULONG   (WINAPI *Release)(IHttpClient_stub *);
    HRESULT (WINAPI *GetIids)(IHttpClient_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpClient_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpClient_stub *, TrustLevel *);
    HRESULT (WINAPI *DeleteAsync)(IHttpClient_stub *, void *, void **);
    HRESULT (WINAPI *GetAsync)(IHttpClient_stub *, void *, void **);
    HRESULT (WINAPI *GetWithOptionAsync)(IHttpClient_stub *, void *, INT32, void **);
    HRESULT (WINAPI *GetBufferAsync)(IHttpClient_stub *, void *, void **);
    HRESULT (WINAPI *GetInputStreamAsync)(IHttpClient_stub *, void *, void **);
    HRESULT (WINAPI *GetStringAsync)(IHttpClient_stub *, void *, void **);
    HRESULT (WINAPI *PostAsync)(IHttpClient_stub *, void *, void *, void **);
    HRESULT (WINAPI *PutAsync)(IHttpClient_stub *, void *, void *, void **);
    HRESULT (WINAPI *SendRequestAsync)(IHttpClient_stub *, void *, void **);
    HRESULT (WINAPI *SendRequestWithOptionAsync)(IHttpClient_stub *, void *, INT32, void **);
    HRESULT (WINAPI *get_DefaultRequestHeaders)(IHttpClient_stub *, void **);
} IHttpClient_stubVtbl;

struct IHttpClient_stub
{
    const IHttpClient_stubVtbl *lpVtbl;
};

typedef struct IHttpClientFactory_stub IHttpClientFactory_stub;
typedef struct IHttpClientFactory_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IHttpClientFactory_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpClientFactory_stub *);
    ULONG   (WINAPI *Release)(IHttpClientFactory_stub *);
    HRESULT (WINAPI *GetIids)(IHttpClientFactory_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpClientFactory_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpClientFactory_stub *, TrustLevel *);
    HRESULT (WINAPI *Create)(IHttpClientFactory_stub *, void *, IHttpClient_stub **);
} IHttpClientFactory_stubVtbl;

struct IHttpClientFactory_stub
{
    const IHttpClientFactory_stubVtbl *lpVtbl;
};

struct http_client
{
    IHttpClient_stub IHttpClient_iface;
    IClosable IClosable_iface;
    LONG ref;
    IUnknown *filter;
    void *default_headers;
};

static HRESULT create_http_request_header_collection(void **out);

static inline struct http_client *impl_from_IHttpClient(IHttpClient_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_client, IHttpClient_iface);
}

static HRESULT WINAPI client_QueryInterface(IHttpClient_stub *iface, REFIID iid, void **out)
{
    struct http_client *impl = impl_from_IHttpClient(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IHttpClient_local))
    {
        *out = &impl->IHttpClient_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    if (IsEqualGUID(iid, &IID_IClosable))
    {
        *out = &impl->IClosable_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI client_AddRef(IHttpClient_stub *iface)
{
    struct http_client *impl = impl_from_IHttpClient(iface);
    return InterlockedIncrement(&impl->ref);
}

static ULONG WINAPI client_Release(IHttpClient_stub *iface)
{
    struct http_client *impl = impl_from_IHttpClient(iface);
    ULONG ref = InterlockedDecrement(&impl->ref);
    if (!ref)
    {
        if (impl->default_headers)
            IUnknown_Release((IUnknown *)impl->default_headers);
        if (impl->filter)
            IUnknown_Release(impl->filter);
        free(impl);
    }
    return ref;
}

static HRESULT WINAPI client_GetIids(IHttpClient_stub *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI client_GetRuntimeClassName(IHttpClient_stub *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI client_GetTrustLevel(IHttpClient_stub *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI client_DeleteAsync(IHttpClient_stub *iface, void *uri, void **operation)
{
    FIXME("iface %p, uri %p, operation %p stub!\n", iface, uri, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI client_GetAsync(IHttpClient_stub *iface, void *uri, void **operation)
{
    FIXME("iface %p, uri %p, operation %p stub!\n", iface, uri, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI client_GetWithOptionAsync(IHttpClient_stub *iface, void *uri, INT32 option, void **operation)
{
    FIXME("iface %p, uri %p, option %d, operation %p stub!\n", iface, uri, option, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI client_GetBufferAsync(IHttpClient_stub *iface, void *uri, void **operation)
{
    FIXME("iface %p, uri %p, operation %p stub!\n", iface, uri, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI client_GetInputStreamAsync(IHttpClient_stub *iface, void *uri, void **operation)
{
    FIXME("iface %p, uri %p, operation %p stub!\n", iface, uri, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI client_GetStringAsync(IHttpClient_stub *iface, void *uri, void **operation)
{
    FIXME("iface %p, uri %p, operation %p stub!\n", iface, uri, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI client_PostAsync(IHttpClient_stub *iface, void *uri, void *content, void **operation)
{
    FIXME("iface %p, uri %p, content %p, operation %p stub!\n", iface, uri, content, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI client_PutAsync(IHttpClient_stub *iface, void *uri, void *content, void **operation)
{
    FIXME("iface %p, uri %p, content %p, operation %p stub!\n", iface, uri, content, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI client_SendRequestAsync(IHttpClient_stub *iface, void *request, void **operation)
{
    FIXME("iface %p, request %p, operation %p stub!\n", iface, request, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI client_SendRequestWithOptionAsync(IHttpClient_stub *iface, void *request, INT32 option, void **operation)
{
    FIXME("iface %p, request %p, option %d, operation %p stub!\n", iface, request, option, operation);
    if (operation) *operation = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI client_get_DefaultRequestHeaders(IHttpClient_stub *iface, void **value)
{
    struct http_client *impl = impl_from_IHttpClient(iface);
    HRESULT hr;

    TRACE("iface %p, value %p.\n", iface, value);
    if (!value) return E_POINTER;
    *value = NULL;
    if (!impl->default_headers)
    {
        hr = create_http_request_header_collection(&impl->default_headers);
        if (FAILED(hr)) return hr;
    }
    IUnknown_AddRef((IUnknown *)impl->default_headers);
    *value = impl->default_headers;
    return S_OK;
}

static const IHttpClient_stubVtbl http_client_vtbl =
{
    client_QueryInterface,
    client_AddRef,
    client_Release,
    client_GetIids,
    client_GetRuntimeClassName,
    client_GetTrustLevel,
    client_DeleteAsync,
    client_GetAsync,
    client_GetWithOptionAsync,
    client_GetBufferAsync,
    client_GetInputStreamAsync,
    client_GetStringAsync,
    client_PostAsync,
    client_PutAsync,
    client_SendRequestAsync,
    client_SendRequestWithOptionAsync,
    client_get_DefaultRequestHeaders,
};

static inline struct http_client *client_from_IClosable(IClosable *iface)
{
    return CONTAINING_RECORD(iface, struct http_client, IClosable_iface);
}

static HRESULT WINAPI client_closable_QueryInterface(IClosable *iface, REFIID iid, void **out)
{
    struct http_client *impl = client_from_IClosable(iface);
    return client_QueryInterface(&impl->IHttpClient_iface, iid, out);
}

static ULONG WINAPI client_closable_AddRef(IClosable *iface)
{
    struct http_client *impl = client_from_IClosable(iface);
    return client_AddRef(&impl->IHttpClient_iface);
}

static ULONG WINAPI client_closable_Release(IClosable *iface)
{
    struct http_client *impl = client_from_IClosable(iface);
    return client_Release(&impl->IHttpClient_iface);
}

static HRESULT WINAPI client_closable_GetIids(IClosable *iface, ULONG *iid_count, IID **iids)
{
    struct http_client *impl = client_from_IClosable(iface);
    return client_GetIids(&impl->IHttpClient_iface, iid_count, iids);
}

static HRESULT WINAPI client_closable_GetRuntimeClassName(IClosable *iface, HSTRING *class_name)
{
    struct http_client *impl = client_from_IClosable(iface);
    return client_GetRuntimeClassName(&impl->IHttpClient_iface, class_name);
}

static HRESULT WINAPI client_closable_GetTrustLevel(IClosable *iface, TrustLevel *trust_level)
{
    struct http_client *impl = client_from_IClosable(iface);
    return client_GetTrustLevel(&impl->IHttpClient_iface, trust_level);
}

static HRESULT WINAPI client_closable_Close(IClosable *iface)
{
    TRACE("iface %p.\n", iface);
    return S_OK;
}

static const IClosableVtbl client_closable_vtbl =
{
    client_closable_QueryInterface,
    client_closable_AddRef,
    client_closable_Release,
    client_closable_GetIids,
    client_closable_GetRuntimeClassName,
    client_closable_GetTrustLevel,
    client_closable_Close,
};

static HRESULT create_http_client(IUnknown *filter, IHttpClient_stub **out)
{
    struct http_client *impl;

    if (!out) return E_POINTER;
    *out = NULL;

    if (!(impl = calloc(1, sizeof(*impl))))
        return E_OUTOFMEMORY;

    impl->IHttpClient_iface.lpVtbl = &http_client_vtbl;
    impl->IClosable_iface.lpVtbl = &client_closable_vtbl;
    impl->ref = 1;
    if (filter)
    {
        IUnknown_AddRef(filter);
        impl->filter = filter;
    }

    *out = &impl->IHttpClient_iface;
    return S_OK;
}

struct http_client_factory
{
    IActivationFactory IActivationFactory_iface;
    IHttpClientFactory_stub IHttpClientFactory_iface;
    LONG ref;
};

static inline struct http_client_factory *impl_from_client_IActivationFactory(IActivationFactory *iface)
{
    return CONTAINING_RECORD(iface, struct http_client_factory, IActivationFactory_iface);
}

static HRESULT WINAPI client_factory_QueryInterface(IActivationFactory *iface, REFIID iid, void **out)
{
    struct http_client_factory *impl = impl_from_client_IActivationFactory(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IActivationFactory))
    {
        *out = &impl->IActivationFactory_iface;
        IInspectable_AddRef(*out);
        return S_OK;
    }

    if (IsEqualGUID(iid, &IID_IHttpClientFactory_local))
    {
        *out = &impl->IHttpClientFactory_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI client_factory_AddRef(IActivationFactory *iface)
{
    struct http_client_factory *impl = impl_from_client_IActivationFactory(iface);
    return InterlockedIncrement(&impl->ref);
}

static ULONG WINAPI client_factory_Release(IActivationFactory *iface)
{
    struct http_client_factory *impl = impl_from_client_IActivationFactory(iface);
    return InterlockedDecrement(&impl->ref);
}

static HRESULT WINAPI client_factory_GetIids(IActivationFactory *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI client_factory_GetRuntimeClassName(IActivationFactory *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI client_factory_GetTrustLevel(IActivationFactory *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI client_factory_ActivateInstance(IActivationFactory *iface, IInspectable **instance)
{
    IHttpClient_stub *client = NULL;
    HRESULT hr;

    TRACE("iface %p, instance %p.\n", iface, instance);

    if (!instance) return E_POINTER;
    *instance = NULL;

    hr = create_http_client(NULL, &client);
    if (SUCCEEDED(hr))
        *instance = (IInspectable *)client;
    return hr;
}

static const IActivationFactoryVtbl client_activation_factory_vtbl =
{
    client_factory_QueryInterface,
    client_factory_AddRef,
    client_factory_Release,
    client_factory_GetIids,
    client_factory_GetRuntimeClassName,
    client_factory_GetTrustLevel,
    client_factory_ActivateInstance,
};

static inline struct http_client_factory *impl_from_IHttpClientFactory(IHttpClientFactory_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_client_factory, IHttpClientFactory_iface);
}

static HRESULT WINAPI hc_factory_QueryInterface(IHttpClientFactory_stub *iface, REFIID iid, void **out)
{
    struct http_client_factory *impl = impl_from_IHttpClientFactory(iface);
    return client_factory_QueryInterface(&impl->IActivationFactory_iface, iid, out);
}

static ULONG WINAPI hc_factory_AddRef(IHttpClientFactory_stub *iface)
{
    struct http_client_factory *impl = impl_from_IHttpClientFactory(iface);
    return client_factory_AddRef(&impl->IActivationFactory_iface);
}

static ULONG WINAPI hc_factory_Release(IHttpClientFactory_stub *iface)
{
    struct http_client_factory *impl = impl_from_IHttpClientFactory(iface);
    return client_factory_Release(&impl->IActivationFactory_iface);
}

static HRESULT WINAPI hc_factory_GetIids(IHttpClientFactory_stub *iface, ULONG *iid_count, IID **iids)
{
    struct http_client_factory *impl = impl_from_IHttpClientFactory(iface);
    return client_factory_GetIids(&impl->IActivationFactory_iface, iid_count, iids);
}

static HRESULT WINAPI hc_factory_GetRuntimeClassName(IHttpClientFactory_stub *iface, HSTRING *class_name)
{
    struct http_client_factory *impl = impl_from_IHttpClientFactory(iface);
    return client_factory_GetRuntimeClassName(&impl->IActivationFactory_iface, class_name);
}

static HRESULT WINAPI hc_factory_GetTrustLevel(IHttpClientFactory_stub *iface, TrustLevel *trust_level)
{
    struct http_client_factory *impl = impl_from_IHttpClientFactory(iface);
    return client_factory_GetTrustLevel(&impl->IActivationFactory_iface, trust_level);
}

static HRESULT WINAPI hc_factory_Create(IHttpClientFactory_stub *iface, void *filter, IHttpClient_stub **value)
{
    TRACE("iface %p, filter %p, value %p.\n", iface, filter, value);
    return create_http_client((IUnknown *)filter, value);
}

static const IHttpClientFactory_stubVtbl hc_factory_vtbl =
{
    hc_factory_QueryInterface,
    hc_factory_AddRef,
    hc_factory_Release,
    hc_factory_GetIids,
    hc_factory_GetRuntimeClassName,
    hc_factory_GetTrustLevel,
    hc_factory_Create,
};

static struct http_client_factory http_client_factory_impl =
{
    {&client_activation_factory_vtbl},
    {&hc_factory_vtbl},
    1,
};

IActivationFactory *http_client_factory = &http_client_factory_impl.IActivationFactory_iface;

static const IID IID_IHttpMethod_local =
    {0x728d4022, 0x700d, 0x4fe0, {0xaf, 0xa5, 0x40, 0x29, 0x9c, 0x58, 0xdb, 0xbd}};
static const IID IID_IHttpMethodFactory_local =
    {0x3c51d10d, 0x36d7, 0x40f8, {0xa8, 0x6d, 0xe7, 0x59, 0xca, 0xf2, 0xf8, 0x3f}};
static const IID IID_IHttpMethodStatics_local =
    {0x64d171f0, 0xd99a, 0x4153, {0x8d, 0xc6, 0xd6, 0x8c, 0xc4, 0xcc, 0xe3, 0x17}};
static const IID IID_IHttpRequestMessage_local =
    {0xf5762b3c, 0x74d4, 0x4811, {0xb5, 0xdc, 0x9f, 0x8b, 0x4e, 0x2f, 0x9a, 0xbf}};
static const IID IID_IHttpRequestMessageFactory_local =
    {0x5bac994e, 0x3886, 0x412e, {0xae, 0xc3, 0x52, 0xec, 0x7f, 0x25, 0x61, 0x6f}};
static const IID IID_IHttpRequestHeaderCollection_local =
    {0xa9efd04b, 0xb5c9, 0x4c79, {0xb1, 0x41, 0x48, 0x94, 0x8b, 0x11, 0x86, 0x78}};
static const IID IID_IMap_HSTRING_IInspectable_local =
    {0x1b0d3570, 0x0877, 0x5ec2, {0x8a, 0x2c, 0x3b, 0x95, 0x39, 0x50, 0x6a, 0xca}};
static const IID IID_IMap_HSTRING_HSTRING_local =
    {0xf6d1f700, 0x49c2, 0x52ae, {0x81, 0x54, 0x82, 0x6f, 0x99, 0x08, 0x77, 0x3c}};

/* IMap<HSTRING, IInspectable*> */

typedef struct IMap_HSTRING_IInspectable_stub IMap_HSTRING_IInspectable_stub;
typedef struct IMap_HSTRING_IInspectable_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IMap_HSTRING_IInspectable_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IMap_HSTRING_IInspectable_stub *);
    ULONG   (WINAPI *Release)(IMap_HSTRING_IInspectable_stub *);
    HRESULT (WINAPI *GetIids)(IMap_HSTRING_IInspectable_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IMap_HSTRING_IInspectable_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IMap_HSTRING_IInspectable_stub *, TrustLevel *);
    HRESULT (WINAPI *Lookup)(IMap_HSTRING_IInspectable_stub *, HSTRING, IInspectable **);
    HRESULT (WINAPI *get_Size)(IMap_HSTRING_IInspectable_stub *, UINT32 *);
    HRESULT (WINAPI *HasKey)(IMap_HSTRING_IInspectable_stub *, HSTRING, boolean *);
    HRESULT (WINAPI *GetView)(IMap_HSTRING_IInspectable_stub *, void **);
    HRESULT (WINAPI *Insert)(IMap_HSTRING_IInspectable_stub *, HSTRING, IInspectable *, boolean *);
    HRESULT (WINAPI *Remove)(IMap_HSTRING_IInspectable_stub *, HSTRING);
    HRESULT (WINAPI *Clear)(IMap_HSTRING_IInspectable_stub *);
} IMap_HSTRING_IInspectable_stubVtbl;

struct IMap_HSTRING_IInspectable_stub
{
    const IMap_HSTRING_IInspectable_stubVtbl *lpVtbl;
};

struct http_property_entry
{
    HSTRING key;
    IInspectable *value;
};

struct http_property_map
{
    IMap_HSTRING_IInspectable_stub IMap_iface;
    LONG ref;
    CRITICAL_SECTION lock;
    struct http_property_entry *entries;
    UINT32 count;
    UINT32 capacity;
};

static inline struct http_property_map *impl_from_IMap_HSTRING_IInspectable(IMap_HSTRING_IInspectable_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_property_map, IMap_iface);
}

static HRESULT WINAPI pmap_QueryInterface(IMap_HSTRING_IInspectable_stub *iface, REFIID iid, void **out)
{
    struct http_property_map *impl = impl_from_IMap_HSTRING_IInspectable(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IMap_HSTRING_IInspectable_local))
    {
        *out = &impl->IMap_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI pmap_AddRef(IMap_HSTRING_IInspectable_stub *iface)
{
    struct http_property_map *impl = impl_from_IMap_HSTRING_IInspectable(iface);
    return InterlockedIncrement(&impl->ref);
}

static void pmap_clear_locked(struct http_property_map *impl)
{
    UINT32 i;
    for (i = 0; i < impl->count; ++i)
    {
        WindowsDeleteString(impl->entries[i].key);
        if (impl->entries[i].value)
            IInspectable_Release(impl->entries[i].value);
    }
    impl->count = 0;
}

static ULONG WINAPI pmap_Release(IMap_HSTRING_IInspectable_stub *iface)
{
    struct http_property_map *impl = impl_from_IMap_HSTRING_IInspectable(iface);
    ULONG ref = InterlockedDecrement(&impl->ref);
    if (!ref)
    {
        pmap_clear_locked(impl);
        free(impl->entries);
        DeleteCriticalSection(&impl->lock);
        free(impl);
    }
    return ref;
}

static HRESULT WINAPI pmap_GetIids(IMap_HSTRING_IInspectable_stub *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI pmap_GetRuntimeClassName(IMap_HSTRING_IInspectable_stub *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI pmap_GetTrustLevel(IMap_HSTRING_IInspectable_stub *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static INT32 pmap_find_locked(struct http_property_map *impl, HSTRING key)
{
    UINT32 i;
    for (i = 0; i < impl->count; ++i)
    {
        INT32 cmp = 0;
        if (SUCCEEDED(WindowsCompareStringOrdinal(impl->entries[i].key, key, &cmp)) && cmp == 0)
            return (INT32)i;
    }
    return -1;
}

static HRESULT WINAPI pmap_Lookup(IMap_HSTRING_IInspectable_stub *iface, HSTRING key, IInspectable **value)
{
    struct http_property_map *impl = impl_from_IMap_HSTRING_IInspectable(iface);
    INT32 idx;

    if (!value) return E_POINTER;
    *value = NULL;

    EnterCriticalSection(&impl->lock);
    idx = pmap_find_locked(impl, key);
    if (idx >= 0)
    {
        *value = impl->entries[idx].value;
        if (*value) IInspectable_AddRef(*value);
    }
    LeaveCriticalSection(&impl->lock);

    return idx >= 0 ? S_OK : E_BOUNDS;
}

static HRESULT WINAPI pmap_get_Size(IMap_HSTRING_IInspectable_stub *iface, UINT32 *size)
{
    struct http_property_map *impl = impl_from_IMap_HSTRING_IInspectable(iface);
    if (!size) return E_POINTER;
    EnterCriticalSection(&impl->lock);
    *size = impl->count;
    LeaveCriticalSection(&impl->lock);
    return S_OK;
}

static HRESULT WINAPI pmap_HasKey(IMap_HSTRING_IInspectable_stub *iface, HSTRING key, boolean *found)
{
    struct http_property_map *impl = impl_from_IMap_HSTRING_IInspectable(iface);
    if (!found) return E_POINTER;
    EnterCriticalSection(&impl->lock);
    *found = pmap_find_locked(impl, key) >= 0;
    LeaveCriticalSection(&impl->lock);
    return S_OK;
}

static HRESULT WINAPI pmap_GetView(IMap_HSTRING_IInspectable_stub *iface, void **view)
{
    FIXME("iface %p, view %p stub!\n", iface, view);
    if (view) *view = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI pmap_Insert(IMap_HSTRING_IInspectable_stub *iface, HSTRING key, IInspectable *value, boolean *replaced)
{
    struct http_property_map *impl = impl_from_IMap_HSTRING_IInspectable(iface);
    INT32 idx;
    HRESULT hr = S_OK;

    if (replaced) *replaced = FALSE;

    EnterCriticalSection(&impl->lock);
    idx = pmap_find_locked(impl, key);
    if (idx >= 0)
    {
        if (value) IInspectable_AddRef(value);
        if (impl->entries[idx].value) IInspectable_Release(impl->entries[idx].value);
        impl->entries[idx].value = value;
        if (replaced) *replaced = TRUE;
    }
    else
    {
        if (impl->count == impl->capacity)
        {
            UINT32 new_cap = impl->capacity ? impl->capacity * 2 : 8;
            struct http_property_entry *new_entries = realloc(impl->entries, new_cap * sizeof(*new_entries));
            if (!new_entries)
            {
                hr = E_OUTOFMEMORY;
                goto done;
            }
            impl->entries = new_entries;
            impl->capacity = new_cap;
        }
        impl->entries[impl->count].key = NULL;
        if (key && FAILED(hr = WindowsDuplicateString(key, &impl->entries[impl->count].key)))
            goto done;
        if (value) IInspectable_AddRef(value);
        impl->entries[impl->count].value = value;
        impl->count++;
    }
done:
    LeaveCriticalSection(&impl->lock);
    return hr;
}

static HRESULT WINAPI pmap_Remove(IMap_HSTRING_IInspectable_stub *iface, HSTRING key)
{
    struct http_property_map *impl = impl_from_IMap_HSTRING_IInspectable(iface);
    INT32 idx;

    EnterCriticalSection(&impl->lock);
    idx = pmap_find_locked(impl, key);
    if (idx >= 0)
    {
        WindowsDeleteString(impl->entries[idx].key);
        if (impl->entries[idx].value) IInspectable_Release(impl->entries[idx].value);
        if ((UINT32)idx + 1 < impl->count)
            memmove(&impl->entries[idx], &impl->entries[idx + 1],
                    (impl->count - (UINT32)idx - 1) * sizeof(*impl->entries));
        impl->count--;
    }
    LeaveCriticalSection(&impl->lock);
    return idx >= 0 ? S_OK : E_BOUNDS;
}

static HRESULT WINAPI pmap_Clear(IMap_HSTRING_IInspectable_stub *iface)
{
    struct http_property_map *impl = impl_from_IMap_HSTRING_IInspectable(iface);
    EnterCriticalSection(&impl->lock);
    pmap_clear_locked(impl);
    LeaveCriticalSection(&impl->lock);
    return S_OK;
}

static const IMap_HSTRING_IInspectable_stubVtbl pmap_vtbl =
{
    pmap_QueryInterface,
    pmap_AddRef,
    pmap_Release,
    pmap_GetIids,
    pmap_GetRuntimeClassName,
    pmap_GetTrustLevel,
    pmap_Lookup,
    pmap_get_Size,
    pmap_HasKey,
    pmap_GetView,
    pmap_Insert,
    pmap_Remove,
    pmap_Clear,
};

static HRESULT create_http_property_map(void **out)
{
    struct http_property_map *impl;

    if (!out) return E_POINTER;
    *out = NULL;

    if (!(impl = calloc(1, sizeof(*impl))))
        return E_OUTOFMEMORY;

    impl->IMap_iface.lpVtbl = &pmap_vtbl;
    impl->ref = 1;
    InitializeCriticalSection(&impl->lock);
    *out = &impl->IMap_iface;
    return S_OK;
}

/* Windows.Web.Http.HttpMethod */

typedef struct IHttpMethod_stub IHttpMethod_stub;
typedef struct IHttpMethod_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IHttpMethod_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpMethod_stub *);
    ULONG   (WINAPI *Release)(IHttpMethod_stub *);
    HRESULT (WINAPI *GetIids)(IHttpMethod_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpMethod_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpMethod_stub *, TrustLevel *);
    HRESULT (WINAPI *get_Method)(IHttpMethod_stub *, HSTRING *);
} IHttpMethod_stubVtbl;

struct IHttpMethod_stub
{
    const IHttpMethod_stubVtbl *lpVtbl;
};

struct http_method
{
    IHttpMethod_stub IHttpMethod_iface;
    LONG ref;
    HSTRING method;
};

static inline struct http_method *impl_from_IHttpMethod(IHttpMethod_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_method, IHttpMethod_iface);
}

static HRESULT WINAPI method_QueryInterface(IHttpMethod_stub *iface, REFIID iid, void **out)
{
    struct http_method *impl = impl_from_IHttpMethod(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IHttpMethod_local))
    {
        *out = &impl->IHttpMethod_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI method_AddRef(IHttpMethod_stub *iface)
{
    struct http_method *impl = impl_from_IHttpMethod(iface);
    return InterlockedIncrement(&impl->ref);
}

static ULONG WINAPI method_Release(IHttpMethod_stub *iface)
{
    struct http_method *impl = impl_from_IHttpMethod(iface);
    ULONG ref = InterlockedDecrement(&impl->ref);
    if (!ref)
    {
        WindowsDeleteString(impl->method);
        free(impl);
    }
    return ref;
}

static HRESULT WINAPI method_GetIids(IHttpMethod_stub *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI method_GetRuntimeClassName(IHttpMethod_stub *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI method_GetTrustLevel(IHttpMethod_stub *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI method_get_Method(IHttpMethod_stub *iface, HSTRING *value)
{
    struct http_method *impl = impl_from_IHttpMethod(iface);
    TRACE("iface %p, value %p.\n", iface, value);
    if (!value) return E_POINTER;
    return WindowsDuplicateString(impl->method, value);
}

static const IHttpMethod_stubVtbl http_method_vtbl =
{
    method_QueryInterface,
    method_AddRef,
    method_Release,
    method_GetIids,
    method_GetRuntimeClassName,
    method_GetTrustLevel,
    method_get_Method,
};

static HRESULT create_http_method(HSTRING method, IHttpMethod_stub **out)
{
    struct http_method *impl;
    HRESULT hr;

    if (!out) return E_POINTER;
    *out = NULL;

    if (!(impl = calloc(1, sizeof(*impl))))
        return E_OUTOFMEMORY;

    if (method && FAILED(hr = WindowsDuplicateString(method, &impl->method)))
    {
        free(impl);
        return hr;
    }

    impl->IHttpMethod_iface.lpVtbl = &http_method_vtbl;
    impl->ref = 1;
    *out = &impl->IHttpMethod_iface;
    return S_OK;
}

static HRESULT create_http_method_lit(const WCHAR *method, IHttpMethod_stub **out)
{
    HSTRING hstr;
    HRESULT hr;

    if (FAILED(hr = WindowsCreateString(method, lstrlenW(method), &hstr)))
        return hr;
    hr = create_http_method(hstr, out);
    WindowsDeleteString(hstr);
    return hr;
}

typedef struct IHttpMethodFactory_stub IHttpMethodFactory_stub;
typedef struct IHttpMethodFactory_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IHttpMethodFactory_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpMethodFactory_stub *);
    ULONG   (WINAPI *Release)(IHttpMethodFactory_stub *);
    HRESULT (WINAPI *GetIids)(IHttpMethodFactory_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpMethodFactory_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpMethodFactory_stub *, TrustLevel *);
    HRESULT (WINAPI *Create)(IHttpMethodFactory_stub *, HSTRING, IHttpMethod_stub **);
} IHttpMethodFactory_stubVtbl;

struct IHttpMethodFactory_stub
{
    const IHttpMethodFactory_stubVtbl *lpVtbl;
};

typedef struct IHttpMethodStatics_stub IHttpMethodStatics_stub;
typedef struct IHttpMethodStatics_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IHttpMethodStatics_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpMethodStatics_stub *);
    ULONG   (WINAPI *Release)(IHttpMethodStatics_stub *);
    HRESULT (WINAPI *GetIids)(IHttpMethodStatics_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpMethodStatics_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpMethodStatics_stub *, TrustLevel *);
    HRESULT (WINAPI *get_Delete)(IHttpMethodStatics_stub *, IHttpMethod_stub **);
    HRESULT (WINAPI *get_Get)(IHttpMethodStatics_stub *, IHttpMethod_stub **);
    HRESULT (WINAPI *get_Head)(IHttpMethodStatics_stub *, IHttpMethod_stub **);
    HRESULT (WINAPI *get_Options)(IHttpMethodStatics_stub *, IHttpMethod_stub **);
    HRESULT (WINAPI *get_Patch)(IHttpMethodStatics_stub *, IHttpMethod_stub **);
    HRESULT (WINAPI *get_Post)(IHttpMethodStatics_stub *, IHttpMethod_stub **);
    HRESULT (WINAPI *get_Put)(IHttpMethodStatics_stub *, IHttpMethod_stub **);
} IHttpMethodStatics_stubVtbl;

struct IHttpMethodStatics_stub
{
    const IHttpMethodStatics_stubVtbl *lpVtbl;
};

struct http_method_factory
{
    IActivationFactory IActivationFactory_iface;
    IHttpMethodFactory_stub IHttpMethodFactory_iface;
    IHttpMethodStatics_stub IHttpMethodStatics_iface;
    LONG ref;
};

static inline struct http_method_factory *impl_from_method_IActivationFactory(IActivationFactory *iface)
{
    return CONTAINING_RECORD(iface, struct http_method_factory, IActivationFactory_iface);
}

static HRESULT WINAPI method_factory_QueryInterface(IActivationFactory *iface, REFIID iid, void **out)
{
    struct http_method_factory *impl = impl_from_method_IActivationFactory(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IActivationFactory))
    {
        *out = &impl->IActivationFactory_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    if (IsEqualGUID(iid, &IID_IHttpMethodFactory_local))
    {
        *out = &impl->IHttpMethodFactory_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    if (IsEqualGUID(iid, &IID_IHttpMethodStatics_local))
    {
        *out = &impl->IHttpMethodStatics_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI method_factory_AddRef(IActivationFactory *iface)
{
    struct http_method_factory *impl = impl_from_method_IActivationFactory(iface);
    return InterlockedIncrement(&impl->ref);
}

static ULONG WINAPI method_factory_Release(IActivationFactory *iface)
{
    struct http_method_factory *impl = impl_from_method_IActivationFactory(iface);
    return InterlockedDecrement(&impl->ref);
}

static HRESULT WINAPI method_factory_GetIids(IActivationFactory *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI method_factory_GetRuntimeClassName(IActivationFactory *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI method_factory_GetTrustLevel(IActivationFactory *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI method_factory_ActivateInstance(IActivationFactory *iface, IInspectable **instance)
{
    FIXME("iface %p, instance %p stub!\n", iface, instance);
    if (instance) *instance = NULL;
    return E_NOTIMPL;
}

static const IActivationFactoryVtbl method_activation_factory_vtbl =
{
    method_factory_QueryInterface,
    method_factory_AddRef,
    method_factory_Release,
    method_factory_GetIids,
    method_factory_GetRuntimeClassName,
    method_factory_GetTrustLevel,
    method_factory_ActivateInstance,
};

static inline struct http_method_factory *impl_from_IHttpMethodFactory(IHttpMethodFactory_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_method_factory, IHttpMethodFactory_iface);
}

static HRESULT WINAPI hm_factory_QueryInterface(IHttpMethodFactory_stub *iface, REFIID iid, void **out)
{
    struct http_method_factory *impl = impl_from_IHttpMethodFactory(iface);
    return method_factory_QueryInterface(&impl->IActivationFactory_iface, iid, out);
}

static ULONG WINAPI hm_factory_AddRef(IHttpMethodFactory_stub *iface)
{
    struct http_method_factory *impl = impl_from_IHttpMethodFactory(iface);
    return method_factory_AddRef(&impl->IActivationFactory_iface);
}

static ULONG WINAPI hm_factory_Release(IHttpMethodFactory_stub *iface)
{
    struct http_method_factory *impl = impl_from_IHttpMethodFactory(iface);
    return method_factory_Release(&impl->IActivationFactory_iface);
}

static HRESULT WINAPI hm_factory_GetIids(IHttpMethodFactory_stub *iface, ULONG *iid_count, IID **iids)
{
    struct http_method_factory *impl = impl_from_IHttpMethodFactory(iface);
    return method_factory_GetIids(&impl->IActivationFactory_iface, iid_count, iids);
}

static HRESULT WINAPI hm_factory_GetRuntimeClassName(IHttpMethodFactory_stub *iface, HSTRING *class_name)
{
    struct http_method_factory *impl = impl_from_IHttpMethodFactory(iface);
    return method_factory_GetRuntimeClassName(&impl->IActivationFactory_iface, class_name);
}

static HRESULT WINAPI hm_factory_GetTrustLevel(IHttpMethodFactory_stub *iface, TrustLevel *trust_level)
{
    struct http_method_factory *impl = impl_from_IHttpMethodFactory(iface);
    return method_factory_GetTrustLevel(&impl->IActivationFactory_iface, trust_level);
}

static HRESULT WINAPI hm_factory_Create(IHttpMethodFactory_stub *iface, HSTRING method, IHttpMethod_stub **value)
{
    TRACE("iface %p, method %s, value %p.\n", iface, debugstr_hstring(method), value);
    return create_http_method(method, value);
}

static const IHttpMethodFactory_stubVtbl hm_factory_vtbl =
{
    hm_factory_QueryInterface,
    hm_factory_AddRef,
    hm_factory_Release,
    hm_factory_GetIids,
    hm_factory_GetRuntimeClassName,
    hm_factory_GetTrustLevel,
    hm_factory_Create,
};

static inline struct http_method_factory *impl_from_IHttpMethodStatics(IHttpMethodStatics_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_method_factory, IHttpMethodStatics_iface);
}

static HRESULT WINAPI hm_statics_QueryInterface(IHttpMethodStatics_stub *iface, REFIID iid, void **out)
{
    struct http_method_factory *impl = impl_from_IHttpMethodStatics(iface);
    return method_factory_QueryInterface(&impl->IActivationFactory_iface, iid, out);
}

static ULONG WINAPI hm_statics_AddRef(IHttpMethodStatics_stub *iface)
{
    struct http_method_factory *impl = impl_from_IHttpMethodStatics(iface);
    return method_factory_AddRef(&impl->IActivationFactory_iface);
}

static ULONG WINAPI hm_statics_Release(IHttpMethodStatics_stub *iface)
{
    struct http_method_factory *impl = impl_from_IHttpMethodStatics(iface);
    return method_factory_Release(&impl->IActivationFactory_iface);
}

static HRESULT WINAPI hm_statics_GetIids(IHttpMethodStatics_stub *iface, ULONG *iid_count, IID **iids)
{
    struct http_method_factory *impl = impl_from_IHttpMethodStatics(iface);
    return method_factory_GetIids(&impl->IActivationFactory_iface, iid_count, iids);
}

static HRESULT WINAPI hm_statics_GetRuntimeClassName(IHttpMethodStatics_stub *iface, HSTRING *class_name)
{
    struct http_method_factory *impl = impl_from_IHttpMethodStatics(iface);
    return method_factory_GetRuntimeClassName(&impl->IActivationFactory_iface, class_name);
}

static HRESULT WINAPI hm_statics_GetTrustLevel(IHttpMethodStatics_stub *iface, TrustLevel *trust_level)
{
    struct http_method_factory *impl = impl_from_IHttpMethodStatics(iface);
    return method_factory_GetTrustLevel(&impl->IActivationFactory_iface, trust_level);
}

static HRESULT WINAPI hm_statics_get_Delete(IHttpMethodStatics_stub *iface, IHttpMethod_stub **value)
{
    return create_http_method_lit(L"DELETE", value);
}

static HRESULT WINAPI hm_statics_get_Get(IHttpMethodStatics_stub *iface, IHttpMethod_stub **value)
{
    return create_http_method_lit(L"GET", value);
}

static HRESULT WINAPI hm_statics_get_Head(IHttpMethodStatics_stub *iface, IHttpMethod_stub **value)
{
    return create_http_method_lit(L"HEAD", value);
}

static HRESULT WINAPI hm_statics_get_Options(IHttpMethodStatics_stub *iface, IHttpMethod_stub **value)
{
    return create_http_method_lit(L"OPTIONS", value);
}

static HRESULT WINAPI hm_statics_get_Patch(IHttpMethodStatics_stub *iface, IHttpMethod_stub **value)
{
    return create_http_method_lit(L"PATCH", value);
}

static HRESULT WINAPI hm_statics_get_Post(IHttpMethodStatics_stub *iface, IHttpMethod_stub **value)
{
    return create_http_method_lit(L"POST", value);
}

static HRESULT WINAPI hm_statics_get_Put(IHttpMethodStatics_stub *iface, IHttpMethod_stub **value)
{
    return create_http_method_lit(L"PUT", value);
}

static const IHttpMethodStatics_stubVtbl hm_statics_vtbl =
{
    hm_statics_QueryInterface,
    hm_statics_AddRef,
    hm_statics_Release,
    hm_statics_GetIids,
    hm_statics_GetRuntimeClassName,
    hm_statics_GetTrustLevel,
    hm_statics_get_Delete,
    hm_statics_get_Get,
    hm_statics_get_Head,
    hm_statics_get_Options,
    hm_statics_get_Patch,
    hm_statics_get_Post,
    hm_statics_get_Put,
};

static struct http_method_factory http_method_factory_impl =
{
    {&method_activation_factory_vtbl},
    {&hm_factory_vtbl},
    {&hm_statics_vtbl},
    1,
};

IActivationFactory *http_method_factory = &http_method_factory_impl.IActivationFactory_iface;

/* Windows.Web.Http.Headers.HttpRequestHeaderCollection */

typedef struct IHttpRequestHeaderCollection_stub IHttpRequestHeaderCollection_stub;
typedef struct IHttpRequestHeaderCollection_stubVtbl
{
    /* Slots 0..5: IInspectable */
    HRESULT (WINAPI *QueryInterface)(IHttpRequestHeaderCollection_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpRequestHeaderCollection_stub *);
    ULONG   (WINAPI *Release)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *GetIids)(IHttpRequestHeaderCollection_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpRequestHeaderCollection_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpRequestHeaderCollection_stub *, TrustLevel *);
    /* Slots 6..32 (+0x30..+0x100): 27 stubbed methods */
    HRESULT (WINAPI *slot_06)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_07)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_08)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_09)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_10)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_11)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_12)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_13)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_14)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_15)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_16)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_17)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_18)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_19)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_20)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_21)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_22)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_23)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_24)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_25)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_26)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_27)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_28)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_29)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_30)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_31)(IHttpRequestHeaderCollection_stub *);
    HRESULT (WINAPI *slot_32)(IHttpRequestHeaderCollection_stub *);
    /* Slot 33 (+0x108) */
    HRESULT (WINAPI *Append)(IHttpRequestHeaderCollection_stub *, HSTRING, HSTRING);
    /* Slot 34 (+0x110) */
    HRESULT (WINAPI *TryAppendWithoutValidation)(IHttpRequestHeaderCollection_stub *, HSTRING, HSTRING, boolean *);
} IHttpRequestHeaderCollection_stubVtbl;

struct IHttpRequestHeaderCollection_stub
{
    const IHttpRequestHeaderCollection_stubVtbl *lpVtbl;
};

typedef struct IMap_HSTRING_HSTRING_stub IMap_HSTRING_HSTRING_stub;
typedef struct IMap_HSTRING_HSTRING_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IMap_HSTRING_HSTRING_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IMap_HSTRING_HSTRING_stub *);
    ULONG   (WINAPI *Release)(IMap_HSTRING_HSTRING_stub *);
    HRESULT (WINAPI *GetIids)(IMap_HSTRING_HSTRING_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IMap_HSTRING_HSTRING_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IMap_HSTRING_HSTRING_stub *, TrustLevel *);
    HRESULT (WINAPI *Lookup)(IMap_HSTRING_HSTRING_stub *, HSTRING, HSTRING *);
    HRESULT (WINAPI *get_Size)(IMap_HSTRING_HSTRING_stub *, UINT32 *);
    HRESULT (WINAPI *HasKey)(IMap_HSTRING_HSTRING_stub *, HSTRING, boolean *);
    HRESULT (WINAPI *GetView)(IMap_HSTRING_HSTRING_stub *, void **);
    HRESULT (WINAPI *Insert)(IMap_HSTRING_HSTRING_stub *, HSTRING, HSTRING, boolean *);
    HRESULT (WINAPI *Remove)(IMap_HSTRING_HSTRING_stub *, HSTRING);
    HRESULT (WINAPI *Clear)(IMap_HSTRING_HSTRING_stub *);
} IMap_HSTRING_HSTRING_stubVtbl;

struct IMap_HSTRING_HSTRING_stub
{
    const IMap_HSTRING_HSTRING_stubVtbl *lpVtbl;
};

struct http_request_header_collection
{
    IHttpRequestHeaderCollection_stub IHttpRequestHeaderCollection_iface;
    IMap_HSTRING_HSTRING_stub IMap_iface;
    LONG ref;
};

static inline struct http_request_header_collection *impl_from_IHttpRequestHeaderCollection(IHttpRequestHeaderCollection_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_request_header_collection, IHttpRequestHeaderCollection_iface);
}

static HRESULT WINAPI headers_QueryInterface(IHttpRequestHeaderCollection_stub *iface, REFIID iid, void **out)
{
    struct http_request_header_collection *impl = impl_from_IHttpRequestHeaderCollection(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IHttpRequestHeaderCollection_local))
    {
        *out = &impl->IHttpRequestHeaderCollection_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    if (IsEqualGUID(iid, &IID_IMap_HSTRING_HSTRING_local))
    {
        *out = &impl->IMap_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI headers_AddRef(IHttpRequestHeaderCollection_stub *iface)
{
    struct http_request_header_collection *impl = impl_from_IHttpRequestHeaderCollection(iface);
    return InterlockedIncrement(&impl->ref);
}

static ULONG WINAPI headers_Release(IHttpRequestHeaderCollection_stub *iface)
{
    struct http_request_header_collection *impl = impl_from_IHttpRequestHeaderCollection(iface);
    ULONG ref = InterlockedDecrement(&impl->ref);
    if (!ref) free(impl);
    return ref;
}

static HRESULT WINAPI headers_GetIids(IHttpRequestHeaderCollection_stub *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI headers_GetRuntimeClassName(IHttpRequestHeaderCollection_stub *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI headers_GetTrustLevel(IHttpRequestHeaderCollection_stub *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI headers_stub_notimpl(IHttpRequestHeaderCollection_stub *iface)
{
    FIXME("iface %p stub!\n", iface);
    return E_NOTIMPL;
}

static HRESULT WINAPI headers_Append(IHttpRequestHeaderCollection_stub *iface, HSTRING name, HSTRING value)
{
    TRACE("iface %p, name %s, value %s.\n", iface, debugstr_hstring(name), debugstr_hstring(value));
    return S_OK;
}

static HRESULT WINAPI headers_TryAppendWithoutValidation(IHttpRequestHeaderCollection_stub *iface, HSTRING name, HSTRING value, boolean *succeeded)
{
    TRACE("iface %p, name %s, value %s, succeeded %p.\n", iface, debugstr_hstring(name), debugstr_hstring(value), succeeded);
    if (succeeded) *succeeded = TRUE;
    return S_OK;
}

static const IHttpRequestHeaderCollection_stubVtbl headers_vtbl =
{
    headers_QueryInterface,
    headers_AddRef,
    headers_Release,
    headers_GetIids,
    headers_GetRuntimeClassName,
    headers_GetTrustLevel,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_stub_notimpl,
    headers_Append,
    headers_TryAppendWithoutValidation,
};

static inline struct http_request_header_collection *headers_from_IMap(IMap_HSTRING_HSTRING_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_request_header_collection, IMap_iface);
}

static HRESULT WINAPI hmap_QueryInterface(IMap_HSTRING_HSTRING_stub *iface, REFIID iid, void **out)
{
    struct http_request_header_collection *impl = headers_from_IMap(iface);
    return headers_QueryInterface(&impl->IHttpRequestHeaderCollection_iface, iid, out);
}

static ULONG WINAPI hmap_AddRef(IMap_HSTRING_HSTRING_stub *iface)
{
    struct http_request_header_collection *impl = headers_from_IMap(iface);
    return headers_AddRef(&impl->IHttpRequestHeaderCollection_iface);
}

static ULONG WINAPI hmap_Release(IMap_HSTRING_HSTRING_stub *iface)
{
    struct http_request_header_collection *impl = headers_from_IMap(iface);
    return headers_Release(&impl->IHttpRequestHeaderCollection_iface);
}

static HRESULT WINAPI hmap_GetIids(IMap_HSTRING_HSTRING_stub *iface, ULONG *iid_count, IID **iids)
{
    struct http_request_header_collection *impl = headers_from_IMap(iface);
    return headers_GetIids(&impl->IHttpRequestHeaderCollection_iface, iid_count, iids);
}

static HRESULT WINAPI hmap_GetRuntimeClassName(IMap_HSTRING_HSTRING_stub *iface, HSTRING *class_name)
{
    struct http_request_header_collection *impl = headers_from_IMap(iface);
    return headers_GetRuntimeClassName(&impl->IHttpRequestHeaderCollection_iface, class_name);
}

static HRESULT WINAPI hmap_GetTrustLevel(IMap_HSTRING_HSTRING_stub *iface, TrustLevel *trust_level)
{
    struct http_request_header_collection *impl = headers_from_IMap(iface);
    return headers_GetTrustLevel(&impl->IHttpRequestHeaderCollection_iface, trust_level);
}

static HRESULT WINAPI hmap_Lookup(IMap_HSTRING_HSTRING_stub *iface, HSTRING key, HSTRING *value)
{
    if (value) *value = NULL;
    return E_BOUNDS;
}

static HRESULT WINAPI hmap_get_Size(IMap_HSTRING_HSTRING_stub *iface, UINT32 *size)
{
    if (!size) return E_POINTER;
    *size = 0;
    return S_OK;
}

static HRESULT WINAPI hmap_HasKey(IMap_HSTRING_HSTRING_stub *iface, HSTRING key, boolean *found)
{
    if (!found) return E_POINTER;
    *found = FALSE;
    return S_OK;
}

static HRESULT WINAPI hmap_GetView(IMap_HSTRING_HSTRING_stub *iface, void **view)
{
    if (view) *view = NULL;
    return E_NOTIMPL;
}

static HRESULT WINAPI hmap_Insert(IMap_HSTRING_HSTRING_stub *iface, HSTRING key, HSTRING value, boolean *replaced)
{
    if (replaced) *replaced = FALSE;
    return S_OK;
}

static HRESULT WINAPI hmap_Remove(IMap_HSTRING_HSTRING_stub *iface, HSTRING key)
{
    return S_OK;
}

static HRESULT WINAPI hmap_Clear(IMap_HSTRING_HSTRING_stub *iface)
{
    return S_OK;
}

static const IMap_HSTRING_HSTRING_stubVtbl hmap_vtbl =
{
    hmap_QueryInterface,
    hmap_AddRef,
    hmap_Release,
    hmap_GetIids,
    hmap_GetRuntimeClassName,
    hmap_GetTrustLevel,
    hmap_Lookup,
    hmap_get_Size,
    hmap_HasKey,
    hmap_GetView,
    hmap_Insert,
    hmap_Remove,
    hmap_Clear,
};

static HRESULT create_http_request_header_collection(void **out)
{
    struct http_request_header_collection *impl;

    if (!out) return E_POINTER;
    *out = NULL;

    if (!(impl = calloc(1, sizeof(*impl))))
        return E_OUTOFMEMORY;

    impl->IHttpRequestHeaderCollection_iface.lpVtbl = &headers_vtbl;
    impl->IMap_iface.lpVtbl = &hmap_vtbl;
    impl->ref = 1;
    *out = &impl->IHttpRequestHeaderCollection_iface;
    return S_OK;
}

/* Windows.Web.Http.HttpRequestMessage */

typedef struct IHttpRequestMessage_stub IHttpRequestMessage_stub;
typedef struct IHttpRequestMessage_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IHttpRequestMessage_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpRequestMessage_stub *);
    ULONG   (WINAPI *Release)(IHttpRequestMessage_stub *);
    HRESULT (WINAPI *GetIids)(IHttpRequestMessage_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpRequestMessage_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpRequestMessage_stub *, TrustLevel *);
    HRESULT (WINAPI *get_Content)(IHttpRequestMessage_stub *, void **);
    HRESULT (WINAPI *put_Content)(IHttpRequestMessage_stub *, void *);
    HRESULT (WINAPI *get_Headers)(IHttpRequestMessage_stub *, void **);
    HRESULT (WINAPI *get_Method)(IHttpRequestMessage_stub *, void **);
    HRESULT (WINAPI *put_Method)(IHttpRequestMessage_stub *, void *);
    HRESULT (WINAPI *get_Properties)(IHttpRequestMessage_stub *, void **);
    HRESULT (WINAPI *get_RequestUri)(IHttpRequestMessage_stub *, void **);
    HRESULT (WINAPI *put_RequestUri)(IHttpRequestMessage_stub *, void *);
    HRESULT (WINAPI *get_TransportInformation)(IHttpRequestMessage_stub *, void **);
} IHttpRequestMessage_stubVtbl;

struct IHttpRequestMessage_stub
{
    const IHttpRequestMessage_stubVtbl *lpVtbl;
};

struct http_request_message
{
    IHttpRequestMessage_stub IHttpRequestMessage_iface;
    IClosable IClosable_iface;
    LONG ref;
    IUnknown *content;
    IUnknown *method;
    IUnknown *uri;
    void *headers;
    void *properties;
};

static inline struct http_request_message *impl_from_IHttpRequestMessage(IHttpRequestMessage_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_request_message, IHttpRequestMessage_iface);
}

static HRESULT WINAPI req_QueryInterface(IHttpRequestMessage_stub *iface, REFIID iid, void **out)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IHttpRequestMessage_local))
    {
        *out = &impl->IHttpRequestMessage_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    if (IsEqualGUID(iid, &IID_IClosable))
    {
        *out = &impl->IClosable_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI req_AddRef(IHttpRequestMessage_stub *iface)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);
    return InterlockedIncrement(&impl->ref);
}

static ULONG WINAPI req_Release(IHttpRequestMessage_stub *iface)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);
    ULONG ref = InterlockedDecrement(&impl->ref);
    if (!ref)
    {
        if (impl->properties)
            IUnknown_Release((IUnknown *)impl->properties);
        if (impl->headers)
            IUnknown_Release((IUnknown *)impl->headers);
        if (impl->content)
            IUnknown_Release(impl->content);
        if (impl->method)
            IUnknown_Release(impl->method);
        if (impl->uri)
            IUnknown_Release(impl->uri);
        free(impl);
    }
    return ref;
}

static HRESULT WINAPI req_GetIids(IHttpRequestMessage_stub *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI req_GetRuntimeClassName(IHttpRequestMessage_stub *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI req_GetTrustLevel(IHttpRequestMessage_stub *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI req_get_Content(IHttpRequestMessage_stub *iface, void **value)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);
    if (!value) return E_POINTER;
    if (impl->content) IUnknown_AddRef(impl->content);
    *value = impl->content;
    return S_OK;
}

static HRESULT WINAPI req_put_Content(IHttpRequestMessage_stub *iface, void *value)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);
    if (value) IUnknown_AddRef((IUnknown *)value);
    if (impl->content) IUnknown_Release(impl->content);
    impl->content = (IUnknown *)value;
    return S_OK;
}

static HRESULT WINAPI req_get_Headers(IHttpRequestMessage_stub *iface, void **value)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);
    TRACE("iface %p, value %p.\n", iface, value);
    if (!value) return E_POINTER;
    IUnknown_AddRef((IUnknown *)impl->headers);
    *value = impl->headers;
    return S_OK;
}

static HRESULT WINAPI req_get_Method(IHttpRequestMessage_stub *iface, void **value)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);
    if (!value) return E_POINTER;
    if (impl->method) IUnknown_AddRef(impl->method);
    *value = impl->method;
    return S_OK;
}

static HRESULT WINAPI req_put_Method(IHttpRequestMessage_stub *iface, void *value)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);
    if (value) IUnknown_AddRef((IUnknown *)value);
    if (impl->method) IUnknown_Release(impl->method);
    impl->method = (IUnknown *)value;
    return S_OK;
}

static HRESULT WINAPI req_get_Properties(IHttpRequestMessage_stub *iface, void **value)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);
    TRACE("iface %p, value %p.\n", iface, value);
    if (!value) return E_POINTER;
    IUnknown_AddRef((IUnknown *)impl->properties);
    *value = impl->properties;
    return S_OK;
}

static HRESULT WINAPI req_get_RequestUri(IHttpRequestMessage_stub *iface, void **value)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);
    if (!value) return E_POINTER;
    if (impl->uri) IUnknown_AddRef(impl->uri);
    *value = impl->uri;
    return S_OK;
}

static HRESULT WINAPI req_put_RequestUri(IHttpRequestMessage_stub *iface, void *value)
{
    struct http_request_message *impl = impl_from_IHttpRequestMessage(iface);
    if (value) IUnknown_AddRef((IUnknown *)value);
    if (impl->uri) IUnknown_Release(impl->uri);
    impl->uri = (IUnknown *)value;
    return S_OK;
}

static HRESULT WINAPI req_get_TransportInformation(IHttpRequestMessage_stub *iface, void **value)
{
    FIXME("iface %p, value %p stub!\n", iface, value);
    if (value) *value = NULL;
    return E_NOTIMPL;
}

static const IHttpRequestMessage_stubVtbl req_vtbl =
{
    req_QueryInterface,
    req_AddRef,
    req_Release,
    req_GetIids,
    req_GetRuntimeClassName,
    req_GetTrustLevel,
    req_get_Content,
    req_put_Content,
    req_get_Headers,
    req_get_Method,
    req_put_Method,
    req_get_Properties,
    req_get_RequestUri,
    req_put_RequestUri,
    req_get_TransportInformation,
};

static inline struct http_request_message *req_from_IClosable(IClosable *iface)
{
    return CONTAINING_RECORD(iface, struct http_request_message, IClosable_iface);
}

static HRESULT WINAPI req_closable_QueryInterface(IClosable *iface, REFIID iid, void **out)
{
    struct http_request_message *impl = req_from_IClosable(iface);
    return req_QueryInterface(&impl->IHttpRequestMessage_iface, iid, out);
}

static ULONG WINAPI req_closable_AddRef(IClosable *iface)
{
    struct http_request_message *impl = req_from_IClosable(iface);
    return req_AddRef(&impl->IHttpRequestMessage_iface);
}

static ULONG WINAPI req_closable_Release(IClosable *iface)
{
    struct http_request_message *impl = req_from_IClosable(iface);
    return req_Release(&impl->IHttpRequestMessage_iface);
}

static HRESULT WINAPI req_closable_GetIids(IClosable *iface, ULONG *iid_count, IID **iids)
{
    struct http_request_message *impl = req_from_IClosable(iface);
    return req_GetIids(&impl->IHttpRequestMessage_iface, iid_count, iids);
}

static HRESULT WINAPI req_closable_GetRuntimeClassName(IClosable *iface, HSTRING *class_name)
{
    struct http_request_message *impl = req_from_IClosable(iface);
    return req_GetRuntimeClassName(&impl->IHttpRequestMessage_iface, class_name);
}

static HRESULT WINAPI req_closable_GetTrustLevel(IClosable *iface, TrustLevel *trust_level)
{
    struct http_request_message *impl = req_from_IClosable(iface);
    return req_GetTrustLevel(&impl->IHttpRequestMessage_iface, trust_level);
}

static HRESULT WINAPI req_closable_Close(IClosable *iface)
{
    TRACE("iface %p.\n", iface);
    return S_OK;
}

static const IClosableVtbl req_closable_vtbl =
{
    req_closable_QueryInterface,
    req_closable_AddRef,
    req_closable_Release,
    req_closable_GetIids,
    req_closable_GetRuntimeClassName,
    req_closable_GetTrustLevel,
    req_closable_Close,
};

static HRESULT create_http_request_message(IUnknown *method, IUnknown *uri, IHttpRequestMessage_stub **out)
{
    struct http_request_message *impl;
    HRESULT hr;

    if (!out) return E_POINTER;
    *out = NULL;

    if (!(impl = calloc(1, sizeof(*impl))))
        return E_OUTOFMEMORY;

    if (FAILED(hr = create_http_request_header_collection(&impl->headers)))
    {
        free(impl);
        return hr;
    }

    if (FAILED(hr = create_http_property_map(&impl->properties)))
    {
        IUnknown_Release((IUnknown *)impl->headers);
        free(impl);
        return hr;
    }

    impl->IHttpRequestMessage_iface.lpVtbl = &req_vtbl;
    impl->IClosable_iface.lpVtbl = &req_closable_vtbl;
    impl->ref = 1;
    if (method)
    {
        IUnknown_AddRef(method);
        impl->method = method;
    }
    if (uri)
    {
        IUnknown_AddRef(uri);
        impl->uri = uri;
    }

    *out = &impl->IHttpRequestMessage_iface;
    return S_OK;
}

typedef struct IHttpRequestMessageFactory_stub IHttpRequestMessageFactory_stub;
typedef struct IHttpRequestMessageFactory_stubVtbl
{
    HRESULT (WINAPI *QueryInterface)(IHttpRequestMessageFactory_stub *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(IHttpRequestMessageFactory_stub *);
    ULONG   (WINAPI *Release)(IHttpRequestMessageFactory_stub *);
    HRESULT (WINAPI *GetIids)(IHttpRequestMessageFactory_stub *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(IHttpRequestMessageFactory_stub *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(IHttpRequestMessageFactory_stub *, TrustLevel *);
    HRESULT (WINAPI *Create)(IHttpRequestMessageFactory_stub *, void *, void *, IHttpRequestMessage_stub **);
} IHttpRequestMessageFactory_stubVtbl;

struct IHttpRequestMessageFactory_stub
{
    const IHttpRequestMessageFactory_stubVtbl *lpVtbl;
};

struct http_request_message_factory
{
    IActivationFactory IActivationFactory_iface;
    IHttpRequestMessageFactory_stub IHttpRequestMessageFactory_iface;
    LONG ref;
};

static inline struct http_request_message_factory *impl_from_req_IActivationFactory(IActivationFactory *iface)
{
    return CONTAINING_RECORD(iface, struct http_request_message_factory, IActivationFactory_iface);
}

static HRESULT WINAPI req_factory_QueryInterface(IActivationFactory *iface, REFIID iid, void **out)
{
    struct http_request_message_factory *impl = impl_from_req_IActivationFactory(iface);

    TRACE("iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID(iid, &IID_IUnknown) ||
        IsEqualGUID(iid, &IID_IInspectable) ||
        IsEqualGUID(iid, &IID_IAgileObject) ||
        IsEqualGUID(iid, &IID_IActivationFactory))
    {
        *out = &impl->IActivationFactory_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    if (IsEqualGUID(iid, &IID_IHttpRequestMessageFactory_local))
    {
        *out = &impl->IHttpRequestMessageFactory_iface;
        InterlockedIncrement(&impl->ref);
        return S_OK;
    }

    FIXME("%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid(iid));
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI req_factory_AddRef(IActivationFactory *iface)
{
    struct http_request_message_factory *impl = impl_from_req_IActivationFactory(iface);
    return InterlockedIncrement(&impl->ref);
}

static ULONG WINAPI req_factory_Release(IActivationFactory *iface)
{
    struct http_request_message_factory *impl = impl_from_req_IActivationFactory(iface);
    return InterlockedDecrement(&impl->ref);
}

static HRESULT WINAPI req_factory_GetIids(IActivationFactory *iface, ULONG *iid_count, IID **iids)
{
    FIXME("iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids);
    return E_NOTIMPL;
}

static HRESULT WINAPI req_factory_GetRuntimeClassName(IActivationFactory *iface, HSTRING *class_name)
{
    FIXME("iface %p, class_name %p stub!\n", iface, class_name);
    return E_NOTIMPL;
}

static HRESULT WINAPI req_factory_GetTrustLevel(IActivationFactory *iface, TrustLevel *trust_level)
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI req_factory_ActivateInstance(IActivationFactory *iface, IInspectable **instance)
{
    IHttpRequestMessage_stub *req = NULL;
    HRESULT hr;

    TRACE("iface %p, instance %p.\n", iface, instance);
    if (!instance) return E_POINTER;
    *instance = NULL;

    hr = create_http_request_message(NULL, NULL, &req);
    if (SUCCEEDED(hr))
        *instance = (IInspectable *)req;
    return hr;
}

static const IActivationFactoryVtbl req_activation_factory_vtbl =
{
    req_factory_QueryInterface,
    req_factory_AddRef,
    req_factory_Release,
    req_factory_GetIids,
    req_factory_GetRuntimeClassName,
    req_factory_GetTrustLevel,
    req_factory_ActivateInstance,
};

static inline struct http_request_message_factory *impl_from_IHttpRequestMessageFactory(IHttpRequestMessageFactory_stub *iface)
{
    return CONTAINING_RECORD(iface, struct http_request_message_factory, IHttpRequestMessageFactory_iface);
}

static HRESULT WINAPI hrm_factory_QueryInterface(IHttpRequestMessageFactory_stub *iface, REFIID iid, void **out)
{
    struct http_request_message_factory *impl = impl_from_IHttpRequestMessageFactory(iface);
    return req_factory_QueryInterface(&impl->IActivationFactory_iface, iid, out);
}

static ULONG WINAPI hrm_factory_AddRef(IHttpRequestMessageFactory_stub *iface)
{
    struct http_request_message_factory *impl = impl_from_IHttpRequestMessageFactory(iface);
    return req_factory_AddRef(&impl->IActivationFactory_iface);
}

static ULONG WINAPI hrm_factory_Release(IHttpRequestMessageFactory_stub *iface)
{
    struct http_request_message_factory *impl = impl_from_IHttpRequestMessageFactory(iface);
    return req_factory_Release(&impl->IActivationFactory_iface);
}

static HRESULT WINAPI hrm_factory_GetIids(IHttpRequestMessageFactory_stub *iface, ULONG *iid_count, IID **iids)
{
    struct http_request_message_factory *impl = impl_from_IHttpRequestMessageFactory(iface);
    return req_factory_GetIids(&impl->IActivationFactory_iface, iid_count, iids);
}

static HRESULT WINAPI hrm_factory_GetRuntimeClassName(IHttpRequestMessageFactory_stub *iface, HSTRING *class_name)
{
    struct http_request_message_factory *impl = impl_from_IHttpRequestMessageFactory(iface);
    return req_factory_GetRuntimeClassName(&impl->IActivationFactory_iface, class_name);
}

static HRESULT WINAPI hrm_factory_GetTrustLevel(IHttpRequestMessageFactory_stub *iface, TrustLevel *trust_level)
{
    struct http_request_message_factory *impl = impl_from_IHttpRequestMessageFactory(iface);
    return req_factory_GetTrustLevel(&impl->IActivationFactory_iface, trust_level);
}

static HRESULT WINAPI hrm_factory_Create(IHttpRequestMessageFactory_stub *iface, void *method, void *uri, IHttpRequestMessage_stub **value)
{
    TRACE("iface %p, method %p, uri %p, value %p.\n", iface, method, uri, value);
    return create_http_request_message((IUnknown *)method, (IUnknown *)uri, value);
}

static const IHttpRequestMessageFactory_stubVtbl hrm_factory_vtbl =
{
    hrm_factory_QueryInterface,
    hrm_factory_AddRef,
    hrm_factory_Release,
    hrm_factory_GetIids,
    hrm_factory_GetRuntimeClassName,
    hrm_factory_GetTrustLevel,
    hrm_factory_Create,
};

static struct http_request_message_factory http_request_message_factory_impl =
{
    {&req_activation_factory_vtbl},
    {&hrm_factory_vtbl},
    1,
};

IActivationFactory *http_request_message_factory = &http_request_message_factory_impl.IActivationFactory_iface;
