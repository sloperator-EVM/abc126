#ifndef WINRUN_WINAPI_LIB_H
#define WINRUN_WINAPI_LIB_H

#include "winrun/abi.h"

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

#define WG_API WINRUN_MS_ABI

typedef int BOOL;
typedef uint8_t BYTE;
typedef uint8_t *PBYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef char *LPSTR;
typedef uint32_t UINT;
typedef uintptr_t ULONG_PTR;

#define MOUSEEVENTF_MOVE       0x0001
#define MOUSEEVENTF_LEFTDOWN   0x0002
#define MOUSEEVENTF_LEFTUP     0x0004
#define MOUSEEVENTF_RIGHTDOWN  0x0008
#define MOUSEEVENTF_RIGHTUP    0x0010
#define MOUSEEVENTF_MIDDLEDOWN 0x0020
#define MOUSEEVENTF_MIDDLEUP   0x0040
#define MOUSEEVENTF_XDOWN      0x0080
#define MOUSEEVENTF_XUP        0x0100
#define MOUSEEVENTF_WHEEL      0x0800
#define MOUSEEVENTF_HWHEEL     0x1000
#define MOUSEEVENTF_ABSOLUTE   0x8000

#define INPUT_MOUSE    0
#define INPUT_KEYBOARD 1
#define INPUT_HARDWARE 2

#define MAPVK_VK_TO_VSC    0
#define MAPVK_VSC_TO_VK    1
#define MAPVK_VK_TO_CHAR   2
#define MAPVK_VSC_TO_VK_EX 3
#define MAPVK_VK_TO_VSC_EX 4

#define VK_RCONTROL 0xA3
#define VK_RMENU    0xA5
#define VK_LSHIFT   0xA0
#define VK_RSHIFT   0xA1
#define VK_LWIN     0x5B
#define VK_RWIN     0x5C
#define VK_APPS     0x5D

#define EV_KEY 0x01
#define EV_REL 0x02
#define BTN_LEFT 0x110
#define BTN_RIGHT 0x111
#define REL_WHEEL 0x08
#define REL_HWHEEL 0x06

typedef struct {
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
} RECT;

typedef struct {
    LONG x;
    LONG y;
} POINT;

typedef struct {
    WORD wVk;
    WORD wScan;
    DWORD dwFlags;
    DWORD time;
    ULONG_PTR dwExtraInfo;
} KEYBDINPUT;

typedef struct {
    LONG dx;
    LONG dy;
    DWORD mouseData;
    DWORD dwFlags;
    DWORD time;
    ULONG_PTR dwExtraInfo;
} MOUSEINPUT;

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

typedef struct _SYSTEMTIME {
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
    void *debug_info;
    long lock_count;
    long recursion_count;
    void *owning_thread;
    void *lock_semaphore;
    unsigned long spin_count;
} CRITICAL_SECTION;

typedef struct {
    void *BaseAddress;
    void *AllocationBase;
    DWORD AllocationProtect;
    size_t RegionSize;
    DWORD State;
    DWORD Protect;
    DWORD Type;
} MEMORY_BASIC_INFORMATION_WG;

struct wl_display;
static struct wl_display *display;
static bool is_initilized;
static LONG cursor_x;
static LONG cursor_y;
static bool is_button_pressed[512];
static BYTE current_keybd_state[256];
static void *g_tls_values[128];
static bool g_tls_used[128];

static bool winapi_debug_enabled(void) {
    const char *debug = getenv("WINRUN_DEBUG");
    return debug && debug[0] != '\0' && strcmp(debug, "0") != 0;
}

static void winapi_debug_log(const char *function, const char *format, ...) {
    if (!winapi_debug_enabled()) {
        return;
    }

    fprintf(stderr, "winrun [winapi] %s", function);
    if (format && format[0] != '\0') {
        fprintf(stderr, ": ");
        va_list args;
        va_start(args, format);
        vfprintf(stderr, format, args);
        va_end(args);
    }
    fputc('\n', stderr);
}

