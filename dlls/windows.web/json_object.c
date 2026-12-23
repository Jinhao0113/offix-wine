/* WinRT Windows.Data.Json.JsonObject Implementation
 *
 * Copyright (C) 2024 Mohamad Al-Jaf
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

struct json_object
{
    IJsonObject IJsonObject_iface;
    IJsonValue IJsonValue_iface;
    IStringable IStringable_iface;
    IMap_HSTRING_IJsonValue IMap_iface;
    LONG ref;
    IMap_HSTRING_IInspectable *members;
};

static inline struct json_object *impl_from_IJsonValue( IJsonValue *iface )
{
    return CONTAINING_RECORD( iface, struct json_object, IJsonValue_iface );
}

static inline struct json_object *impl_from_IStringable( IStringable *iface )
{
    return CONTAINING_RECORD( iface, struct json_object, IStringable_iface );
}

static inline struct json_object *impl_from_IMap( IMap_HSTRING_IJsonValue *iface )
{
    return CONTAINING_RECORD( iface, struct json_object, IMap_iface );
}

HRESULT json_object_stringify( IJsonObject *iface, HSTRING *value )
{
    struct json_object *impl = CONTAINING_RECORD( iface, struct json_object, IJsonObject_iface );
    IIterable_IKeyValuePair_HSTRING_IInspectable *iterable = NULL;
    IIterator_IKeyValuePair_HSTRING_IInspectable *iter = NULL;
    WCHAR *buf = NULL;
    SIZE_T len = 0, cap = 0;
    boolean has_current = FALSE;
    BOOL first = TRUE;
    HRESULT hr;

    if (!value) return E_POINTER;
    *value = NULL;

    if (FAILED(hr = json_strbuf_append( &buf, &len, &cap, L"{", 1 ))) return hr;
    hr = IMap_HSTRING_IInspectable_QueryInterface( impl->members,
                                                   &IID_IIterable_IKeyValuePair_HSTRING_IInspectable,
                                                   (void **)&iterable );
    if (SUCCEEDED(hr))
    {
        hr = IIterable_IKeyValuePair_HSTRING_IInspectable_First( iterable, &iter );
        IIterable_IKeyValuePair_HSTRING_IInspectable_Release( iterable );
    }
    if (SUCCEEDED(hr))
        hr = IIterator_IKeyValuePair_HSTRING_IInspectable_get_HasCurrent( iter, &has_current );

    while (SUCCEEDED(hr) && has_current)
    {
        IKeyValuePair_HSTRING_IInspectable *pair = NULL;
        HSTRING k = NULL;
        IInspectable *v_insp = NULL;
        IJsonValue *jv = NULL;

        if (!first && FAILED(hr = json_strbuf_append( &buf, &len, &cap, L",", 1 ))) break;
        first = FALSE;

        hr = IIterator_IKeyValuePair_HSTRING_IInspectable_get_Current( iter, &pair );
        if (SUCCEEDED(hr)) hr = IKeyValuePair_HSTRING_IInspectable_get_Key( pair, &k );
        if (SUCCEEDED(hr)) hr = IKeyValuePair_HSTRING_IInspectable_get_Value( pair, &v_insp );
        if (SUCCEEDED(hr)) hr = json_strbuf_append_escaped( &buf, &len, &cap, k );
        if (SUCCEEDED(hr)) hr = json_strbuf_append( &buf, &len, &cap, L":", 1 );
        if (SUCCEEDED(hr))
        {
            if (!v_insp)
                hr = json_strbuf_append( &buf, &len, &cap, L"null", 4 );
            else
            {
                hr = IInspectable_QueryInterface( v_insp, &IID_IJsonValue, (void **)&jv );
                if (SUCCEEDED(hr))
                {
                    HSTRING vstr = NULL;
                    UINT32 vlen = 0;
                    const WCHAR *raw;
                    hr = IJsonValue_Stringify( jv, &vstr );
                    if (SUCCEEDED(hr))
                    {
                        raw = WindowsGetStringRawBuffer( vstr, &vlen );
                        hr = json_strbuf_append( &buf, &len, &cap, raw, vlen );
                        WindowsDeleteString( vstr );
                    }
                    IJsonValue_Release( jv );
                }
            }
        }
        if (v_insp) IInspectable_Release( v_insp );
        WindowsDeleteString( k );
        if (pair) IKeyValuePair_HSTRING_IInspectable_Release( pair );
        if (FAILED(hr)) break;
        hr = IIterator_IKeyValuePair_HSTRING_IInspectable_MoveNext( iter, &has_current );
    }

    if (iter) IIterator_IKeyValuePair_HSTRING_IInspectable_Release( iter );
    if (SUCCEEDED(hr)) hr = json_strbuf_append( &buf, &len, &cap, L"}", 1 );
    if (SUCCEEDED(hr)) hr = WindowsCreateString( buf, len, value );
    free( buf );
    return hr;
}

static inline struct json_object *impl_from_IJsonObject( IJsonObject *iface )
{
    return CONTAINING_RECORD( iface, struct json_object, IJsonObject_iface );
}

static HRESULT WINAPI json_object_QueryInterface( IJsonObject *iface, REFIID iid, void **out )
{
    struct json_object *impl = impl_from_IJsonObject( iface );

    TRACE( "iface %p, iid %s, out %p.\n", iface, debugstr_guid( iid ), out );

    if (!out) return E_POINTER;
    if (IsEqualGUID( iid, &IID_IUnknown ) ||
        IsEqualGUID( iid, &IID_IInspectable ) ||
        IsEqualGUID( iid, &IID_IAgileObject ) ||
        IsEqualGUID( iid, &IID_IJsonObject ))
    {
        *out = &impl->IJsonObject_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    if (IsEqualGUID( iid, &IID_IJsonValue ))
    {
        *out = &impl->IJsonValue_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    if (IsEqualGUID( iid, &IID_IStringable ))
    {
        *out = &impl->IStringable_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    if (IsEqualGUID( iid, &IID_IMap_HSTRING_IJsonValue ))
    {
        *out = &impl->IMap_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }

    FIXME( "%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid( iid ) );
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI json_object_AddRef( IJsonObject *iface )
{
    struct json_object *impl = impl_from_IJsonObject( iface );
    ULONG ref = InterlockedIncrement( &impl->ref );
    TRACE( "iface %p, ref %lu.\n", iface, ref );
    return ref;
}

static ULONG WINAPI json_object_Release( IJsonObject *iface )
{
    struct json_object *impl = impl_from_IJsonObject( iface );
    ULONG ref = InterlockedDecrement( &impl->ref );

    TRACE( "iface %p, ref %lu.\n", iface, ref );

    if (!ref)
    {
        IMap_HSTRING_IInspectable_Release( impl->members );
        free( impl );
    }
    return ref;
}

static HRESULT WINAPI json_object_GetIids( IJsonObject *iface, ULONG *iid_count, IID **iids )
{
    FIXME( "iface %p, iid_count %p, iids %p stub!\n", iface, iid_count, iids );
    return E_NOTIMPL;
}

static HRESULT WINAPI json_object_GetRuntimeClassName( IJsonObject *iface, HSTRING *class_name )
{
    FIXME( "iface %p, class_name %p stub!\n", iface, class_name );
    return E_NOTIMPL;
}

static HRESULT WINAPI json_object_GetTrustLevel( IJsonObject *iface, TrustLevel *trust_level )
{
    FIXME( "iface %p, trust_level %p stub!\n", iface, trust_level );
    return E_NOTIMPL;
}

static HRESULT WINAPI json_object_GetNamedValue( IJsonObject *iface, HSTRING name, IJsonValue **value )
{
    struct json_object *impl = impl_from_IJsonObject( iface );
    boolean exists;
    HRESULT hr;

    TRACE( "iface %p, name %s, value %p.\n", iface, debugstr_hstring( name ), value );

    if (!value) return E_POINTER;

    hr = IMap_HSTRING_IInspectable_HasKey( impl->members, name, &exists );
    if (FAILED(hr) || !exists) return WEB_E_JSON_VALUE_NOT_FOUND;

    return IMap_HSTRING_IInspectable_Lookup( impl->members, name, (IInspectable **)value );
}

static HRESULT WINAPI json_object_SetNamedValue( IJsonObject *iface, HSTRING name, IJsonValue *value )
{
    struct json_object *impl = impl_from_IJsonObject( iface );
    boolean dummy;

    TRACE( "iface %p, name %s, value %p.\n", iface, debugstr_hstring( name ), value );

    return IMap_HSTRING_IInspectable_Insert( impl->members, name, (IInspectable *)value, &dummy );
}

static HRESULT WINAPI json_object_GetNamedObject( IJsonObject *iface, HSTRING name, IJsonObject **value )
{
    IJsonValue *internal_value;
    JsonValueType value_type;
    HRESULT hr;

    TRACE( "iface %p, name %s, value %p.\n", iface, debugstr_hstring( name ), value );

    if (!value) return E_POINTER;
    if (FAILED(hr = IJsonObject_GetNamedValue( iface, name, &internal_value )))
        return hr;

    IJsonValue_Release( internal_value );
    IJsonValue_get_ValueType( internal_value, &value_type );
    if (value_type != JsonValueType_Object) return E_ILLEGAL_METHOD_CALL;

    return IJsonValue_GetObject( internal_value, value );
}

static HRESULT WINAPI json_object_GetNamedArray( IJsonObject *iface, HSTRING name, IJsonArray **value )
{
    IJsonValue *internal_value;
    JsonValueType value_type;
    HRESULT hr;

    TRACE( "iface %p, name %s, value %p.\n", iface, debugstr_hstring( name ), value );

    if (!value) return E_POINTER;
    if (FAILED(hr = IJsonObject_GetNamedValue( iface, name, &internal_value )))
        return hr;

    IJsonValue_Release( internal_value );
    IJsonValue_get_ValueType( internal_value, &value_type );
    if (value_type != JsonValueType_Array) return E_ILLEGAL_METHOD_CALL;

    return IJsonValue_GetArray( internal_value, value );
}

static HRESULT WINAPI json_object_GetNamedString( IJsonObject *iface, HSTRING name, HSTRING *value )
{
    IJsonValue *internal_value;
    JsonValueType value_type;
    HRESULT hr;

    TRACE( "iface %p, name %s, value %p.\n", iface, debugstr_hstring( name ), value );

    if (!value) return E_POINTER;
    if (FAILED(hr = IJsonObject_GetNamedValue( iface, name, &internal_value )))
        return hr;

    IJsonValue_Release( internal_value );
    IJsonValue_get_ValueType( internal_value, &value_type );
    if (value_type != JsonValueType_String) return E_ILLEGAL_METHOD_CALL;

    return IJsonValue_GetString( internal_value, value );
}

static HRESULT WINAPI json_object_GetNamedNumber( IJsonObject *iface, HSTRING name, DOUBLE *value )
{
    IJsonValue *internal_value;
    JsonValueType value_type;
    HRESULT hr;

    TRACE( "iface %p, name %s, value %p.\n", iface, debugstr_hstring( name ), value );

    if (!value) return E_POINTER;
    if (FAILED(hr = IJsonObject_GetNamedValue( iface, name, &internal_value )))
        return hr;

    IJsonValue_Release( internal_value );
    IJsonValue_get_ValueType( internal_value, &value_type );
    if (value_type != JsonValueType_Number) return E_ILLEGAL_METHOD_CALL;

    return IJsonValue_GetNumber( internal_value, value );
}

static HRESULT WINAPI json_object_GetNamedBoolean( IJsonObject *iface, HSTRING name, boolean *value )
{
    IJsonValue *internal_value;
    JsonValueType value_type;
    HRESULT hr;

    TRACE( "iface %p, name %s, value %p.\n", iface, debugstr_hstring( name ), value );

    if (!value) return E_POINTER;
    if (FAILED(hr = IJsonObject_GetNamedValue( iface, name, &internal_value )))
        return hr;

    IJsonValue_Release( internal_value );
    IJsonValue_get_ValueType( internal_value, &value_type );
    if (value_type != JsonValueType_Boolean) return E_ILLEGAL_METHOD_CALL;

    return IJsonValue_GetBoolean( internal_value, value );
}

static const struct IJsonObjectVtbl json_object_vtbl =
{
    json_object_QueryInterface,
    json_object_AddRef,
    json_object_Release,
    /* IInspectable methods */
    json_object_GetIids,
    json_object_GetRuntimeClassName,
    json_object_GetTrustLevel,
    /* IJsonObject methods */
    json_object_GetNamedValue,
    json_object_SetNamedValue,
    json_object_GetNamedObject,
    json_object_GetNamedArray,
    json_object_GetNamedString,
    json_object_GetNamedNumber,
    json_object_GetNamedBoolean,
};

