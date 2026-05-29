#ifndef WINRUN_FUNCTION_KEYBD_EVENT_H
#define WINRUN_FUNCTION_KEYBD_EVENT_H
#include "../lib.h"
#include "SendInput.h"

void WG_API keybd_event(BYTE bVk, BYTE bScan, BYTE dwFlags, ULONG_PTR dwExtraInfo){
    winapi_debug_log("keybd_event", "vk=%u scan=%u flags=0x%x extra=%p", bVk, bScan, dwFlags, (void *)dwExtraInfo);
    if (!is_initilized) MAIN_INIT();
    INPUT inp;
    memset(&inp, 0, sizeof(inp));
    inp.type = INPUT_KEYBOARD;
    inp.ki.wVk = bVk;
    inp.ki.wScan = bScan;
    inp.ki.dwFlags = dwFlags;
    inp.ki.dwExtraInfo = dwExtraInfo;
    INPUT inps[1] = {inp};
    SendInput(1, inps, sizeof(INPUT));
}
#endif
