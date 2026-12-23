#include <stdarg.h>
#include "windef.h"
#include "winbase.h"
#include "winternl.h"

BOOL WINAPI SetFileShortNameW(HANDLE file, const WCHAR *name)
{
    SetLastError(ERROR_NOT_SUPPORTED);
    return FALSE;
}

BOOL WINAPI SetFileShortNameA(HANDLE file, const char *name)
{
    SetLastError(ERROR_NOT_SUPPORTED);
    return FALSE;
}

LONG WINAPI FindPackagesByPackageFamily(const WCHAR *family, UINT32 flags, UINT32 *count,
                                       WCHAR **names, UINT32 *size, WCHAR *buffer, UINT32 *properties)
{
    if (!family || !count || !size) return ERROR_INVALID_PARAMETER;
    *count = *size = 0;
    return ERROR_SUCCESS;
}