/* IJsonValue for JsonObject */
static HRESULT WINAPI jo_value_QueryInterface( IJsonValue *iface, REFIID iid, void **out )
{
    return json_object_QueryInterface( &impl_from_IJsonValue( iface )->IJsonObject_iface, iid, out );
}
static ULONG WINAPI jo_value_AddRef( IJsonValue *iface )
{
    return json_object_AddRef( &impl_from_IJsonValue( iface )->IJsonObject_iface );
}
static ULONG WINAPI jo_value_Release( IJsonValue *iface )
{
    return json_object_Release( &impl_from_IJsonValue( iface )->IJsonObject_iface );
}
static HRESULT WINAPI jo_value_GetIids( IJsonValue *iface, ULONG *iid_count, IID **iids )
{
    return json_object_GetIids( &impl_from_IJsonValue( iface )->IJsonObject_iface, iid_count, iids );
}
static HRESULT WINAPI jo_value_GetRuntimeClassName( IJsonValue *iface, HSTRING *class_name )
{
    return WindowsCreateString( RuntimeClass_Windows_Data_Json_JsonObject,
                                wcslen( RuntimeClass_Windows_Data_Json_JsonObject ), class_name );
}
static HRESULT WINAPI jo_value_GetTrustLevel( IJsonValue *iface, TrustLevel *trust_level )
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}
static HRESULT WINAPI jo_value_get_ValueType( IJsonValue *iface, JsonValueType *value )
{
    if (!value) return E_POINTER;
    *value = JsonValueType_Object;
    return S_OK;
}
static HRESULT WINAPI jo_value_Stringify( IJsonValue *iface, HSTRING *value )
{
    return json_object_stringify( &impl_from_IJsonValue( iface )->IJsonObject_iface, value );
}
static HRESULT WINAPI jo_value_GetString( IJsonValue *iface, HSTRING *value ) { return E_ILLEGAL_METHOD_CALL; }
static HRESULT WINAPI jo_value_GetNumber( IJsonValue *iface, DOUBLE *value ) { return E_ILLEGAL_METHOD_CALL; }
static HRESULT WINAPI jo_value_GetBoolean( IJsonValue *iface, boolean *value ) { return E_ILLEGAL_METHOD_CALL; }
static HRESULT WINAPI jo_value_GetArray( IJsonValue *iface, IJsonArray **value ) { return E_ILLEGAL_METHOD_CALL; }
static HRESULT WINAPI jo_value_GetObject( IJsonValue *iface, IJsonObject **value )
{
    struct json_object *impl = impl_from_IJsonValue( iface );
    if (!value) return E_POINTER;
    json_object_AddRef( &impl->IJsonObject_iface );
    *value = &impl->IJsonObject_iface;
    return S_OK;
}
static const struct IJsonValueVtbl jo_value_vtbl =
{
    jo_value_QueryInterface,
    jo_value_AddRef,
    jo_value_Release,
    jo_value_GetIids,
    jo_value_GetRuntimeClassName,
    jo_value_GetTrustLevel,
    jo_value_get_ValueType,
    jo_value_Stringify,
    jo_value_GetString,
    jo_value_GetNumber,
    jo_value_GetBoolean,
    jo_value_GetArray,
    jo_value_GetObject,
};

