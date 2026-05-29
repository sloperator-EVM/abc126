#ifndef WINRUN_FUNCTION_GETKEYSTATE_H
#define WINRUN_FUNCTION_GETKEYSTATE_H
#include "../lib.h"

short WG_API GetKeyState(int nVirtKey){
    winapi_debug_log("GetKeyState", "vk=%d", nVirtKey);
    if (!is_initilized) MAIN_INIT();
    int linux_key = winapi_to_linux_key(nVirtKey);
    if (linux_key >= 0 && linux_key < (int)(sizeof(is_button_pressed) / sizeof(is_button_pressed[0])) && is_button_pressed[linux_key]){
        return (short)0x8000;
    }
    return 0x0000;
}
#endif