static int wl_display_dispatch(struct wl_display *unused_display) {
    (void)unused_display;
    return 0;
}

static void WG_API MAIN_INIT(void) {
    winapi_debug_log("MAIN_INIT", "initializing replacement shim state");
    is_initilized = true;
}


static int winapi_to_linux_key(int key) {
    return (key >= 0 && key < (int)(sizeof(is_button_pressed) / sizeof(is_button_pressed[0]))) ? key : 0;
}

static int linux_to_winapi_key(int key) {
    return (key >= 0 && key < 256) ? key : -1;
}

static const char *GetKeyNameFromScanCode(UINT scan_code) {
    (void)scan_code;
    return "";
}

static void send_absolute(int x, int y) {
    winapi_debug_log("send_absolute", "x=%d y=%d", x, y);
    cursor_x = x;
    cursor_y = y;
}

static void mouseMove(int dx, int dy) {
    cursor_x += dx;
    cursor_y += dy;
    winapi_debug_log("mouseMove", "dx=%d dy=%d -> x=%d y=%d", dx, dy, cursor_x, cursor_y);
}

static void emit_mouse(int type, int code, int value) {
    winapi_debug_log("emit_mouse", "type=%d code=%d value=%d", type, code, value);
    if (code >= 0 && code < (int)(sizeof(is_button_pressed) / sizeof(is_button_pressed[0]))) {
        is_button_pressed[code] = value != 0;
    }
}

static void sync_mouse(void) {
    winapi_debug_log("sync_mouse", "sync requested");
}

static void emit(int type, int code, int value) {
    winapi_debug_log("emit", "type=%d code=%d value=%d", type, code, value);
    if (code >= 0 && code < (int)(sizeof(is_button_pressed) / sizeof(is_button_pressed[0]))) {
        is_button_pressed[code] = value != 0;
    }
}

BOOL WG_API SetCursorPos(int x, int y) {
    winapi_debug_log("SetCursorPos", "x=%d y=%d", x, y);
    if (!is_initilized) MAIN_INIT();
    send_absolute(x, y);
    return 1;
}

BOOL WG_API ClipCursor(const RECT *rect) {
    if (rect) {
        winapi_debug_log("ClipCursor", "left=%d top=%d right=%d bottom=%d", rect->left, rect->top, rect->right, rect->bottom);
    } else {
        winapi_debug_log("ClipCursor", "rect=NULL");
    }
    if (!is_initilized) MAIN_INIT();
    return 1;
}

void WG_API InitializeCriticalSection(CRITICAL_SECTION *critical_section) {
    if (critical_section) memset(critical_section, 0, sizeof(*critical_section));
}

void WG_API DeleteCriticalSection(CRITICAL_SECTION *critical_section) {
    (void)critical_section;
}

void WG_API EnterCriticalSection(CRITICAL_SECTION *critical_section) {
    (void)critical_section;
}

void WG_API LeaveCriticalSection(CRITICAL_SECTION *critical_section) {
    (void)critical_section;
}

BOOL WG_API TryEnterCriticalSection(CRITICAL_SECTION *critical_section) {
    (void)critical_section;
    return 1;
}

void *WG_API SetUnhandledExceptionFilter(void *filter) {
    (void)filter;
    return NULL;
}

DWORD WG_API GetCurrentThreadId(void) {
#ifdef SYS_gettid
    return (DWORD)syscall(SYS_gettid);
#else
    return (DWORD)getpid();
#endif
}

DWORD WG_API TlsAlloc(void) {
    winapi_debug_log("TlsAlloc", "allocating TLS slot");
    for (DWORD i = 0; i < (DWORD)(sizeof(g_tls_used) / sizeof(g_tls_used[0])); ++i) {
        if (!g_tls_used[i]) {
            g_tls_used[i] = true;
            g_tls_values[i] = NULL;
            return i;
        }
    }
    errno = ENOMEM;
    return 0xFFFFFFFFu;
}