/* IStringable for JsonObject */
static HRESULT WINAPI jo_stringable_QueryInterface( IStringable *iface, REFIID iid, void **out )
{
    return json_object_QueryInterface( &impl_from_IStringable( iface )->IJsonObject_iface, iid, out );
}
static ULONG WINAPI jo_stringable_AddRef( IStringable *iface )
{
    return json_object_AddRef( &impl_from_IStringable( iface )->IJsonObject_iface );
}
static ULONG WINAPI jo_stringable_Release( IStringable *iface )
{
    return json_object_Release( &impl_from_IStringable( iface )->IJsonObject_iface );
}
static HRESULT WINAPI jo_stringable_GetIids( IStringable *iface, ULONG *iid_count, IID **iids )
{
    return json_object_GetIids( &impl_from_IStringable( iface )->IJsonObject_iface, iid_count, iids );
}
static HRESULT WINAPI jo_stringable_GetRuntimeClassName( IStringable *iface, HSTRING *class_name )
{
    return WindowsCreateString( RuntimeClass_Windows_Data_Json_JsonObject,
                                wcslen( RuntimeClass_Windows_Data_Json_JsonObject ), class_name );
}
static HRESULT WINAPI jo_stringable_GetTrustLevel( IStringable *iface, TrustLevel *trust_level )
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}
static HRESULT WINAPI jo_stringable_ToString( IStringable *iface, HSTRING *value )
{
    return json_object_stringify( &impl_from_IStringable( iface )->IJsonObject_iface, value );
}
static const struct IStringableVtbl jo_stringable_vtbl =
{
    jo_stringable_QueryInterface,
    jo_stringable_AddRef,
    jo_stringable_Release,
    jo_stringable_GetIids,
    jo_stringable_GetRuntimeClassName,
    jo_stringable_GetTrustLevel,
    jo_stringable_ToString,
};

