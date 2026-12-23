/* WinRT Windows.Data.Json.JsonArray Implementation
 *
 * Copyright (C) 2026 Olivia Ryan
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

struct json_array
{
    IJsonArray IJsonArray_iface;
    IJsonValue IJsonValue_iface;
    IVector_IJsonValue IVector_iface;
    IVectorView_IJsonValue IVectorView_iface;
    IIterable_IJsonValue IIterable_iface;
    IStringable IStringable_iface;
    LONG ref;
    IJsonValue **elements;
    ULONG capacity;
    ULONG length;
};

static inline struct json_array *impl_from_IJsonArray( IJsonArray *iface )
{
    return CONTAINING_RECORD( iface, struct json_array, IJsonArray_iface );
}

static inline struct json_array *impl_from_IJsonValue( IJsonValue *iface )
{
    return CONTAINING_RECORD( iface, struct json_array, IJsonValue_iface );
}

static inline struct json_array *impl_from_IVector( IVector_IJsonValue *iface )
{
    return CONTAINING_RECORD( iface, struct json_array, IVector_iface );
}

static inline struct json_array *impl_from_IVectorView( IVectorView_IJsonValue *iface )
{
    return CONTAINING_RECORD( iface, struct json_array, IVectorView_iface );
}

static inline struct json_array *impl_from_IIterable( IIterable_IJsonValue *iface )
{
    return CONTAINING_RECORD( iface, struct json_array, IIterable_iface );
}

static inline struct json_array *impl_from_IStringable( IStringable *iface )
{
    return CONTAINING_RECORD( iface, struct json_array, IStringable_iface );
}

static HRESULT json_array_ensure_capacity( struct json_array *impl, UINT32 needed )
{
    if (needed > impl->capacity)
    {
        UINT32 capacity = max( 32, max( needed, impl->capacity * 3 / 2 ) );
        IJsonValue **new = realloc( impl->elements, capacity * sizeof(*new) );
        if (!new) return E_OUTOFMEMORY;
        impl->elements = new;
        impl->capacity = capacity;
    }
    return S_OK;
}

HRESULT json_array_push( IJsonArray *iface, IJsonValue *value )
{
    struct json_array *impl = impl_from_IJsonArray( iface );
    HRESULT hr;

    TRACE( "iface %p, value %p.\n", iface, value );

    if (FAILED(hr = json_array_ensure_capacity( impl, impl->length + 1 ))) return hr;
    impl->elements[impl->length++] = value;
    if (value) IJsonValue_AddRef( value );
    return S_OK;
}

HRESULT json_array_stringify( IJsonArray *iface, HSTRING *value )
{
    struct json_array *impl = impl_from_IJsonArray( iface );
    WCHAR *buf = NULL;
    SIZE_T len = 0, cap = 0;
    HRESULT hr;
    ULONG i;

    if (!value) return E_POINTER;
    *value = NULL;

    if (FAILED(hr = json_strbuf_append( &buf, &len, &cap, L"[", 1 ))) return hr;
    for (i = 0; i < impl->length; i++)
    {
        if (i && FAILED(hr = json_strbuf_append( &buf, &len, &cap, L",", 1 ))) goto done;
        if (!impl->elements[i])
        {
            if (FAILED(hr = json_strbuf_append( &buf, &len, &cap, L"null", 4 ))) goto done;
        }
        else
        {
            HSTRING elem = NULL;
            UINT32 elen = 0;
            const WCHAR *raw;
            if (FAILED(hr = IJsonValue_Stringify( impl->elements[i], &elem ))) goto done;
            raw = WindowsGetStringRawBuffer( elem, &elen );
            hr = json_strbuf_append( &buf, &len, &cap, raw, elen );
            WindowsDeleteString( elem );
            if (FAILED(hr)) goto done;
        }
    }
    if (FAILED(hr = json_strbuf_append( &buf, &len, &cap, L"]", 1 ))) goto done;
    hr = WindowsCreateString( buf, len, value );
done:
    free( buf );
    return hr;
}

static HRESULT WINAPI json_array_QueryInterface( IJsonArray *iface, REFIID iid, void **out )
{
    struct json_array *impl = impl_from_IJsonArray( iface );

    TRACE( "iface %p, iid %s, out %p.\n", iface, debugstr_guid( iid ), out );

    if (!out) return E_POINTER;
    if (IsEqualGUID( iid, &IID_IUnknown ) ||
        IsEqualGUID( iid, &IID_IInspectable ) ||
        IsEqualGUID( iid, &IID_IAgileObject ) ||
        IsEqualGUID( iid, &IID_IJsonArray ))
    {
        *out = &impl->IJsonArray_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    if (IsEqualGUID( iid, &IID_IJsonValue ))
    {
        *out = &impl->IJsonValue_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    if (IsEqualGUID( iid, &IID_IVector_IJsonValue ))
    {
        *out = &impl->IVector_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    if (IsEqualGUID( iid, &IID_IVectorView_IJsonValue ))
    {
        *out = &impl->IVectorView_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    if (IsEqualGUID( iid, &IID_IIterable_IJsonValue ))
    {
        *out = &impl->IIterable_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    if (IsEqualGUID( iid, &IID_IStringable ))
    {
        *out = &impl->IStringable_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }

    FIXME( "%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid( iid ) );
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI json_array_AddRef( IJsonArray *iface )
{
    struct json_array *impl = impl_from_IJsonArray( iface );
    ULONG ref = InterlockedIncrement( &impl->ref );
    TRACE( "iface %p, ref %lu.\n", iface, ref );
    return ref;
}

static ULONG WINAPI json_array_Release( IJsonArray *iface )
{
    struct json_array *impl = impl_from_IJsonArray( iface );
    ULONG ref = InterlockedDecrement( &impl->ref );

    TRACE( "iface %p, ref %lu.\n", iface, ref );

    if (!ref)
    {
        for (UINT32 i = 0; i < impl->length; i++)
            if (impl->elements[i]) IJsonValue_Release( impl->elements[i] );

        free( impl->elements );
        free( impl );
    }
    return ref;
}

static HRESULT WINAPI json_array_GetIids( IJsonArray *iface, ULONG *iid_count, IID **iids )
{
    FIXME( "iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids );
    return E_NOTIMPL;
}

static HRESULT WINAPI json_array_GetRuntimeClassName( IJsonArray *iface, HSTRING *class_name )
{
    return WindowsCreateString( RuntimeClass_Windows_Data_Json_JsonArray,
                                wcslen( RuntimeClass_Windows_Data_Json_JsonArray ), class_name );
}

static HRESULT WINAPI json_array_GetTrustLevel( IJsonArray *iface, TrustLevel *trust_level )
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI json_array_GetObjectAt( IJsonArray *iface, UINT32 index, IJsonObject **value )
{
    struct json_array *impl = impl_from_IJsonArray( iface );

    TRACE( "iface %p, index %u, value %p\n", iface, index, value );

    if (!value) return E_INVALIDARG;
    if (index >= impl->length) return E_BOUNDS;
    if (!impl->elements[index]) return E_ILLEGAL_METHOD_CALL;

    return IJsonValue_GetObject( impl->elements[index], value );
}

static HRESULT WINAPI json_array_GetArrayAt( IJsonArray *iface, UINT32 index, IJsonArray **value )
{
    struct json_array *impl = impl_from_IJsonArray( iface );

    TRACE( "iface %p, index %u, value %p\n", iface, index, value );

    if (!value) return E_INVALIDARG;
    if (index >= impl->length) return E_BOUNDS;
    if (!impl->elements[index]) return E_ILLEGAL_METHOD_CALL;

    return IJsonValue_GetArray( impl->elements[index], value );
}

static HRESULT WINAPI json_array_GetStringAt( IJsonArray *iface, UINT32 index, HSTRING *value )
{
    struct json_array *impl = impl_from_IJsonArray( iface );

    TRACE( "iface %p, index %u, value %p\n", iface, index, value );

    if (!value) return E_INVALIDARG;
    if (index >= impl->length) return E_BOUNDS;
    if (!impl->elements[index]) return E_ILLEGAL_METHOD_CALL;

    return IJsonValue_GetString( impl->elements[index], value );
}

static HRESULT WINAPI json_array_GetNumberAt( IJsonArray *iface, UINT32 index, DOUBLE *value )
{
    struct json_array *impl = impl_from_IJsonArray( iface );

    TRACE( "iface %p, index %u, value %p\n", iface, index, value );

    if (!value) return E_INVALIDARG;
    if (index >= impl->length) return E_BOUNDS;
    if (!impl->elements[index]) return E_ILLEGAL_METHOD_CALL;

    return IJsonValue_GetNumber( impl->elements[index], value );
}

static HRESULT WINAPI json_array_GetBooleanAt( IJsonArray *iface, UINT32 index, boolean *value )
{
    struct json_array *impl = impl_from_IJsonArray( iface );

    TRACE( "iface %p, index %u, value %p\n", iface, index, value );

    if (!value) return E_INVALIDARG;
    if (index >= impl->length) return E_BOUNDS;
    if (!impl->elements[index]) return E_ILLEGAL_METHOD_CALL;

    return IJsonValue_GetBoolean( impl->elements[index], value );
}

static const struct IJsonArrayVtbl json_array_vtbl =
{
    json_array_QueryInterface,
    json_array_AddRef,
    json_array_Release,
    /* IInspectable methods */
    json_array_GetIids,
    json_array_GetRuntimeClassName,
    json_array_GetTrustLevel,
    /* IJsonArray methods */
    json_array_GetObjectAt,
    json_array_GetArrayAt,
    json_array_GetStringAt,
    json_array_GetNumberAt,
    json_array_GetBooleanAt,
};

