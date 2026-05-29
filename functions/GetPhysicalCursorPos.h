#ifndef WINRUN_FUNCTION_GETPHYSICALCURSORPOS_H
#define WINRUN_FUNCTION_GETPHYSICALCURSORPOS_H
#include "../lib.h"

BOOL WG_API GetPhysicalCursorPos(POINT *lpPoint){
    return GetCursorPos(lpPoint);
}
#endif
