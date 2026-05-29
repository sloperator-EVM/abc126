#ifndef WINRUN_FUNCTION_GETSYSTEMTIME_H
#define WINRUN_FUNCTION_GETSYSTEMTIME_H
#include "../lib.h"

void WG_API GetSystemTime(SYSTEMTIME *lpSystemTime){
    winapi_debug_log("GetSystemTime", "systemTime=%p", (void *)lpSystemTime);
    if (!lpSystemTime) return;
    time_t rawtime;
    time(&rawtime);
    struct tm *utc_time = gmtime(&rawtime);
    if (!utc_time) {
        memset(lpSystemTime, 0, sizeof(*lpSystemTime));
        return;
    }
    (*lpSystemTime).wDay = (WORD)utc_time -> tm_mday;
    (*lpSystemTime).wHour = (WORD)utc_time -> tm_hour;
    (*lpSystemTime).wMinute = (WORD)utc_time -> tm_min;
    (*lpSystemTime).wSecond = (WORD)utc_time -> tm_sec;
    (*lpSystemTime).wYear = (WORD)(utc_time -> tm_year + 1900);
    (*lpSystemTime).wMonth = (WORD)(utc_time -> tm_mon + 1);
    (*lpSystemTime).wDayOfWeek = (WORD)utc_time -> tm_wday;
    (*lpSystemTime).wMilliseconds = 0;
}
#endif