/* IJsonValue for JsonArray */
static HRESULT WINAPI ja_value_QueryInterface( IJsonValue *iface, REFIID iid, void **out )
{
    return json_array_QueryInterface( &impl_from_IJsonValue( iface )->IJsonArray_iface, iid, out );
}
static ULONG WINAPI ja_value_AddRef( IJsonValue *iface )
{
    return json_array_AddRef( &impl_from_IJsonValue( iface )->IJsonArray_iface );
}
static ULONG WINAPI ja_value_Release( IJsonValue *iface )
{
    return json_array_Release( &impl_from_IJsonValue( iface )->IJsonArray_iface );
}
static HRESULT WINAPI ja_value_GetIids( IJsonValue *iface, ULONG *iid_count, IID **iids )
{
    return json_array_GetIids( &impl_from_IJsonValue( iface )->IJsonArray_iface, iid_count, iids );
}
static HRESULT WINAPI ja_value_GetRuntimeClassName( IJsonValue *iface, HSTRING *class_name )
{
    return json_array_GetRuntimeClassName( &impl_from_IJsonValue( iface )->IJsonArray_iface, class_name );
}
static HRESULT WINAPI ja_value_GetTrustLevel( IJsonValue *iface, TrustLevel *trust_level )
{
    return json_array_GetTrustLevel( &impl_from_IJsonValue( iface )->IJsonArray_iface, trust_level );
}
static HRESULT WINAPI ja_value_get_ValueType( IJsonValue *iface, JsonValueType *value )
{
    if (!value) return E_POINTER;
    *value = JsonValueType_Array;
    return S_OK;
}
static HRESULT WINAPI ja_value_Stringify( IJsonValue *iface, HSTRING *value )
{
    return json_array_stringify( &impl_from_IJsonValue( iface )->IJsonArray_iface, value );
}
static HRESULT WINAPI ja_value_GetString( IJsonValue *iface, HSTRING *value )
{
    return E_ILLEGAL_METHOD_CALL;
}
static HRESULT WINAPI ja_value_GetNumber( IJsonValue *iface, DOUBLE *value )
{
    return E_ILLEGAL_METHOD_CALL;
}
static HRESULT WINAPI ja_value_GetBoolean( IJsonValue *iface, boolean *value )
{
    return E_ILLEGAL_METHOD_CALL;
}
static HRESULT WINAPI ja_value_GetArray( IJsonValue *iface, IJsonArray **value )
{
    struct json_array *impl = impl_from_IJsonValue( iface );
    if (!value) return E_POINTER;
    json_array_AddRef( &impl->IJsonArray_iface );
    *value = &impl->IJsonArray_iface;
    return S_OK;
}
static HRESULT WINAPI ja_value_GetObject( IJsonValue *iface, IJsonObject **value )
{
    return E_ILLEGAL_METHOD_CALL;
}
static const struct IJsonValueVtbl ja_value_vtbl =
{
    ja_value_QueryInterface,
    ja_value_AddRef,
    ja_value_Release,
    ja_value_GetIids,
    ja_value_GetRuntimeClassName,
    ja_value_GetTrustLevel,
    ja_value_get_ValueType,
    ja_value_Stringify,
    ja_value_GetString,
    ja_value_GetNumber,
    ja_value_GetBoolean,
    ja_value_GetArray,
    ja_value_GetObject,
};

