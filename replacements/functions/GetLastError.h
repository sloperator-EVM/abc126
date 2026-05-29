#ifndef WINRUN_FUNCTION_GETLASTERROR_H
#define WINRUN_FUNCTION_GETLASTERROR_H
#include "../lib.h"

DWORD WG_API GetLastError(void){
    DWORD error = (DWORD)errno;
    winapi_debug_log("GetLastError", "error=%u", error);
    return error;
}
#endif
