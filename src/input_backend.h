#ifndef WINRUN_INPUT_BACKEND_H
#define WINRUN_INPUT_BACKEND_H

#include <stdint.h>

typedef int32_t winrun_long;
typedef uint8_t winrun_byte;
typedef uint16_t winrun_word;
typedef uint32_t winrun_dword;
typedef uint32_t winrun_uint;
typedef uintptr_t winrun_ulong_ptr;

typedef struct {
    winrun_long x;
    winrun_long y;
} winrun_point;

typedef struct {
    winrun_long dx;
    winrun_long dy;
    winrun_dword mouseData;
    winrun_dword dwFlags;
    winrun_dword time;
    winrun_ulong_ptr dwExtraInfo;
} winrun_mouse_input;

typedef struct {
    winrun_word wVk;
    winrun_word wScan;
    winrun_dword dwFlags;
    winrun_dword time;
    winrun_ulong_ptr dwExtraInfo;
} winrun_keyboard_input;

typedef struct {
    winrun_dword uMsg;
    winrun_word wParamL;
    winrun_word wParamH;
} winrun_hardware_input;

typedef struct {
    winrun_dword type;
    union {
        winrun_mouse_input mi;
        winrun_keyboard_input ki;
        winrun_hardware_input hi;
    };
} winrun_input;

int winrun_input_get_cursor_pos(winrun_point *point);
int winrun_input_set_cursor_pos(int x, int y);
int16_t winrun_input_get_key_state(int vk);
int winrun_input_get_keyboard_state(winrun_byte *state);
int winrun_input_set_keyboard_state(const winrun_byte *state);
winrun_uint winrun_input_send(winrun_uint count, const winrun_input *inputs, int input_size);
void winrun_input_keybd_event(winrun_byte vk, winrun_byte scan, winrun_dword flags, winrun_ulong_ptr extra_info);
void winrun_input_mouse_event(winrun_dword flags, winrun_dword dx, winrun_dword dy, winrun_dword data, winrun_ulong_ptr extra_info);
winrun_uint winrun_input_map_virtual_key(winrun_uint code, winrun_uint map_type);
int winrun_input_get_key_name_text(winrun_long lparam, char *string, int size);

#endif