/* IStringable for JsonArray */
static HRESULT WINAPI ja_stringable_QueryInterface( IStringable *iface, REFIID iid, void **out )
{
    return json_array_QueryInterface( &impl_from_IStringable( iface )->IJsonArray_iface, iid, out );
}
static ULONG WINAPI ja_stringable_AddRef( IStringable *iface )
{
    return json_array_AddRef( &impl_from_IStringable( iface )->IJsonArray_iface );
}
static ULONG WINAPI ja_stringable_Release( IStringable *iface )
{
    return json_array_Release( &impl_from_IStringable( iface )->IJsonArray_iface );
}
static HRESULT WINAPI ja_stringable_GetIids( IStringable *iface, ULONG *iid_count, IID **iids )
{
    return json_array_GetIids( &impl_from_IStringable( iface )->IJsonArray_iface, iid_count, iids );
}
static HRESULT WINAPI ja_stringable_GetRuntimeClassName( IStringable *iface, HSTRING *class_name )
{
    return json_array_GetRuntimeClassName( &impl_from_IStringable( iface )->IJsonArray_iface, class_name );
}
static HRESULT WINAPI ja_stringable_GetTrustLevel( IStringable *iface, TrustLevel *trust_level )
{
    return json_array_GetTrustLevel( &impl_from_IStringable( iface )->IJsonArray_iface, trust_level );
}
static HRESULT WINAPI ja_stringable_ToString( IStringable *iface, HSTRING *value )
{
    return json_array_stringify( &impl_from_IStringable( iface )->IJsonArray_iface, value );
}
static const struct IStringableVtbl ja_stringable_vtbl =
{
    ja_stringable_QueryInterface,
    ja_stringable_AddRef,
    ja_stringable_Release,
    ja_stringable_GetIids,
    ja_stringable_GetRuntimeClassName,
    ja_stringable_GetTrustLevel,
    ja_stringable_ToString,
};

/* IIterator<IJsonValue*> */
struct json_array_iterator
{
    IIterator_IJsonValue IIterator_iface;
    LONG ref;
    struct json_array *array;
    UINT32 index;
};

static inline struct json_array_iterator *iter_from_IIterator( IIterator_IJsonValue *iface )
{
    return CONTAINING_RECORD( iface, struct json_array_iterator, IIterator_iface );
}

