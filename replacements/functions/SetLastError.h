#ifndef WINRUN_FUNCTION_SETLASTERROR_H
#define WINRUN_FUNCTION_SETLASTERROR_H
#include "../lib.h"

void WG_API SetLastError(DWORD dwErrCode){
    errno = (int)dwErrCode;
}
#endif
