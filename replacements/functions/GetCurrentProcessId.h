#ifndef WINRUN_FUNCTION_GETCURRENTPROCESSID_H
#define WINRUN_FUNCTION_GETCURRENTPROCESSID_H
#include "../lib.h"

DWORD WG_API GetCurrentProcessId(void){
    DWORD pid = (DWORD)getpid();
    winapi_debug_log("GetCurrentProcessId", "pid=%u", pid);
    return pid;
}
#endif