static HRESULT WINAPI ja_iter_QueryInterface( IIterator_IJsonValue *iface, REFIID iid, void **out )
{
    if (!out) return E_POINTER;
    if (IsEqualGUID( iid, &IID_IUnknown ) ||
        IsEqualGUID( iid, &IID_IInspectable ) ||
        IsEqualGUID( iid, &IID_IAgileObject ) ||
        IsEqualGUID( iid, &IID_IIterator_IJsonValue ))
    {
        *out = iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    *out = NULL;
    return E_NOINTERFACE;
}
static ULONG WINAPI ja_iter_AddRef( IIterator_IJsonValue *iface )
{
    struct json_array_iterator *iter = iter_from_IIterator( iface );
    return InterlockedIncrement( &iter->ref );
}
static ULONG WINAPI ja_iter_Release( IIterator_IJsonValue *iface )
{
    struct json_array_iterator *iter = iter_from_IIterator( iface );
    ULONG ref = InterlockedDecrement( &iter->ref );
    if (!ref)
    {
        json_array_Release( &iter->array->IJsonArray_iface );
        free( iter );
    }
    return ref;
}
static HRESULT WINAPI ja_iter_GetIids( IIterator_IJsonValue *iface, ULONG *iid_count, IID **iids )
{
    return E_NOTIMPL;
}
static HRESULT WINAPI ja_iter_GetRuntimeClassName( IIterator_IJsonValue *iface, HSTRING *class_name )
{
    return E_NOTIMPL;
}
static HRESULT WINAPI ja_iter_GetTrustLevel( IIterator_IJsonValue *iface, TrustLevel *trust_level )
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}
static HRESULT WINAPI ja_iter_get_Current( IIterator_IJsonValue *iface, IJsonValue **value )
{
    struct json_array_iterator *iter = iter_from_IIterator( iface );
    if (!value) return E_POINTER;
    if (iter->index >= iter->array->length) return E_BOUNDS;
    *value = iter->array->elements[iter->index];
    if (*value) IJsonValue_AddRef( *value );
    return S_OK;
}
static HRESULT WINAPI ja_iter_get_HasCurrent( IIterator_IJsonValue *iface, boolean *value )
{
    struct json_array_iterator *iter = iter_from_IIterator( iface );
    if (!value) return E_POINTER;
    *value = iter->index < iter->array->length;
    return S_OK;
}
static HRESULT WINAPI ja_iter_MoveNext( IIterator_IJsonValue *iface, boolean *value )
{
    struct json_array_iterator *iter = iter_from_IIterator( iface );
    if (!value) return E_POINTER;
    if (iter->index < iter->array->length) iter->index++;
    *value = iter->index < iter->array->length;
    return S_OK;
}
static HRESULT WINAPI ja_iter_GetMany( IIterator_IJsonValue *iface, UINT32 items_size, IJsonValue **items, UINT32 *value )
{
    struct json_array_iterator *iter = iter_from_IIterator( iface );
    UINT32 count = 0;
    if (!value) return E_POINTER;
    while (count < items_size && iter->index < iter->array->length)
    {
        items[count] = iter->array->elements[iter->index++];
        if (items[count]) IJsonValue_AddRef( items[count] );
        count++;
    }
    *value = count;
    return S_OK;
}
static const struct __FIIterator_1_Windows__CData__CJson__CIJsonValueVtbl ja_iter_vtbl =
{
    ja_iter_QueryInterface,
    ja_iter_AddRef,
    ja_iter_Release,
    ja_iter_GetIids,
    ja_iter_GetRuntimeClassName,
    ja_iter_GetTrustLevel,
    ja_iter_get_Current,
    ja_iter_get_HasCurrent,
    ja_iter_MoveNext,
    ja_iter_GetMany,
};

/* IIterable<IJsonValue*> */
static HRESULT WINAPI ja_iterable_QueryInterface( IIterable_IJsonValue *iface, REFIID iid, void **out )
{
    return json_array_QueryInterface( &impl_from_IIterable( iface )->IJsonArray_iface, iid, out );
}
static ULONG WINAPI ja_iterable_AddRef( IIterable_IJsonValue *iface )
{
    return json_array_AddRef( &impl_from_IIterable( iface )->IJsonArray_iface );
}
static ULONG WINAPI ja_iterable_Release( IIterable_IJsonValue *iface )
{
    return json_array_Release( &impl_from_IIterable( iface )->IJsonArray_iface );
}
static HRESULT WINAPI ja_iterable_GetIids( IIterable_IJsonValue *iface, ULONG *iid_count, IID **iids )
{
    return json_array_GetIids( &impl_from_IIterable( iface )->IJsonArray_iface, iid_count, iids );
}
static HRESULT WINAPI ja_iterable_GetRuntimeClassName( IIterable_IJsonValue *iface, HSTRING *class_name )
{
    return json_array_GetRuntimeClassName( &impl_from_IIterable( iface )->IJsonArray_iface, class_name );
}
static HRESULT WINAPI ja_iterable_GetTrustLevel( IIterable_IJsonValue *iface, TrustLevel *trust_level )
{
    return json_array_GetTrustLevel( &impl_from_IIterable( iface )->IJsonArray_iface, trust_level );
}
static HRESULT WINAPI ja_iterable_First( IIterable_IJsonValue *iface, IIterator_IJsonValue **value )
{
    struct json_array *impl = impl_from_IIterable( iface );
    struct json_array_iterator *iter;
    if (!value) return E_POINTER;
    if (!(iter = calloc( 1, sizeof(*iter) ))) return E_OUTOFMEMORY;
    iter->IIterator_iface.lpVtbl = &ja_iter_vtbl;
    iter->ref = 1;
    iter->array = impl;
    iter->index = 0;
    json_array_AddRef( &impl->IJsonArray_iface );
    *value = &iter->IIterator_iface;
    return S_OK;
}
static const struct __FIIterable_1_Windows__CData__CJson__CIJsonValueVtbl ja_iterable_vtbl =
{
    ja_iterable_QueryInterface,
    ja_iterable_AddRef,
    ja_iterable_Release,
    ja_iterable_GetIids,
    ja_iterable_GetRuntimeClassName,
    ja_iterable_GetTrustLevel,
    ja_iterable_First,
};

