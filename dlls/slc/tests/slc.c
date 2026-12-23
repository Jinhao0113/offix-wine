/*
 * Copyright 2014 Sebastian Lackner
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

#include "windef.h"
#include "winbase.h"
#include "winerror.h"

#include "slpublic.h"
#include "slerror.h"

#include <wine/test.h>

static void test_SLGetWindowsInformationDWORD(void)
{
    DWORD value;
    HRESULT res;

    res = SLGetWindowsInformationDWORD(L"Nonexistent-License-Value", NULL);
    ok(res == E_INVALIDARG, "expected E_INVALIDARG, got %08lx\n", res);

    res = SLGetWindowsInformationDWORD(NULL, &value);
    ok(res == E_INVALIDARG, "expected E_INVALIDARG, got %08lx\n", res);

    value = 0xdeadbeef;
    res = SLGetWindowsInformationDWORD(L"Nonexistent-License-Value", &value);
    ok(res == SL_E_VALUE_NOT_FOUND, "expected SL_E_VALUE_NOT_FOUND, got %08lx\n", res);
    ok(value == 0xdeadbeef, "expected value = 0xdeadbeef, got %lu\n", value);

    value = 0xdeadbeef;
    res = SLGetWindowsInformationDWORD(L"", &value);
    ok(res == SL_E_RIGHT_NOT_GRANTED || broken(res == 0xd000000d) /* Win 8 */,
       "expected SL_E_RIGHT_NOT_GRANTED, got %08lx\n", res);
    ok(value == 0xdeadbeef, "expected value = 0xdeadbeef, got %lu\n", value);

    value = 0xdeadbeef;
    res = SLGetWindowsInformationDWORD(L"Kernel-MUI-Language-Allowed", &value);
    ok(res == SL_E_DATATYPE_MISMATCHED, "expected SL_E_DATATYPE_MISMATCHED, got %08lx\n", res);
    ok(value == 0xdeadbeef, "expected value = 0xdeadbeef, got %lu\n", value);

    value = 0xdeadbeef;
    res = SLGetWindowsInformationDWORD(L"Kernel-MUI-Number-Allowed", &value);
    ok(res == S_OK, "expected S_OK, got %lu\n", res);
    ok(value != 0xdeadbeef, "expected value != 0xdeadbeef\n");
}


static void test_license_files(void)
{
    static const BYTE invalid[] = "not an XrML license";
    SLID id = {0};
    BYTE *blob;
    HSLC ctx;
    UINT len;
    HRESULT hr;

    hr = SLOpen(NULL);
    ok(hr == E_INVALIDARG, "Unexpected result %#lx.\n", hr);
    hr = SLOpen(&ctx);
    ok(hr == S_OK, "Unexpected result %#lx.\n", hr);
    if (FAILED(hr)) return;

    hr = SLInstallLicense(NULL, sizeof(invalid), invalid, &id);
    ok(hr == E_INVALIDARG, "Unexpected result %#lx.\n", hr);
    hr = SLInstallLicense(ctx, 0, invalid, &id);
    ok(hr == E_INVALIDARG, "Unexpected result %#lx.\n", hr);
    hr = SLInstallLicense(ctx, sizeof(invalid), NULL, &id);
    ok(hr == E_INVALIDARG, "Unexpected result %#lx.\n", hr);
    hr = SLInstallLicense(ctx, sizeof(invalid), invalid, NULL);
    ok(hr == E_INVALIDARG, "Unexpected result %#lx.\n", hr);
    hr = SLInstallLicense(ctx, sizeof(invalid), invalid, &id);
    ok(hr == SL_E_INVALID_LICENSE || hr == SL_E_LUA_ACCESSDENIED || hr == E_ACCESSDENIED,
       "Unexpected result %#lx.\n", hr);
    hr = SLGetLicenseFileId(ctx, sizeof(invalid), invalid, &id);
    ok(hr == SL_E_LICENSE_FILE_NOT_INSTALLED, "Unexpected result %#lx.\n", hr);
    hr = SLGetLicense(ctx, &id, &len, &blob);
    ok(hr == SL_E_LICENSE_FILE_NOT_INSTALLED, "Unexpected result %#lx.\n", hr);
    hr = SLGetLicense(ctx, NULL, &len, &blob);
    ok(hr == E_INVALIDARG, "Unexpected result %#lx.\n", hr);
    hr = SLGetLicense(ctx, &id, NULL, &blob);
    ok(hr == E_INVALIDARG, "Unexpected result %#lx.\n", hr);
    hr = SLGetLicense(ctx, &id, &len, NULL);
    ok(hr == E_INVALIDARG, "Unexpected result %#lx.\n", hr);
    hr = SLClose(ctx);
    ok(hr == S_OK, "Unexpected result %#lx.\n", hr);
}

START_TEST(slc)
{
    test_license_files();
    test_SLGetWindowsInformationDWORD();
}