/* IMap<HSTRING, IJsonValue*> for JsonObject */
static HRESULT WINAPI jo_map_QueryInterface( IMap_HSTRING_IJsonValue *iface, REFIID iid, void **out )
{
    return json_object_QueryInterface( &impl_from_IMap( iface )->IJsonObject_iface, iid, out );
}
static ULONG WINAPI jo_map_AddRef( IMap_HSTRING_IJsonValue *iface )
{
    return json_object_AddRef( &impl_from_IMap( iface )->IJsonObject_iface );
}
static ULONG WINAPI jo_map_Release( IMap_HSTRING_IJsonValue *iface )
{
    return json_object_Release( &impl_from_IMap( iface )->IJsonObject_iface );
}
static HRESULT WINAPI jo_map_GetIids( IMap_HSTRING_IJsonValue *iface, ULONG *iid_count, IID **iids )
{
    return json_object_GetIids( &impl_from_IMap( iface )->IJsonObject_iface, iid_count, iids );
}
static HRESULT WINAPI jo_map_GetRuntimeClassName( IMap_HSTRING_IJsonValue *iface, HSTRING *class_name )
{
    return WindowsCreateString( RuntimeClass_Windows_Data_Json_JsonObject,
                                wcslen( RuntimeClass_Windows_Data_Json_JsonObject ), class_name );
}
static HRESULT WINAPI jo_map_GetTrustLevel( IMap_HSTRING_IJsonValue *iface, TrustLevel *trust_level )
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}
static HRESULT WINAPI jo_map_Lookup( IMap_HSTRING_IJsonValue *iface, HSTRING key, IJsonValue **value )
{
    struct json_object *impl = impl_from_IMap( iface );
    return IMap_HSTRING_IInspectable_Lookup( impl->members, key, (IInspectable **)value );
}
static HRESULT WINAPI jo_map_get_Size( IMap_HSTRING_IJsonValue *iface, unsigned int *size )
{
    struct json_object *impl = impl_from_IMap( iface );
    return IMap_HSTRING_IInspectable_get_Size( impl->members, size );
}
static HRESULT WINAPI jo_map_HasKey( IMap_HSTRING_IJsonValue *iface, HSTRING key, boolean *found )
{
    struct json_object *impl = impl_from_IMap( iface );
    return IMap_HSTRING_IInspectable_HasKey( impl->members, key, found );
}
static HRESULT WINAPI jo_map_GetView( IMap_HSTRING_IJsonValue *iface, IMapView_HSTRING_IJsonValue **view )
{
    return E_NOTIMPL;
}
static HRESULT WINAPI jo_map_Insert( IMap_HSTRING_IJsonValue *iface, HSTRING key, IJsonValue *value, boolean *replaced )
{
    struct json_object *impl = impl_from_IMap( iface );
    return IMap_HSTRING_IInspectable_Insert( impl->members, key, (IInspectable *)value, replaced );
}
static HRESULT WINAPI jo_map_Remove( IMap_HSTRING_IJsonValue *iface, HSTRING key )
{
    struct json_object *impl = impl_from_IMap( iface );
    return IMap_HSTRING_IInspectable_Remove( impl->members, key );
}
static HRESULT WINAPI jo_map_Clear( IMap_HSTRING_IJsonValue *iface )
{
    struct json_object *impl = impl_from_IMap( iface );
    return IMap_HSTRING_IInspectable_Clear( impl->members );
}
static const struct __FIMap_2_HSTRING_Windows__CData__CJson__CIJsonValueVtbl jo_map_vtbl =
{
    jo_map_QueryInterface,
    jo_map_AddRef,
    jo_map_Release,
    jo_map_GetIids,
    jo_map_GetRuntimeClassName,
    jo_map_GetTrustLevel,
    jo_map_Lookup,
    jo_map_get_Size,
    jo_map_HasKey,
    jo_map_GetView,
    jo_map_Insert,
    jo_map_Remove,
    jo_map_Clear,
};

