/*
 * Internal declarations for sppc.dll.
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
#ifndef __WINE_SPPC_PRIVATE_H
#define __WINE_SPPC_PRIVATE_H

#define SPPC_LICENSES_KEY   L"Software\\Wine\\Sppc\\Licenses"
#define SPPC_KEYS_KEY       L"Software\\Wine\\Sppc\\Keys"
#define SPPC_ACTIVATION_KEY L"Software\\Wine\\Sppc\\Activation"
#define SPPC_KMS_KEY        L"Software\\Wine\\Sppc\\Kms"
#define SPPC_CONFIG_KEY     L"Software\\Wine\\Sppc\\Config"
#define OSPP_KEY            L"Software\\Microsoft\\OfficeSoftwareProtectionPlatform"

BOOL sppc_valid_context(HSLC handle);
void sppc_release_handle_policies(HSLC handle);
HRESULT sppc_get_slid_list_ext(SLIDTYPE query_type, const SLID *query,
                               SLIDTYPE return_type, UINT *count, SLID **ids);

#endif /* __WINE_SPPC_PRIVATE_H */
