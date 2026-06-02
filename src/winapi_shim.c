#include "winrun/abi.h"
#include "input_backend.h"

#include <stdint.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef int BOOL;
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef uint32_t UINT;
typedef uintptr_t ULONG_PTR;

typedef struct {
    LONG x;
    LONG y;
} POINT;

typedef struct {
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
} SYSTEMTIME;

typedef struct {
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
} RECT;

typedef struct {
    LONG dx;
    LONG dy;
    DWORD mouseData;
    DWORD dwFlags;
    DWORD time;
    ULONG_PTR dwExtraInfo;
} MOUSEINPUT;

typedef struct {
    WORD wVk;
    WORD wScan;
    DWORD dwFlags;
    DWORD time;
    ULONG_PTR dwExtraInfo;
} KEYBDINPUT;

typedef struct {
    DWORD uMsg;
    WORD wParamL;
    WORD wParamH;
} HARDWAREINPUT;

typedef struct {
    DWORD type;
    union {
        MOUSEINPUT mi;
        KEYBDINPUT ki;
        HARDWAREINPUT hi;
    };
} INPUT;

static DWORD g_last_error;

DWORD WINRUN_MS_ABI GetCurrentProcessId(void) {
    return (DWORD)getpid();
}

DWORD WINRUN_MS_ABI GetLastError(void) {
    return g_last_error;
}

void WINRUN_MS_ABI SetLastError(DWORD error) {
    g_last_error = error;
}

void WINRUN_MS_ABI Sleep(DWORD milliseconds) {
    struct timespec req = {
        .tv_sec = (time_t)(milliseconds / 1000U),
        .tv_nsec = (long)((milliseconds % 1000U) * 1000000UL),
    };
    while (nanosleep(&req, &req) != 0) {
    }
}

DWORD WINRUN_MS_ABI GetTickCount(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    return (DWORD)(((uint64_t)ts.tv_sec * 1000ULL) + ((uint64_t)ts.tv_nsec / 1000000ULL));
}

void WINRUN_MS_ABI GetSystemTime(SYSTEMTIME *system_time) {
    if (!system_time) {
        return;
    }
    time_t raw = time(NULL);
    struct tm tm_value;
    if (!gmtime_r(&raw, &tm_value)) {
        memset(system_time, 0, sizeof(*system_time));
        return;
    }
    system_time->wYear = (WORD)(tm_value.tm_year + 1900);
    system_time->wMonth = (WORD)(tm_value.tm_mon + 1);
    system_time->wDayOfWeek = (WORD)tm_value.tm_wday;
    system_time->wDay = (WORD)tm_value.tm_mday;
    system_time->wHour = (WORD)tm_value.tm_hour;
    system_time->wMinute = (WORD)tm_value.tm_min;
    system_time->wSecond = (WORD)tm_value.tm_sec;
    system_time->wMilliseconds = 0;
}

void WINRUN_MS_ABI GetLocalTime(SYSTEMTIME *system_time) {
    if (!system_time) {
        return;
    }
    time_t raw = time(NULL);
    struct tm tm_value;
    if (!localtime_r(&raw, &tm_value)) {
        memset(system_time, 0, sizeof(*system_time));
        return;
    }
    system_time->wYear = (WORD)(tm_value.tm_year + 1900);
    system_time->wMonth = (WORD)(tm_value.tm_mon + 1);
    system_time->wDayOfWeek = (WORD)tm_value.tm_wday;
    system_time->wDay = (WORD)tm_value.tm_mday;
    system_time->wHour = (WORD)tm_value.tm_hour;
    system_time->wMinute = (WORD)tm_value.tm_min;
    system_time->wSecond = (WORD)tm_value.tm_sec;
    system_time->wMilliseconds = 0;
}

BOOL WINRUN_MS_ABI GetCursorPos(POINT *point) {
    if (!point) {
        SetLastError(87);
        return 0;
    }
    winrun_point backend_point;
    if (!winrun_input_get_cursor_pos(&backend_point)) {
        return 0;
    }
    point->x = backend_point.x;
    point->y = backend_point.y;
    return 1;
}

BOOL WINRUN_MS_ABI GetPhysicalCursorPos(POINT *point) {
    return GetCursorPos(point);
}

BOOL WINRUN_MS_ABI SetCursorPos(int x, int y) {
    return winrun_input_set_cursor_pos(x, y);
}

BOOL WINRUN_MS_ABI ClipCursor(const RECT *rect) {
    (void)rect;
    return 1;
}

short WINRUN_MS_ABI GetKeyState(int key) {
    return winrun_input_get_key_state(key);
}

BOOL WINRUN_MS_ABI GetKeyboardState(BYTE *key_state) {
    if (!key_state) {
        SetLastError(87);
        return 0;
    }
    return winrun_input_get_keyboard_state(key_state);
}

BOOL WINRUN_MS_ABI SetKeyboardState(const BYTE *key_state) {
    return winrun_input_set_keyboard_state(key_state);
}

UINT WINRUN_MS_ABI MapVirtualKeyA(UINT code, UINT map_type) {
    return winrun_input_map_virtual_key(code, map_type);
}

int WINRUN_MS_ABI GetKeyNameTextA(LONG lparam, char *string, int size) {
    return winrun_input_get_key_name_text(lparam, string, size);
}

UINT WINRUN_MS_ABI SendInput(UINT count, INPUT *inputs, int input_size) {
    UINT sent = winrun_input_send(count, (const winrun_input *)inputs, input_size);
    if (sent == 0 && count != 0) {
        SetLastError(87);
    }
    return sent;
}

void WINRUN_MS_ABI keybd_event(BYTE vk, BYTE scan, DWORD flags, ULONG_PTR extra_info) {
    winrun_input_keybd_event(vk, scan, flags, extra_info);
}

void WINRUN_MS_ABI mouse_event(DWORD flags, DWORD dx, DWORD dy, DWORD data, ULONG_PTR extra_info) {
    winrun_input_mouse_event(flags, dx, dy, data, extra_info);
}
