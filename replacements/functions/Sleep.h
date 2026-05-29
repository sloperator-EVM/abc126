#ifndef WINRUN_FUNCTION_SLEEP_H
#define WINRUN_FUNCTION_SLEEP_H
#include "../lib.h"

void WG_API Sleep(DWORD dwMilliseconds){
    winapi_debug_log("Sleep", "milliseconds=%u", dwMilliseconds);
    struct timespec req = {
        .tv_sec = (time_t)(dwMilliseconds / 1000u),
        .tv_nsec = (long)((dwMilliseconds % 1000u) * 1000000UL),
    };
    while (nanosleep(&req, &req) != 0 && errno == EINTR) {
    }
}
#endif