BOOL WG_API TlsFree(DWORD index) {
    if (index >= (DWORD)(sizeof(g_tls_used) / sizeof(g_tls_used[0])) || !g_tls_used[index]) {
        errno = EINVAL;
        return 0;
    }
    g_tls_used[index] = false;
    g_tls_values[index] = NULL;
    return 1;
}

BOOL WG_API TlsSetValue(DWORD index, void *value) {
    winapi_debug_log("TlsSetValue", "index=%u value=%p", index, value);
    if (index >= (DWORD)(sizeof(g_tls_used) / sizeof(g_tls_used[0])) || !g_tls_used[index]) {
        errno = EINVAL;
        return 0;
    }
    g_tls_values[index] = value;
    return 1;
}

void *WG_API TlsGetValue(DWORD index) {
    winapi_debug_log("TlsGetValue", "index=%u", index);
    if (index >= (DWORD)(sizeof(g_tls_used) / sizeof(g_tls_used[0])) || !g_tls_used[index]) {
        errno = EINVAL;
        return NULL;
    }
    return g_tls_values[index];
}

BOOL WG_API VirtualProtect(void *address, size_t size, DWORD new_protect, DWORD *old_protect) {
    winapi_debug_log("VirtualProtect", "address=%p size=%zu protect=0x%x", address, size, new_protect);
    (void)size;
    (void)new_protect;
    if (old_protect) *old_protect = 0x04;
    return 1;
}

size_t WG_API VirtualQuery(const void *address, MEMORY_BASIC_INFORMATION_WG *buffer, size_t length) {
    winapi_debug_log("VirtualQuery", "address=%p length=%zu", address, length);
    if (!buffer || length < sizeof(*buffer)) {
        errno = EINVAL;
        return 0;
    }
    buffer->BaseAddress = (void *)address;
    buffer->AllocationBase = (void *)address;
    buffer->AllocationProtect = 0x04;
    buffer->RegionSize = 4096;
    buffer->State = 0x1000;
    buffer->Protect = 0x04;
    buffer->Type = 0x20000;
    return sizeof(*buffer);
}

void WG_API ExitProcess(UINT exit_code) {
    exit((int)exit_code);
}

BOOL WG_API Beep(DWORD frequency, DWORD duration) {
    (void)frequency;
    usleep((useconds_t)duration * 1000u);
    return 1;
}

UINT WG_API GetACP(void) {
    return 65001;
}

BOOL WG_API IsDBCSLeadByteEx(UINT code_page, BYTE test_char) {
    (void)code_page;
    (void)test_char;
    return 0;
}

int WG_API MultiByteToWideChar(UINT code_page, DWORD flags, const char *src, int src_len, unsigned short *dst, int dst_len) {
    (void)code_page;
    (void)flags;
    if (!src) {
        errno = EINVAL;
        return 0;
    }
    size_t len = (src_len < 0) ? strlen(src) + 1 : (size_t)src_len;
    if (!dst || dst_len == 0) return (int)len;
    size_t out = len < (size_t)dst_len ? len : (size_t)dst_len;
    for (size_t i = 0; i < out; ++i) dst[i] = (unsigned char)src[i];
    return (int)out;
}

int WG_API WideCharToMultiByte(UINT code_page, DWORD flags, const unsigned short *src, int src_len, char *dst, int dst_len, const char *default_char, int *used_default_char) {
    (void)code_page;
    (void)flags;
    (void)default_char;
    if (used_default_char) *used_default_char = 0;
    if (!src) {
        errno = EINVAL;
        return 0;
    }
    size_t len = 0;
    if (src_len < 0) {
        while (src[len]) ++len;
        ++len;
    } else {
        len = (size_t)src_len;
    }
    if (!dst || dst_len == 0) return (int)len;
    size_t out = len < (size_t)dst_len ? len : (size_t)dst_len;
    for (size_t i = 0; i < out; ++i) dst[i] = (char)(src[i] & 0xff);
    return (int)out;
}

#endif
