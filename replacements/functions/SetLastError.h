#ifndef WINRUN_FUNCTION_SETLASTERROR_H
#define WINRUN_FUNCTION_SETLASTERROR_H
#include "../lib.h"

void WG_API SetLastError(DWORD dwErrCode){
    winapi_debug_log("SetLastError", "error=%u", dwErrCode);
    errno = (int)dwErrCode;
}
#endif