/* IVector<IJsonValue*> */
static HRESULT WINAPI ja_vec_QueryInterface( IVector_IJsonValue *iface, REFIID iid, void **out )
{
    return json_array_QueryInterface( &impl_from_IVector( iface )->IJsonArray_iface, iid, out );
}
static ULONG WINAPI ja_vec_AddRef( IVector_IJsonValue *iface )
{
    return json_array_AddRef( &impl_from_IVector( iface )->IJsonArray_iface );
}
static ULONG WINAPI ja_vec_Release( IVector_IJsonValue *iface )
{
    return json_array_Release( &impl_from_IVector( iface )->IJsonArray_iface );
}
static HRESULT WINAPI ja_vec_GetIids( IVector_IJsonValue *iface, ULONG *iid_count, IID **iids )
{
    return json_array_GetIids( &impl_from_IVector( iface )->IJsonArray_iface, iid_count, iids );
}
static HRESULT WINAPI ja_vec_GetRuntimeClassName( IVector_IJsonValue *iface, HSTRING *class_name )
{
    return json_array_GetRuntimeClassName( &impl_from_IVector( iface )->IJsonArray_iface, class_name );
}
static HRESULT WINAPI ja_vec_GetTrustLevel( IVector_IJsonValue *iface, TrustLevel *trust_level )
{
    return json_array_GetTrustLevel( &impl_from_IVector( iface )->IJsonArray_iface, trust_level );
}
static HRESULT WINAPI ja_vec_GetAt( IVector_IJsonValue *iface, UINT32 index, IJsonValue **value )
{
    struct json_array *impl = impl_from_IVector( iface );
    if (!value) return E_POINTER;
    if (index >= impl->length) return E_BOUNDS;
    *value = impl->elements[index];
    if (*value) IJsonValue_AddRef( *value );
    return S_OK;
}
static HRESULT WINAPI ja_vec_get_Size( IVector_IJsonValue *iface, UINT32 *value )
{
    struct json_array *impl = impl_from_IVector( iface );
    if (!value) return E_POINTER;
    *value = impl->length;
    return S_OK;
}
static HRESULT WINAPI ja_vec_GetView( IVector_IJsonValue *iface, IVectorView_IJsonValue **value )
{
    struct json_array *impl = impl_from_IVector( iface );
    if (!value) return E_POINTER;
    json_array_AddRef( &impl->IJsonArray_iface );
    *value = &impl->IVectorView_iface;
    return S_OK;
}
static HRESULT WINAPI ja_vec_IndexOf( IVector_IJsonValue *iface, IJsonValue *element, UINT32 *index, BOOLEAN *value )
{
    struct json_array *impl = impl_from_IVector( iface );
    ULONG i;
    if (!index || !value) return E_POINTER;
    for (i = 0; i < impl->length; i++)
    {
        if (impl->elements[i] == element)
        {
            *index = i;
            *value = TRUE;
            return S_OK;
        }
    }
    *index = 0;
    *value = FALSE;
    return S_OK;
}
static HRESULT WINAPI ja_vec_SetAt( IVector_IJsonValue *iface, UINT32 index, IJsonValue *value )
{
    struct json_array *impl = impl_from_IVector( iface );
    if (index >= impl->length) return E_BOUNDS;
    if (value) IJsonValue_AddRef( value );
    if (impl->elements[index]) IJsonValue_Release( impl->elements[index] );
    impl->elements[index] = value;
    return S_OK;
}
static HRESULT WINAPI ja_vec_InsertAt( IVector_IJsonValue *iface, UINT32 index, IJsonValue *value )
{
    struct json_array *impl = impl_from_IVector( iface );
    HRESULT hr;
    if (index > impl->length) return E_BOUNDS;
    if (FAILED(hr = json_array_ensure_capacity( impl, impl->length + 1 ))) return hr;
    if (index < impl->length)
        memmove( &impl->elements[index + 1], &impl->elements[index], (impl->length - index) * sizeof(*impl->elements) );
    impl->elements[index] = value;
    if (value) IJsonValue_AddRef( value );
    impl->length++;
    return S_OK;
}
static HRESULT WINAPI ja_vec_RemoveAt( IVector_IJsonValue *iface, UINT32 index )
{
    struct json_array *impl = impl_from_IVector( iface );
    if (index >= impl->length) return E_BOUNDS;
    if (impl->elements[index]) IJsonValue_Release( impl->elements[index] );
    impl->length--;
    if (index < impl->length)
        memmove( &impl->elements[index], &impl->elements[index + 1], (impl->length - index) * sizeof(*impl->elements) );
    return S_OK;
}
static HRESULT WINAPI ja_vec_Append( IVector_IJsonValue *iface, IJsonValue *value )
{
    return json_array_push( &impl_from_IVector( iface )->IJsonArray_iface, value );
}
static HRESULT WINAPI ja_vec_RemoveAtEnd( IVector_IJsonValue *iface )
{
    struct json_array *impl = impl_from_IVector( iface );
    if (!impl->length) return E_BOUNDS;
    impl->length--;
    if (impl->elements[impl->length]) IJsonValue_Release( impl->elements[impl->length] );
    impl->elements[impl->length] = NULL;
    return S_OK;
}
static HRESULT WINAPI ja_vec_Clear( IVector_IJsonValue *iface )
{
    struct json_array *impl = impl_from_IVector( iface );
    ULONG i;
    for (i = 0; i < impl->length; i++)
        if (impl->elements[i]) IJsonValue_Release( impl->elements[i] );
    impl->length = 0;
    return S_OK;
}
static HRESULT WINAPI ja_vec_GetMany( IVector_IJsonValue *iface, UINT32 start_index, UINT32 items_size, IJsonValue **items, UINT32 *value )
{
    struct json_array *impl = impl_from_IVector( iface );
    UINT32 count = 0;
    if (!value) return E_POINTER;
    if (start_index > impl->length) return E_BOUNDS;
    while (count < items_size && start_index + count < impl->length)
    {
        items[count] = impl->elements[start_index + count];
        if (items[count]) IJsonValue_AddRef( items[count] );
        count++;
    }
    *value = count;
    return S_OK;
}
static HRESULT WINAPI ja_vec_ReplaceAll( IVector_IJsonValue *iface, UINT32 count, IJsonValue **items )
{
    struct json_array *impl = impl_from_IVector( iface );
    HRESULT hr;
    UINT32 i;
    if (count && !items) return E_POINTER;
    if (FAILED(hr = json_array_ensure_capacity( impl, count ))) return hr;
    for (i = 0; i < count; i++)
        if (items[i]) IJsonValue_AddRef( items[i] );
    for (i = 0; i < impl->length; i++)
        if (impl->elements[i]) IJsonValue_Release( impl->elements[i] );
    if (count) memcpy( impl->elements, items, count * sizeof(*items) );
    impl->length = count;
    return S_OK;
}
static const struct __FIVector_1_Windows__CData__CJson__CIJsonValueVtbl ja_vec_vtbl =
{
    ja_vec_QueryInterface,
    ja_vec_AddRef,
    ja_vec_Release,
    ja_vec_GetIids,
    ja_vec_GetRuntimeClassName,
    ja_vec_GetTrustLevel,
    ja_vec_GetAt,
    ja_vec_get_Size,
    ja_vec_GetView,
    ja_vec_IndexOf,
    ja_vec_SetAt,
    ja_vec_InsertAt,
    ja_vec_RemoveAt,
    ja_vec_Append,
    ja_vec_RemoveAtEnd,
    ja_vec_Clear,
    ja_vec_GetMany,
    ja_vec_ReplaceAll,
};

