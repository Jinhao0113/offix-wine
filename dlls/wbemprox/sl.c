/*
 * SoftwareLicensingService and SoftwareLicensingProduct WMI methods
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
#include <stdio.h>
#include <wctype.h>

#include "windef.h"
#include "winbase.h"
#include "winreg.h"
#include "ole2.h"
#include "wbemcli.h"
#include "slpublic.h"
#include "slerror.h"

#include "wine/debug.h"
#include "wbemprox_private.h"

WINE_DEFAULT_DEBUG_CHANNEL(wbemprox);

static const WCHAR sppc_kms_key[]  = L"Software\\Wine\\Sppc\\Kms";
static const WCHAR sppc_cfg_key[]  = L"Software\\Wine\\Sppc\\Config";
static const WCHAR ospp_key[]      = L"Software\\Microsoft\\OfficeSoftwareProtectionPlatform";

static HRESULT get_sku_from_obj( IWbemClassObject *obj, SLID *sku )
{
    VARIANT v;
    WCHAR buf[39];
    HRESULT hr;

    VariantInit( &v );
    hr = IWbemClassObject_Get( obj, L"ID", 0, &v, NULL, NULL );
    if (hr != S_OK) return hr;
    if (V_VT(&v) != VT_BSTR || !V_BSTR(&v) || wcslen( V_BSTR(&v) ) != 36)
    {
        VariantClear( &v );
        return E_INVALIDARG;
    }
    swprintf( buf, ARRAY_SIZE(buf), L"{%s}", V_BSTR(&v) );
    VariantClear( &v );
    return CLSIDFromString( buf, sku );
}

static HRESULT set_kms_value_sz( const WCHAR *subkey, const WCHAR *name, const WCHAR *val )
{
    HKEY key;
    LONG err = RegCreateKeyExW( HKEY_LOCAL_MACHINE, subkey, 0, NULL, 0,
                                KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &key, NULL );
    if (err) return HRESULT_FROM_WIN32( err );
    err = RegSetValueExW( key, name, 0, REG_SZ, (const BYTE *)val, (DWORD)((wcslen( val ) + 1) * sizeof(WCHAR)) );
    RegCloseKey( key );
    return HRESULT_FROM_WIN32( err );
}

static HRESULT set_kms_value_dword( const WCHAR *subkey, const WCHAR *name, DWORD val )
{
    HKEY key;
    LONG err = RegCreateKeyExW( HKEY_LOCAL_MACHINE, subkey, 0, NULL, 0,
                                KEY_SET_VALUE | KEY_WOW64_64KEY, NULL, &key, NULL );
    if (err) return HRESULT_FROM_WIN32( err );
    err = RegSetValueExW( key, name, 0, REG_DWORD, (const BYTE *)&val, sizeof(val) );
    RegCloseKey( key );
    return HRESULT_FROM_WIN32( err );
}

static HRESULT delete_kms_value( const WCHAR *subkey, const WCHAR *name )
{
    HKEY key;
    LONG err = RegOpenKeyExW( HKEY_LOCAL_MACHINE, subkey, 0, KEY_SET_VALUE | KEY_WOW64_64KEY, &key );
    if (err == ERROR_FILE_NOT_FOUND) return S_OK;
    if (err) return HRESULT_FROM_WIN32( err );
    err = RegDeleteValueW( key, name );
    RegCloseKey( key );
    return err == ERROR_FILE_NOT_FOUND ? S_OK : HRESULT_FROM_WIN32( err );
}

static HRESULT make_return_out( const WCHAR *cls, const WCHAR *method, HRESULT result, IWbemClassObject **out )
{
    IWbemClassObject *sig, *out_params = NULL;
    VARIANT retval;
    HRESULT hr;

    if (FAILED(result)) return result;
    if (!out) return S_OK;

    hr = create_signature( WBEMPROX_NAMESPACE_CIMV2, cls, method, PARAM_OUT, &sig );
    if (hr != S_OK) return hr;
    hr = IWbemClassObject_SpawnInstance( sig, 0, &out_params );
    IWbemClassObject_Release( sig );
    if (hr != S_OK) return hr;

    set_variant( VT_UI4, 0, NULL, &retval );
    hr = IWbemClassObject_Put( out_params, L"ReturnValue", 0, &retval, CIM_UINT32 );
    if (hr == S_OK)
    {
        *out = out_params;
        IWbemClassObject_AddRef( out_params );
    }
    IWbemClassObject_Release( out_params );
    return hr;
}

static void sku_kms_subkey( const SLID *sku, WCHAR out[128] )
{
    WCHAR g[39];
    int i;
    StringFromGUID2( sku, g, ARRAY_SIZE(g) );
    for (i = 0; g[i]; i++) g[i] = towlower( g[i] );
    swprintf( out, 128, L"%s\\%s", sppc_kms_key, g );
}

static HRESULT get_in_bstr( IWbemClassObject *in, const WCHAR *name, VARIANT *v )
{
    HRESULT hr;
    VariantInit( v );
    if (!in) return E_INVALIDARG;
    hr = IWbemClassObject_Get( in, name, 0, v, NULL, NULL );
    if (FAILED(hr)) return hr;
    if (V_VT(v) != VT_BSTR || !V_BSTR(v))
    {
        VariantClear( v );
        return E_INVALIDARG;
    }
    return S_OK;
}

static HRESULT get_in_uint32( IWbemClassObject *in, const WCHAR *name, DWORD *out )
{
    VARIANT v;
    HRESULT hr;
    VariantInit( &v );
    if (!in) return E_INVALIDARG;
    hr = IWbemClassObject_Get( in, name, 0, &v, NULL, NULL );
    if (FAILED(hr)) return hr;
    if (V_VT(&v) == VT_I4) *out = (DWORD)V_I4(&v);
    else if (V_VT(&v) == VT_UI4) *out = V_UI4(&v);
    else if (V_VT(&v) == VT_I2) *out = (DWORD)V_I2(&v);
    else if (V_VT(&v) == VT_BSTR && V_BSTR(&v)) *out = wcstoul( V_BSTR(&v), NULL, 10 );
    else { VariantClear( &v ); return E_INVALIDARG; }
    VariantClear( &v );
    return S_OK;
}

HRESULT sls_install_product_key( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    VARIANT key_var;
    HSLC handle;
    SLID pkey_id;
    HRESULT hr;
    (void)obj; (void)ctx;

    hr = get_in_bstr( in, L"ProductKey", &key_var );
    if (FAILED(hr)) return hr;

    TRACE("InstallProductKey called\n");
    hr = SLOpen( &handle );
    if (SUCCEEDED(hr))
    {
        hr = SLInstallProofOfPurchase( handle, SL_PKEY_ALGORITHM_MSFT, V_BSTR(&key_var), 0, NULL, &pkey_id );
        SLClose( handle );
    }
    VariantClear( &key_var );
    return make_return_out( L"SoftwareLicensingService", L"InstallProductKey", hr, out );
}

HRESULT sls_refresh_license_status( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    (void)obj; (void)ctx; (void)in;
    return make_return_out( L"SoftwareLicensingService", L"RefreshLicenseStatus", S_OK, out );
}

HRESULT sls_disable_kms_host_caching( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    VARIANT v;
    DWORD disabled = 0;
    HRESULT hr;
    (void)obj; (void)ctx;

    VariantInit( &v );
    if (!in) return E_INVALIDARG;
    hr = IWbemClassObject_Get( in, L"DisableCaching", 0, &v, NULL, NULL );
    if (SUCCEEDED(hr))
    {
        if (V_VT(&v) == VT_BOOL) disabled = V_BOOL(&v) ? 1 : 0;
        else if (V_VT(&v) == VT_I4) disabled = V_I4(&v) ? 1 : 0;
        VariantClear( &v );
        hr = set_kms_value_dword( sppc_cfg_key, L"DisableKeyManagementServiceHostCaching", disabled );
    }
    return make_return_out( L"SoftwareLicensingService", L"DisableKeyManagementServiceHostCaching", hr, out );
}

HRESULT sls_set_kms_machine( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    VARIANT v;
    HRESULT hr;
    (void)obj; (void)ctx;

    hr = get_in_bstr( in, L"MachineName", &v );
    if (SUCCEEDED(hr))
    {
        hr = set_kms_value_sz( sppc_kms_key, L"KeyManagementServiceName", V_BSTR(&v) );
        if (SUCCEEDED(hr))
            set_kms_value_sz( ospp_key, L"KeyManagementServiceName", V_BSTR(&v) );
        VariantClear( &v );
    }
    return make_return_out( L"SoftwareLicensingService", L"SetKeyManagementServiceMachine", hr, out );
}

HRESULT sls_set_kms_port( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    DWORD port = 0;
    WCHAR buf[16];
    HRESULT hr;
    (void)obj; (void)ctx;

    hr = get_in_uint32( in, L"PortNumber", &port );
    if (SUCCEEDED(hr))
    {
        if (!port || port > 65535) hr = E_INVALIDARG;
        else
        {
            hr = set_kms_value_dword( sppc_kms_key, L"KeyManagementServicePort", port );
            swprintf( buf, ARRAY_SIZE(buf), L"%lu", (unsigned long)port );
            set_kms_value_sz( ospp_key, L"KeyManagementServicePort", buf );
        }
    }
    return make_return_out( L"SoftwareLicensingService", L"SetKeyManagementServicePort", hr, out );
}

HRESULT sls_clear_kms_machine( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    HRESULT hr;
    (void)obj; (void)ctx; (void)in;
    hr = delete_kms_value( sppc_kms_key, L"KeyManagementServiceName" );
    delete_kms_value( ospp_key, L"KeyManagementServiceName" );
    return make_return_out( L"SoftwareLicensingService", L"ClearKeyManagementServiceMachine", hr, out );
}

HRESULT sls_clear_kms_port( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    HRESULT hr;
    (void)obj; (void)ctx; (void)in;
    hr = delete_kms_value( sppc_kms_key, L"KeyManagementServicePort" );
    delete_kms_value( ospp_key, L"KeyManagementServicePort" );
    return make_return_out( L"SoftwareLicensingService", L"ClearKeyManagementServicePort", hr, out );
}

HRESULT slp_set_kms_machine( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    SLID sku;
    WCHAR sub[128];
    VARIANT v;
    HRESULT hr;
    (void)ctx;

    hr = get_sku_from_obj( obj, &sku );
    if (SUCCEEDED(hr)) hr = get_in_bstr( in, L"MachineName", &v );
    if (SUCCEEDED(hr))
    {
        sku_kms_subkey( &sku, sub );
        hr = set_kms_value_sz( sub, L"KeyManagementServiceName", V_BSTR(&v) );
        VariantClear( &v );
    }
    return make_return_out( L"SoftwareLicensingProduct", L"SetKeyManagementServiceMachine", hr, out );
}

HRESULT slp_set_kms_port( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    SLID sku;
    WCHAR sub[128];
    DWORD port = 0;
    HRESULT hr;
    (void)ctx;

    hr = get_sku_from_obj( obj, &sku );
    if (SUCCEEDED(hr)) hr = get_in_uint32( in, L"PortNumber", &port );
    if (SUCCEEDED(hr))
    {
        if (!port || port > 65535) hr = E_INVALIDARG;
        else
        {
            sku_kms_subkey( &sku, sub );
            hr = set_kms_value_dword( sub, L"KeyManagementServicePort", port );
        }
    }
    return make_return_out( L"SoftwareLicensingProduct", L"SetKeyManagementServicePort", hr, out );
}

HRESULT slp_clear_kms_machine( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    SLID sku;
    WCHAR sub[128];
    HRESULT hr;
    (void)ctx; (void)in;

    hr = get_sku_from_obj( obj, &sku );
    if (SUCCEEDED(hr))
    {
        sku_kms_subkey( &sku, sub );
        hr = delete_kms_value( sub, L"KeyManagementServiceName" );
    }
    return make_return_out( L"SoftwareLicensingProduct", L"ClearKeyManagementServiceMachine", hr, out );
}

HRESULT slp_clear_kms_port( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    SLID sku;
    WCHAR sub[128];
    HRESULT hr;
    (void)ctx; (void)in;

    hr = get_sku_from_obj( obj, &sku );
    if (SUCCEEDED(hr))
    {
        sku_kms_subkey( &sku, sub );
        hr = delete_kms_value( sub, L"KeyManagementServicePort" );
    }
    return make_return_out( L"SoftwareLicensingProduct", L"ClearKeyManagementServicePort", hr, out );
}

HRESULT slp_activate( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    SLID sku;
    HSLC handle;
    HRESULT hr;
    (void)ctx; (void)in;

    hr = get_sku_from_obj( obj, &sku );
    if (SUCCEEDED(hr))
    {
        TRACE("Activate SKU %s\n", wine_dbgstr_guid(&sku));
        hr = SLOpen( &handle );
        if (SUCCEEDED(hr))
        {
            hr = SLActivateProduct( handle, &sku, 0, NULL, NULL, NULL, 0 );
            SLClose( handle );
        }
    }
    return make_return_out( L"SoftwareLicensingProduct", L"Activate", hr, out );
}

HRESULT slp_uninstall_product_key( IWbemClassObject *obj, IWbemContext *ctx, IWbemClassObject *in, IWbemClassObject **out )
{
    SLID sku, pkey_id;
    VARIANT v;
    HSLC handle;
    HRESULT hr;
    (void)ctx;

    hr = SLOpen( &handle );
    if (FAILED(hr)) return hr;

    if (SUCCEEDED(get_in_bstr( in, L"ProductKeyID", &v )))
    {
        WCHAR buf[39];
        if (V_BSTR(&v)[0] == '{')
            hr = CLSIDFromString( V_BSTR(&v), &pkey_id );
        else if (wcslen( V_BSTR(&v) ) == 36)
        {
            swprintf( buf, ARRAY_SIZE(buf), L"{%s}", V_BSTR(&v) );
            hr = CLSIDFromString( buf, &pkey_id );
        }
        else hr = SL_E_PKEY_NOT_INSTALLED;
        VariantClear( &v );
    }
    else
    {
        hr = get_sku_from_obj( obj, &sku );
        if (SUCCEEDED(hr))
        {
            SLID *ids = NULL;
            UINT count = 0;
            hr = SLGetInstalledProductKeyIds( handle, &sku, &count, &ids );
            if (SUCCEEDED(hr) && count) pkey_id = ids[0];
            LocalFree( ids );
        }
    }
    if (SUCCEEDED(hr))
        hr = SLUninstallProofOfPurchase( handle, &pkey_id );
    SLClose( handle );
    return make_return_out( L"SoftwareLicensingProduct", L"UninstallProductKey", hr, out );
}