static const GUID MY_IID_IJsonObjectStatics = { 0x2289f159, 0x54de, 0x45d8, { 0xab, 0xcc, 0x22, 0x60, 0x3f, 0xa0, 0x66, 0xa0 } };

typedef struct my_json_object_statics_iface my_json_object_statics_iface;
struct my_json_object_statics_vtbl
{
    HRESULT (WINAPI *QueryInterface)(my_json_object_statics_iface *, REFIID, void **);
    ULONG   (WINAPI *AddRef)(my_json_object_statics_iface *);
    ULONG   (WINAPI *Release)(my_json_object_statics_iface *);
    HRESULT (WINAPI *GetIids)(my_json_object_statics_iface *, ULONG *, IID **);
    HRESULT (WINAPI *GetRuntimeClassName)(my_json_object_statics_iface *, HSTRING *);
    HRESULT (WINAPI *GetTrustLevel)(my_json_object_statics_iface *, TrustLevel *);
    HRESULT (WINAPI *Parse)(my_json_object_statics_iface *, HSTRING, IJsonObject **);
    HRESULT (WINAPI *TryParse)(my_json_object_statics_iface *, HSTRING, IJsonObject **, boolean *);
};
struct my_json_object_statics_iface
{
    const struct my_json_object_statics_vtbl *lpVtbl;
};

