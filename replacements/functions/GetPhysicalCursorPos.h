#ifndef WINRUN_FUNCTION_GETPHYSICALCURSORPOS_H
#define WINRUN_FUNCTION_GETPHYSICALCURSORPOS_H
#include "../lib.h"

BOOL WG_API GetPhysicalCursorPos(POINT *lpPoint){
    winapi_debug_log("GetPhysicalCursorPos", "point=%p", (void *)lpPoint);
    return GetCursorPos(lpPoint);
}
#endif
