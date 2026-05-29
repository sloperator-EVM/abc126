#ifndef WINRUN_FUNCTION_MOUSE_EVENT_H
#define WINRUN_FUNCTION_MOUSE_EVENT_H
#include "../lib.h"
#include "SendInput.h"

void WG_API mouse_event(DWORD dwFlags, DWORD dx, DWORD dy, DWORD dwData, ULONG_PTR dwExtraInfo){
    winapi_debug_log("mouse_event", "flags=0x%x dx=%u dy=%u data=%u extra=%p", dwFlags, dx, dy, dwData, (void *)dwExtraInfo);
    if (!is_initilized) MAIN_INIT();
    INPUT inp;
    memset(&inp, 0, sizeof(inp));
    inp.type = INPUT_MOUSE;
    inp.mi.dwFlags = dwFlags;
    inp.mi.dx = (LONG)dx;
    inp.mi.dy = (LONG)dy;
    inp.mi.mouseData = dwData;
    inp.mi.dwExtraInfo = dwExtraInfo;
    INPUT inps[1] = {inp};
    SendInput(1, inps, sizeof(INPUT));
}
#endif