struct json_object_statics
{
    IActivationFactory IActivationFactory_iface;
    my_json_object_statics_iface IJsonObjectStatics_iface;
    LONG ref;
};

static inline struct json_object_statics *impl_from_IActivationFactory( IActivationFactory *iface )
{
    return CONTAINING_RECORD( iface, struct json_object_statics, IActivationFactory_iface );
}

static HRESULT WINAPI factory_QueryInterface( IActivationFactory *iface, REFIID iid, void **out )
{
    struct json_object_statics *impl = impl_from_IActivationFactory( iface );

    TRACE( "iface %p, iid %s, out %p.\n", iface, debugstr_guid( iid ), out );

    if (IsEqualGUID( iid, &IID_IUnknown ) ||
        IsEqualGUID( iid, &IID_IInspectable ) ||
        IsEqualGUID( iid, &IID_IAgileObject ) ||
        IsEqualGUID( iid, &IID_IActivationFactory ))
    {
        *out = &impl->IActivationFactory_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }
    if (IsEqualGUID( iid, &MY_IID_IJsonObjectStatics ))
    {
        *out = &impl->IJsonObjectStatics_iface;
        IInspectable_AddRef( *out );
        return S_OK;
    }

    FIXME( "%s not implemented, returning E_NOINTERFACE.\n", debugstr_guid( iid ) );
    *out = NULL;
    return E_NOINTERFACE;
}

static ULONG WINAPI factory_AddRef( IActivationFactory *iface )
{
    struct json_object_statics *impl = impl_from_IActivationFactory( iface );
    ULONG ref = InterlockedIncrement( &impl->ref );
    TRACE( "iface %p increasing refcount to %lu.\n", iface, ref );
    return ref;
}

static ULONG WINAPI factory_Release( IActivationFactory *iface )
{
    struct json_object_statics *impl = impl_from_IActivationFactory( iface );
    ULONG ref = InterlockedDecrement( &impl->ref );
    TRACE( "iface %p decreasing refcount to %lu.\n", iface, ref );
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
    FIXME( "iface %p, trust_level %p stub!\n", iface, trust_level );
    return E_NOTIMPL;
}

