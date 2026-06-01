#include "winrun/abi.h"
#include "winrun/builtin_registry.h"
#include "../input_backend.h"

#include <stdint.h>

typedef int BOOL;
typedef uint8_t BYTE;
typedef uint32_t DWORD;
typedef uint32_t UINT;
typedef uintptr_t ULONG_PTR;

static BOOL WINRUN_MS_ABI builtin_GetCursorPos(winrun_point *point) {
    return winrun_input_get_cursor_pos(point);
}

static BOOL WINRUN_MS_ABI builtin_GetPhysicalCursorPos(winrun_point *point) {
    return winrun_input_get_cursor_pos(point);
}

static BOOL WINRUN_MS_ABI builtin_SetCursorPos(int x, int y) {
    return winrun_input_set_cursor_pos(x, y);
}

static short WINRUN_MS_ABI builtin_GetKeyState(int key) {
    return winrun_input_get_key_state(key);
}

static BOOL WINRUN_MS_ABI builtin_GetKeyboardState(BYTE *state) {
    return winrun_input_get_keyboard_state(state);
}

static BOOL WINRUN_MS_ABI builtin_SetKeyboardState(const BYTE *state) {
    return winrun_input_set_keyboard_state(state);
}

static UINT WINRUN_MS_ABI builtin_MapVirtualKeyA(UINT code, UINT map_type) {
    return winrun_input_map_virtual_key(code, map_type);
}

static int WINRUN_MS_ABI builtin_GetKeyNameTextA(int32_t lparam, char *string, int size) {
    return winrun_input_get_key_name_text(lparam, string, size);
}

static UINT WINRUN_MS_ABI builtin_SendInput(UINT count, const winrun_input *inputs, int input_size) {
    return winrun_input_send(count, inputs, input_size);
}

static void WINRUN_MS_ABI builtin_keybd_event(BYTE vk, BYTE scan, DWORD flags, ULONG_PTR extra_info) {
    winrun_input_keybd_event(vk, scan, flags, extra_info);
}

static void WINRUN_MS_ABI builtin_mouse_event(DWORD flags, DWORD dx, DWORD dy, DWORD data, ULONG_PTR extra_info) {
    winrun_input_mouse_event(flags, dx, dy, data, extra_info);
}

__attribute__((constructor)) static void register_winapi_input(void) {
    builtin_registry_register("GetCursorPos", builtin_GetCursorPos);
    builtin_registry_register("GetPhysicalCursorPos", builtin_GetPhysicalCursorPos);
    builtin_registry_register("SetCursorPos", builtin_SetCursorPos);
    builtin_registry_register("GetKeyState", builtin_GetKeyState);
    builtin_registry_register("GetKeyboardState", builtin_GetKeyboardState);
    builtin_registry_register("SetKeyboardState", builtin_SetKeyboardState);
    builtin_registry_register("MapVirtualKeyA", builtin_MapVirtualKeyA);
    builtin_registry_register("GetKeyNameTextA", builtin_GetKeyNameTextA);
    builtin_registry_register("SendInput", builtin_SendInput);
    builtin_registry_register("keybd_event", builtin_keybd_event);
    builtin_registry_register("mouse_event", builtin_mouse_event);
}
