#ifndef WINRUN_FUNCTION_GETKEYBOARDSTATE_H
#define WINRUN_FUNCTION_GETKEYBOARDSTATE_H
#include "../lib.h"

BOOL WG_API GetKeyboardState(PBYTE lpKeyState){
    winapi_debug_log("GetKeyboardState", "state=%p", (void *)lpKeyState);
    if (!lpKeyState) {
        SetLastError(87);
        return 0;
    }
    memset(lpKeyState, 0, 256);
    for (int i = 0; i < 256; i++){
        int vk = linux_to_winapi_key(i);
        if (vk < 256 && vk >= 0 && is_button_pressed[i]){
            lpKeyState[vk] = 0x80;
        }
    }
    memcpy(current_keybd_state, lpKeyState, 256);
    return 1;
}
#endif
