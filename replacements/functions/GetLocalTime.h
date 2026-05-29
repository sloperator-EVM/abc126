#ifndef WINRUN_FUNCTION_GETLOCALTIME_H
#define WINRUN_FUNCTION_GETLOCALTIME_H
#include "../lib.h"

void WG_API GetLocalTime(SYSTEMTIME *lpSystemTime){
    winapi_debug_log("GetLocalTime", "systemTime=%p", (void *)lpSystemTime);
    if (!lpSystemTime) return;
    time_t rawtime;
    time(&rawtime);
    struct tm *local_time = localtime(&rawtime);
    if (!local_time) {
        memset(lpSystemTime, 0, sizeof(*lpSystemTime));
        return;
    }
    (*lpSystemTime).wDay = (WORD)local_time -> tm_mday;
    (*lpSystemTime).wHour = (WORD)local_time -> tm_hour;
    (*lpSystemTime).wMinute = (WORD)local_time -> tm_min;
    (*lpSystemTime).wSecond = (WORD)local_time -> tm_sec;
    (*lpSystemTime).wYear = (WORD)(local_time -> tm_year + 1900);
    (*lpSystemTime).wMonth = (WORD)(local_time -> tm_mon + 1);
    (*lpSystemTime).wDayOfWeek = (WORD)local_time -> tm_wday;
    (*lpSystemTime).wMilliseconds = 0;
}
#endif
