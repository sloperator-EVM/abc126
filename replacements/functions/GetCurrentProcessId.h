#ifndef WINRUN_FUNCTION_GETCURRENTPROCESSID_H
#define WINRUN_FUNCTION_GETCURRENTPROCESSID_H
#include "../lib.h"

DWORD WG_API GetCurrentProcessId(void){
    return (DWORD)getpid();
}
#endif
