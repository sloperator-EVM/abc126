#ifndef WINRUN_FUNCTION_SETKEYBOARDSTATE_H
#define WINRUN_FUNCTION_SETKEYBOARDSTATE_H
#include "../lib.h"

BOOL WG_API SetKeyboardState(PBYTE lpKeyState){
    if (!lpKeyState) {
        SetLastError(87);
        return 0;
    }
    memcpy(current_keybd_state, lpKeyState, 256);
    return 1;
}
#endif
