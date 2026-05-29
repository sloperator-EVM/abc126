#ifndef WINRUN_FUNCTION_GETLASTERROR_H
#define WINRUN_FUNCTION_GETLASTERROR_H
#include "../lib.h"

DWORD WG_API GetLastError(void){
    return (DWORD)errno;
}
#endif