static HRESULT WINAPI factory_ActivateInstance( IActivationFactory *iface, IInspectable **instance )
{
    IPropertySet *property_set;
    HSTRING property_set_class;
    struct json_object *impl;
    HSTRING_HEADER header;
    HRESULT hr;

    TRACE( "iface %p, instance %p.\n", iface, instance );

    *instance = NULL;
    if (!(impl = calloc( 1, sizeof(*impl) ))) return E_OUTOFMEMORY;

    impl->IJsonObject_iface.lpVtbl = &json_object_vtbl;
    impl->IJsonValue_iface.lpVtbl = &jo_value_vtbl;
    impl->IStringable_iface.lpVtbl = &jo_stringable_vtbl;
    impl->IMap_iface.lpVtbl = &jo_map_vtbl;
    impl->ref = 1;

    WindowsCreateStringReference( RuntimeClass_Windows_Foundation_Collections_PropertySet, wcslen( RuntimeClass_Windows_Foundation_Collections_PropertySet ),
                                  &header, &property_set_class );
    if (FAILED(hr = RoActivateInstance( property_set_class, (IInspectable **)&property_set ))) goto failed;

    hr = IPropertySet_QueryInterface( property_set, &IID_IMap_HSTRING_IInspectable, (void **)&impl->members );
    IPropertySet_Release( property_set );
    if (FAILED(hr)) goto failed;

    *instance = (IInspectable *)&impl->IJsonObject_iface;
    return S_OK;

failed:
    free( impl );
    return hr;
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

static inline struct json_object_statics *impl_from_IJsonObjectStatics( my_json_object_statics_iface *iface )
{
    return CONTAINING_RECORD( iface, struct json_object_statics, IJsonObjectStatics_iface );
}
static HRESULT WINAPI json_object_factory_statics_QueryInterface( my_json_object_statics_iface *iface, REFIID iid, void **out )
{
    return factory_QueryInterface( &impl_from_IJsonObjectStatics( iface )->IActivationFactory_iface, iid, out );
}
static ULONG WINAPI json_object_factory_statics_AddRef( my_json_object_statics_iface *iface )
{
    return factory_AddRef( &impl_from_IJsonObjectStatics( iface )->IActivationFactory_iface );
}
static ULONG WINAPI json_object_factory_statics_Release( my_json_object_statics_iface *iface )
{
    return factory_Release( &impl_from_IJsonObjectStatics( iface )->IActivationFactory_iface );
}
static HRESULT WINAPI json_object_factory_statics_GetIids( my_json_object_statics_iface *iface, ULONG *iid_count, IID **iids )
{
    return factory_GetIids( &impl_from_IJsonObjectStatics( iface )->IActivationFactory_iface, iid_count, iids );
}
static HRESULT WINAPI json_object_factory_statics_GetRuntimeClassName( my_json_object_statics_iface *iface, HSTRING *class_name )
{
    return WindowsCreateString( RuntimeClass_Windows_Data_Json_JsonObject, wcslen( RuntimeClass_Windows_Data_Json_JsonObject ), class_name );
}
static HRESULT WINAPI json_object_factory_statics_GetTrustLevel( my_json_object_statics_iface *iface, TrustLevel *trust_level )
{
    if (!trust_level) return E_POINTER;
    *trust_level = BaseTrust;
    return S_OK;
}
static HRESULT json_object_parse_string( HSTRING input, IJsonObject **result )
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
    if (SUCCEEDED(hr) && type != JsonValueType_Object)
        hr = E_ILLEGAL_METHOD_CALL;
    if (SUCCEEDED(hr))
        hr = IJsonValue_GetObject( value, result );
    IJsonValue_Release( value );
    return hr;
}
static HRESULT WINAPI json_object_factory_statics_Parse( my_json_object_statics_iface *iface, HSTRING input, IJsonObject **result )
{
    TRACE( "iface %p, input %s, result %p.\n", iface, debugstr_hstring( input ), result );
    if (!result) return E_POINTER;
    return json_object_parse_string( input, result );
}
static HRESULT WINAPI json_object_factory_statics_TryParse( my_json_object_statics_iface *iface, HSTRING input, IJsonObject **result, boolean *succeeded )
{
    TRACE( "iface %p, input %s, result %p, succeeded %p.\n", iface, debugstr_hstring( input ), result, succeeded );
    if (!result || !succeeded) return E_POINTER;
    *succeeded = SUCCEEDED(json_object_parse_string( input, result ));
    return S_OK;
}
static const struct my_json_object_statics_vtbl json_object_factory_statics_vtbl =
{
    json_object_factory_statics_QueryInterface,
    json_object_factory_statics_AddRef,
    json_object_factory_statics_Release,
    json_object_factory_statics_GetIids,
    json_object_factory_statics_GetRuntimeClassName,
    json_object_factory_statics_GetTrustLevel,
    json_object_factory_statics_Parse,
    json_object_factory_statics_TryParse,
};

static struct json_object_statics json_object_statics =
{
    {&factory_vtbl},
    {&json_object_factory_statics_vtbl},
    1,
};

IActivationFactory *json_object_factory = &json_object_statics.IActivationFactory_iface;
