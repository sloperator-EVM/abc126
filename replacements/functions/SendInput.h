#ifndef WINRUN_FUNCTION_SENDINPUT_H
#define WINRUN_FUNCTION_SENDINPUT_H
#include "../lib.h"

UINT WG_API SendInput(UINT cInputs, INPUT inputs[], int cbSize){
    winapi_debug_log("SendInput", "count=%u cbSize=%d inputs=%p", cInputs, cbSize, (void *)inputs);
    (void)cbSize;
    if (!inputs && cInputs != 0) {
        SetLastError(87);
        return 0;
    }
    if (!is_initilized) MAIN_INIT();
    for (UINT i = 0; i < cInputs; i++){
        INPUT input = inputs[i];
        switch (input.type){
            case (INPUT_MOUSE):
                switch (input.mi.dwFlags){
                    case (MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE):
                        SetCursorPos(input.mi.dx, input.mi.dy);
                        break;
                    case (MOUSEEVENTF_MOVE):
                        mouseMove(input.mi.dx, input.mi.dy);
                        break;
                    case (MOUSEEVENTF_LEFTDOWN):
                        emit_mouse(EV_KEY, BTN_LEFT, 1);
                        sync_mouse();
                        break;
                    case (MOUSEEVENTF_LEFTUP):
                        emit_mouse(EV_KEY, BTN_LEFT, 0);
                        sync_mouse();
                        break;
                    case (MOUSEEVENTF_RIGHTDOWN):
                        emit_mouse(EV_KEY, BTN_RIGHT, 1);
                        sync_mouse();
                        break;
                    case (MOUSEEVENTF_RIGHTUP):
                        emit_mouse(EV_KEY, BTN_RIGHT, 0);
                        sync_mouse();
                        break;
                    case (MOUSEEVENTF_WHEEL):
                        emit_mouse(EV_REL, REL_WHEEL, (int)input.mi.mouseData);
                        sync_mouse();
                        break;
                    case (MOUSEEVENTF_HWHEEL):
                        emit_mouse(EV_REL, REL_HWHEEL, (int)input.mi.mouseData);
                        sync_mouse();
                        break;
                }
                break;
            case (INPUT_KEYBOARD): {
                bool is_pressed = input.ki.dwFlags == 0;
                emit(EV_KEY, winapi_to_linux_key(input.ki.wVk), is_pressed);
                break;
            }
            default:
                return i;
        }
    }
    winapi_debug_log("SendInput", "processed=%u", cInputs);
    return cInputs;
}
#endif