/* IVectorView<IJsonValue*> */
static HRESULT WINAPI ja_view_QueryInterface( IVectorView_IJsonValue *iface, REFIID iid, void **out )
{
    return json_array_QueryInterface( &impl_from_IVectorView( iface )->IJsonArray_iface, iid, out );
}
static ULONG WINAPI ja_view_AddRef( IVectorView_IJsonValue *iface )
{
    return json_array_AddRef( &impl_from_IVectorView( iface )->IJsonArray_iface );
}
static ULONG WINAPI ja_view_Release( IVectorView_IJsonValue *iface )
{
    return json_array_Release( &impl_from_IVectorView( iface )->IJsonArray_iface );
}
static HRESULT WINAPI ja_view_GetIids( IVectorView_IJsonValue *iface, ULONG *iid_count, IID **iids )
{
    return json_array_GetIids( &impl_from_IVectorView( iface )->IJsonArray_iface, iid_count, iids );
}
static HRESULT WINAPI ja_view_GetRuntimeClassName( IVectorView_IJsonValue *iface, HSTRING *class_name )
{
    return json_array_GetRuntimeClassName( &impl_from_IVectorView( iface )->IJsonArray_iface, class_name );
}
static HRESULT WINAPI ja_view_GetTrustLevel( IVectorView_IJsonValue *iface, TrustLevel *trust_level )
{
    return json_array_GetTrustLevel( &impl_from_IVectorView( iface )->IJsonArray_iface, trust_level );
}
static HRESULT WINAPI ja_view_GetAt( IVectorView_IJsonValue *iface, UINT32 index, IJsonValue **value )
{
    return ja_vec_GetAt( &impl_from_IVectorView( iface )->IVector_iface, index, value );
}
static HRESULT WINAPI ja_view_get_Size( IVectorView_IJsonValue *iface, UINT32 *value )
{
    return ja_vec_get_Size( &impl_from_IVectorView( iface )->IVector_iface, value );
}
static HRESULT WINAPI ja_view_IndexOf( IVectorView_IJsonValue *iface, IJsonValue *element, UINT32 *index, BOOLEAN *value )
{
    return ja_vec_IndexOf( &impl_from_IVectorView( iface )->IVector_iface, element, index, value );
}
static HRESULT WINAPI ja_view_GetMany( IVectorView_IJsonValue *iface, UINT32 start_index, UINT32 items_size, IJsonValue **items, UINT32 *value )
{
    return ja_vec_GetMany( &impl_from_IVectorView( iface )->IVector_iface, start_index, items_size, items, value );
}
static const struct __FIVectorView_1_Windows__CData__CJson__CIJsonValueVtbl ja_view_vtbl =
{
    ja_view_QueryInterface,
    ja_view_AddRef,
    ja_view_Release,
    ja_view_GetIids,
    ja_view_GetRuntimeClassName,
    ja_view_GetTrustLevel,
    ja_view_GetAt,
    ja_view_get_Size,
    ja_view_IndexOf,
    ja_view_GetMany,
};

