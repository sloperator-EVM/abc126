#ifndef WINRUN_FUNCTION_GETKEYNAMETEXTA_H
#define WINRUN_FUNCTION_GETKEYNAMETEXTA_H
#include "../lib.h"

int WG_API GetKeyNameTextA(LONG lParam, LPSTR lpString, int cchSize){
    winapi_debug_log("GetKeyNameTextA", "lParam=0x%x buffer=%p size=%d", (unsigned)lParam, (void *)lpString, cchSize);
    if (!lpString || cchSize <= 0) {
        SetLastError(87);
        return 0;
    }
    UINT scanCode = (UINT)((lParam >> 16) & 0xFF);
    const char *name = GetKeyNameFromScanCode(scanCode);
    strncpy(lpString, name, (size_t)cchSize - 1);
    lpString[cchSize - 1] = '\0';
    return (int)strlen(lpString);
}
#endif