static const GUID MY_IID_IJsonArrayStatics = { 0xdb1434a9, 0xe164, 0x499f, { 0x93, 0xe2, 0x8a, 0x8f, 0x49, 0xbb, 0x90, 0xba } };

typedef struct my_json_array_statics_iface my_json_array_statics_iface;
struct my_json_array_statics_vtbl
{
    HRESULT (WINAPI *QueryInterface)(my_json_array_statics_iface *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(my_json_array_statics_iface *);
    ULONG   (WINAPI *Release)(my_json_array_statics_iface *);
    HRESULT (WINAPI *GetIids)(my_json_array_statics_iface *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(my_json_array_statics_iface *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(my_json_array_statics_iface *, TrustLevel *);
    HRESULT (WINAPI *Parse)(my_json_array_statics_iface *, HSTRING, IJsonArray **);
    HRESULT (WINAPI *TryParse)(my_json_array_statics_iface *, HSTRING, IJsonArray **, boolean *);
};
struct my_json_array_statics_iface
{
    const struct my_json_array_statics_vtbl *lpVtbl;
};

struct json_array_statics
{
    IActivationFactory IActivationFactory_iface;
    my_json_array_statics_iface IJsonArrayStatics_iface;
    LONG ref;
};

static inline struct json_array_statics *impl_from_IActivationFactory( IActivationFactory *iface )
{
    return CONTAINING_RECORD( iface, struct json_array_statics, IActivationFactory_iface );
}

static HRESULT WINAPI factory_QueryInterface( IActivationFactory *iface, REFIID iid, void **out )
{
    struct json_array_statics *impl = impl_from_IActivationFactory( iface );

    TRACE( "iface %p, iid %s, out %p.\n", iface, debugstr_guid(iid), out);

    if (IsEqualGUID( iid, &IID_IUnknown ) ||
        IsEqualGUID( iid, &IID_IInspectable ) ||
        IsEqualGUID( iid, &IID_IAgileObject ) ||
        IsEqualGUID( iid, &IID_IActivationFactory ))
    {
        *out = &impl->IActivationFactory_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    if (IsEqualGUID( iid, &MY_IID_IJsonArrayStatics ))
    {
        *out = &impl->IJsonArrayStatics_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }

    FIXME( "%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid( iid ) );
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI factory_AddRef( IActivationFactory *iface )
{
    struct json_array_statics *impl = impl_from_IActivationFactory( iface );
    ULONG ref = InterlockedIncrement( &impl->ref );
    TRACE( "iface %p, ref %lu.\n", iface, ref );
    return ref;
}

static ULONG WINAPI factory_Release( IActivationFactory *iface )
{
    struct json_array_statics *impl = impl_from_IActivationFactory( iface );
    ULONG ref = InterlockedDecrement( &impl->ref );
    TRACE( "iface %p, ref %lu.\n", iface, ref );
    return ref;
}

static HRESULT WINAPI factory_GetIids( IActivationFactory *iface, ULONG *iid_count, IID **iids )
{
    FIXME( "iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids );
    return E_NOTIMPL;
}

static HRESULT WINAPI factory_GetRuntimeClassName( IActivationFactory *iface, HSTRING *class_name )
{
    FIXME( "iface %p, class_name %p stub!\n", iface, class_name );
    return E_NOTIMPL;
}

static HRESULT WINAPI factory_GetTrustLevel( IActivationFactory *iface, TrustLevel *trust_level )
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}

static HRESULT WINAPI factory_ActivateInstance( IActivationFactory *iface, IInspectable **instance )
{
    struct json_array *impl;

    TRACE( "iface %p, instance %p.\n", iface, instance );

    *instance = NULL;
    if (!(impl = calloc( 1, sizeof(*impl) ))) return E_OUTOFMEMORY;

    impl->IJsonArray_iface.lpVtbl = &json_array_vtbl;
    impl->IJsonValue_iface.lpVtbl = &ja_value_vtbl;
    impl->IVector_iface.lpVtbl = &ja_vec_vtbl;
    impl->IVectorView_iface.lpVtbl = &ja_view_vtbl;
    impl->IIterable_iface.lpVtbl = &ja_iterable_vtbl;
    impl->IStringable_iface.lpVtbl = &ja_stringable_vtbl;
    impl->ref = 1;

    *instance = (IInspectable *)&impl->IJsonArray_iface;
    return S_OK;
}

static const struct IActivationFactoryVtbl factory_vtbl =
{
    factory_QueryInterface,
    factory_AddRef,
    factory_Release,
    /* IInspectable methods */
    factory_GetIids,
    factory_GetRuntimeClassName,
    factory_GetTrustLevel,
    /* IActivationFactory methods */
    factory_ActivateInstance,
};

static inline struct json_array_statics *impl_from_IJsonArrayStatics( my_json_array_statics_iface *iface )
{
    return CONTAINING_RECORD( iface, struct json_array_statics, IJsonArrayStatics_iface );
}
static HRESULT WINAPI ja_statics_QueryInterface( my_json_array_statics_iface *iface, REFIID iid, void **out )
{
    return factory_QueryInterface( &impl_from_IJsonArrayStatics( iface )->IActivationFactory_iface, iid, out );
}
static ULONG WINAPI ja_statics_AddRef( my_json_array_statics_iface *iface )
{
    return factory_AddRef( &impl_from_IJsonArrayStatics( iface )->IActivationFactory_iface );
}
static ULONG WINAPI ja_statics_Release( my_json_array_statics_iface *iface )
{
    return factory_Release( &impl_from_IJsonArrayStatics( iface )->IActivationFactory_iface );
}
static HRESULT WINAPI ja_statics_GetIids( my_json_array_statics_iface *iface, ULONG *iid_count, IID **iids )
{
    return factory_GetIids( &impl_from_IJsonArrayStatics( iface )->IActivationFactory_iface, iid_count, iids );
}
static HRESULT WINAPI ja_statics_GetRuntimeClassName( my_json_array_statics_iface *iface, HSTRING *class_name )
{
    return WindowsCreateString( RuntimeClass_Windows_Data_Json_JsonArray,
                                wcslen( RuntimeClass_Windows_Data_Json_JsonArray ), class_name );
}
static HRESULT WINAPI ja_statics_GetTrustLevel( my_json_array_statics_iface *iface, TrustLevel *trust_level )
{
    return factory_GetTrustLevel( &impl_from_IJsonArrayStatics( iface )->IActivationFactory_iface, trust_level );
}
static HRESULT json_array_parse_string( HSTRING input, IJsonArray **result )
{
    IJsonValueStatics *value_statics;
    IJsonValue *value = NULL;
    JsonValueType type;
    HRESULT hr;

    *result = NULL;
    hr = IActivationFactory_QueryInterface( json_value_factory, &IID_IJsonValueStatics, (void **)&value_statics );
    if (FAILED(hr)) return hr;
    hr = IJsonValueStatics_Parse( value_statics, input, &value );
    IJsonValueStatics_Release( value_statics );
    if (FAILED(hr)) return hr;
    hr = IJsonValue_get_ValueType( value, &type );
    if (SUCCEEDED(hr) && type != JsonValueType_Array)
        hr = E_ILLEGAL_METHOD_CALL;
    if (SUCCEEDED(hr))
        hr = IJsonValue_GetArray( value, result );
    IJsonValue_Release( value );
    return hr;
}
static HRESULT WINAPI ja_statics_Parse( my_json_array_statics_iface *iface, HSTRING input, IJsonArray **result )
{
    if (!result) return E_POINTER;
    return json_array_parse_string( input, result );
}
static HRESULT WINAPI ja_statics_TryParse( my_json_array_statics_iface *iface, HSTRING input, IJsonArray **result, boolean *succeeded )
{
    if (!result || !succeeded) return E_POINTER;
    *succeeded = SUCCEEDED(json_array_parse_string( input, result ));
    return S_OK;
}
static const struct my_json_array_statics_vtbl ja_statics_vtbl =
{
    ja_statics_QueryInterface,
    ja_statics_AddRef,
    ja_statics_Release,
    ja_statics_GetIids,
    ja_statics_GetRuntimeClassName,
    ja_statics_GetTrustLevel,
    ja_statics_Parse,
    ja_statics_TryParse,
};

static struct json_array_statics json_array_statics =
{
    {&factory_vtbl},
    {&ja_statics_vtbl},
    1,
};

IActivationFactory *json_array_factory = &json_array_statics.IActivationFactory_iface;
