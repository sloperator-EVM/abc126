#include <stdio.h>
#include <stdlib.h>
#include "getAbsPos.h"
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/syscall.h>
#include "absMove.h"
#include "keyboard.h"
#include "getKeyState.h"

#if defined(__x86_64__)
#define WG_API __attribute__((ms_abi))
#else
#define WG_API
#endif

bool is_initilized = false;
static bool g_input_backend_available = false;
static bool g_input_backend_warned = false;
static __thread DWORD g_last_error = 0;
static pthread_mutex_t g_tls_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_key_t g_tls_keys[128];
static unsigned char g_tls_in_use[128];


typedef struct {
    void *debug_info;
    long lock_count;
    long recursion_count;
    void *owning_thread;
    void *lock_semaphore;
    unsigned long spin_count;
} CRITICAL_SECTION;

void WG_API InitializeCriticalSection(CRITICAL_SECTION *lpCriticalSection){
    (void)lpCriticalSection;
}

void WG_API DeleteCriticalSection(CRITICAL_SECTION *lpCriticalSection){
    (void)lpCriticalSection;
}

void WG_API EnterCriticalSection(CRITICAL_SECTION *lpCriticalSection){
    (void)lpCriticalSection;
}

void WG_API LeaveCriticalSection(CRITICAL_SECTION *lpCriticalSection){
    (void)lpCriticalSection;
}

int WG_API TryEnterCriticalSection(CRITICAL_SECTION *lpCriticalSection){
    (void)lpCriticalSection;
    return 1;
}


void WG_API MAIN_INIT(){
    is_initilized = true;
    if (access("/dev/uinput", W_OK) != 0) {
        g_input_backend_available = false;
        if (!g_input_backend_warned) {
            fprintf(stderr,
                    "winrun: /dev/uinput is not writable; using in-memory cursor fallback (no real cursor movement)\n"
                    "hint: load uinput and grant access, e.g.:\n"
                    "      sudo modprobe uinput\n"
                    "      sudo usermod -aG input $USER  # then re-login\n");
            g_input_backend_warned = true;
        }
        return;
    }

    init_tablet();
    init_virtual_mouse();
    initilize_keyboard();
    init_libinput();
    init_layer_shell();
    g_input_backend_available = (tablet.fd >= 0);
    if (!g_input_backend_available) {
        return;
    }

    pthread_t check_buttons_thread;
    pthread_create(&check_buttons_thread, NULL, check_buttons, NULL);
    
}
void WG_API MAIN_DESTROY(){
    if (!g_input_backend_available) {
        return;
    }
    destroy_tablet();
    destroy_layer_shell();
    destroy_virtual_mouse();
    destroy_keyboard();
    destroy_libinput();
}

void WG_API SetCursorPos(int x, int y) {
    if (!is_initilized) MAIN_INIT();
    cursor_x = x;
    cursor_y = y;
    if (!g_input_backend_available || tablet.fd < 0) {
        return;
    }
    send_absolute(x, y); 
}

bool WG_API GetCursorPos(POINT *point){
    if (!is_initilized) MAIN_INIT();
    (*point).x = cursor_x;
    (*point).y = cursor_y;
    return 1;
}

UINT WG_API SendInput(UINT cInputs, INPUT inputs[], int cbSize){
    (void)cbSize;
    if (!is_initilized) MAIN_INIT();
    for (int i = 0; i < cInputs; i++){
        INPUT input = inputs[i];
        switch (input.type){
            case (INPUT_MOUSE):
                if (!g_input_backend_available) {
                    if (input.mi.dwFlags == (MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE)) {
                        cursor_x = input.mi.dx;
                        cursor_y = input.mi.dy;
                    } else if (input.mi.dwFlags == MOUSEEVENTF_MOVE) {
                        cursor_x += input.mi.dx;
                        cursor_y += input.mi.dy;
                    }
                    break;
                }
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
                        emit_mouse(EV_REL, REL_WHEEL, input.mi.mouseData);
                        sync_mouse();
                        break;
                    case (MOUSEEVENTF_HWHEEL):
                        emit_mouse(EV_REL, REL_HWHEEL, input.mi.mouseData);
                        sync_mouse();
                        break;
                    
                }
                
                break;
                
            case (INPUT_KEYBOARD):
                if (!g_input_backend_available) {
                    break;
                }
                bool is_pressed = 0;
                if (input.ki.dwFlags == 0){
                    is_pressed = 1;
                }
                emit(EV_KEY, winapi_to_linux_key(input.ki.wVk), is_pressed);
                break;
            default:
                return 1;

        }
    }
    return 0;
}
void WG_API GetSystemTime(SYSTEMTIME *lpSystemTime){
    time_t rawtime;
    time(&rawtime);
    struct tm *utc_time = gmtime(&rawtime);
    (*lpSystemTime).wDay = utc_time -> tm_mday;
    (*lpSystemTime).wHour = utc_time -> tm_hour;
    (*lpSystemTime).wMinute = utc_time -> tm_min;
    (*lpSystemTime).wSecond = utc_time -> tm_sec;
    (*lpSystemTime).wYear = utc_time -> tm_year + 1900;
    (*lpSystemTime).wMonth = utc_time -> tm_mon + 1;
    (*lpSystemTime).wDayOfWeek = utc_time -> tm_wday;
}

void WG_API GetLocalTime(SYSTEMTIME *lpSystemTime){
    time_t rawtime;
    time(&rawtime);
    struct tm *utc_time = localtime(&rawtime);
    (*lpSystemTime).wDay = utc_time -> tm_mday;
    (*lpSystemTime).wHour = utc_time -> tm_hour;
    (*lpSystemTime).wMinute = utc_time -> tm_min;
    (*lpSystemTime).wSecond = utc_time -> tm_sec;
    (*lpSystemTime).wYear = utc_time -> tm_year + 1900;
    (*lpSystemTime).wMonth = utc_time -> tm_mon + 1;
    (*lpSystemTime).wDayOfWeek = utc_time -> tm_wday;
}

UINT WG_API MapVirtualKeyA(UINT uCode, UINT uMapType){
    
    switch (uMapType)
    {
    case MAPVK_VK_TO_VSC:
        return winapi_to_linux_key(uCode);
    case MAPVK_VSC_TO_VK:
        return linux_to_winapi_key(uCode);
    case MAPVK_VK_TO_CHAR:
        return uCode;
    case MAPVK_VSC_TO_VK_EX:
        switch(uCode) {
            case 0x1D: 
                return VK_RCONTROL;
                
            case 0x38: 
                return VK_RMENU;
                
            case 0x2A: 
                return VK_LSHIFT;
                
            case 0x36:  
                return VK_RSHIFT;
                
            case 0x5B: 
                return VK_LWIN;
                
            case 0x5C: 
                return VK_RWIN;
                
            case 0x5D:  
                return VK_APPS;
        default:
            return MapVirtualKeyA(uCode, MAPVK_VSC_TO_VK);
    case MAPVK_VK_TO_VSC_EX:
            //todo
            return MapVirtualKeyA(uCode, MAPVK_VK_TO_VSC);
    }
    default:
        return -1;
    }
}

void WG_API mouse_event(DWORD dwFlags, DWORD dx, DWORD dy, DWORD dwData, ULONG_PTR dwExtraInfo){
    if (!is_initilized) MAIN_INIT();
    INPUT inp;
    inp.type = INPUT_MOUSE;
    inp.mi.dwFlags = dwFlags;
    inp.mi.dx = dx;
    inp.mi.dy = dy;
    inp.mi.mouseData = dwData;
    inp.mi.dwExtraInfo = dwExtraInfo;
    INPUT inps[1] = {inp};
    SendInput(1, inps, sizeof(INPUT));
}

void WG_API keybd_event(BYTE bVk, BYTE bScan, BYTE dwFlags, ULONG_PTR dwExtraInfo){
    if (!is_initilized) MAIN_INIT();
    INPUT inp;
    inp.type = INPUT_KEYBOARD;
    inp.ki.wVk = bVk;
    inp.ki.wScan = bScan;
    inp.ki.dwFlags = dwFlags;
    inp.ki.dwExtraInfo = dwExtraInfo;
    INPUT inps[1] = {inp};
    SendInput(1, inps, sizeof(INPUT));
}

DWORD WG_API GetLastError(void){
    return g_last_error;
}

void WG_API SetLastError(DWORD error){
    g_last_error = error;
}

void WG_API Sleep(DWORD dwMilliseconds){
    struct timespec req = {
        .tv_sec = (time_t)(dwMilliseconds / 1000),
        .tv_nsec = (long)((dwMilliseconds % 1000) * 1000000UL),
    };
    while (nanosleep(&req, &req) != 0 && errno == EINTR) {
    }
}

DWORD WG_API GetTickCount(void){
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return 0;
    }
    uint64_t ms = (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
    return (DWORD)ms;
}

DWORD WG_API GetCurrentProcessId(void){
    return (DWORD)getpid();
}

DWORD WG_API GetCurrentThreadId(void){
#ifdef SYS_gettid
    return (DWORD)syscall(SYS_gettid);
#else
    return (DWORD)getpid();
#endif
}

BOOL WG_API Beep(DWORD dwFreq, DWORD dwDuration){
    (void)dwFreq;
    Sleep(dwDuration);
    return 1;
}

BOOL WG_API IsDBCSLeadByteEx(UINT CodePage, BYTE TestChar){
    (void)CodePage;
    (void)TestChar;
    return 0;
}

UINT WG_API GetACP(void){
    return 65001;
}

int WG_API MultiByteToWideChar(UINT CodePage, DWORD dwFlags, const char *lpMultiByteStr, int cbMultiByte, unsigned short *lpWideCharStr, int cchWideChar){
    (void)CodePage;
    (void)dwFlags;
    if (lpMultiByteStr == NULL) {
        SetLastError(87);
        return 0;
    }

    size_t src_len = (cbMultiByte < 0) ? strlen(lpMultiByteStr) + 1 : (size_t)cbMultiByte;
    if (lpWideCharStr == NULL || cchWideChar == 0) {
        return (int)src_len;
    }

    size_t out_len = (src_len < (size_t)cchWideChar) ? src_len : (size_t)cchWideChar;
    for (size_t i = 0; i < out_len; ++i) {
        lpWideCharStr[i] = (unsigned char)lpMultiByteStr[i];
    }
    return (int)out_len;
}

int WG_API WideCharToMultiByte(UINT CodePage, DWORD dwFlags, const unsigned short *lpWideCharStr, int cchWideChar, char *lpMultiByteStr, int cbMultiByte, const char *lpDefaultChar, int *lpUsedDefaultChar){
    (void)CodePage;
    (void)dwFlags;
    (void)lpDefaultChar;
    if (lpUsedDefaultChar != NULL) {
        *lpUsedDefaultChar = 0;
    }
    if (lpWideCharStr == NULL) {
        SetLastError(87);
        return 0;
    }

    size_t src_len = 0;
    if (cchWideChar < 0) {
        while (lpWideCharStr[src_len] != 0) {
            src_len++;
        }
        src_len++;
    } else {
        src_len = (size_t)cchWideChar;
    }

    if (lpMultiByteStr == NULL || cbMultiByte == 0) {
        return (int)src_len;
    }

    size_t out_len = (src_len < (size_t)cbMultiByte) ? src_len : (size_t)cbMultiByte;
    for (size_t i = 0; i < out_len; ++i) {
        lpMultiByteStr[i] = (char)(lpWideCharStr[i] & 0xFF);
    }
    return (int)out_len;
}

void* WG_API SetUnhandledExceptionFilter(void *lpTopLevelExceptionFilter){
    (void)lpTopLevelExceptionFilter;
    return NULL;
}

DWORD WG_API TlsAlloc(void){
    pthread_mutex_lock(&g_tls_lock);
    for (DWORD i = 0; i < (DWORD)(sizeof(g_tls_in_use) / sizeof(g_tls_in_use[0])); ++i) {
        if (!g_tls_in_use[i]) {
            if (pthread_key_create(&g_tls_keys[i], NULL) != 0) {
                pthread_mutex_unlock(&g_tls_lock);
                SetLastError(8);
                return 0xFFFFFFFFu;
            }
            g_tls_in_use[i] = 1;
            pthread_mutex_unlock(&g_tls_lock);
            return i;
        }
    }
    pthread_mutex_unlock(&g_tls_lock);
    SetLastError(8);
    return 0xFFFFFFFFu;
}

BOOL WG_API TlsFree(DWORD dwTlsIndex){
    if (dwTlsIndex >= (DWORD)(sizeof(g_tls_in_use) / sizeof(g_tls_in_use[0]))) {
        SetLastError(87);
        return 0;
    }
    pthread_mutex_lock(&g_tls_lock);
    if (!g_tls_in_use[dwTlsIndex]) {
        pthread_mutex_unlock(&g_tls_lock);
        SetLastError(87);
        return 0;
    }
    pthread_key_delete(g_tls_keys[dwTlsIndex]);
    g_tls_in_use[dwTlsIndex] = 0;
    pthread_mutex_unlock(&g_tls_lock);
    return 1;
}

BOOL WG_API TlsSetValue(DWORD dwTlsIndex, void *lpTlsValue){
    if (dwTlsIndex >= (DWORD)(sizeof(g_tls_in_use) / sizeof(g_tls_in_use[0])) || !g_tls_in_use[dwTlsIndex]) {
        SetLastError(87);
        return 0;
    }
    if (pthread_setspecific(g_tls_keys[dwTlsIndex], lpTlsValue) != 0) {
        SetLastError(87);
        return 0;
    }
    return 1;
}

void* WG_API TlsGetValue(DWORD dwTlsIndex){
    if (dwTlsIndex >= (DWORD)(sizeof(g_tls_in_use) / sizeof(g_tls_in_use[0])) || !g_tls_in_use[dwTlsIndex]) {
        SetLastError(87);
        return NULL;
    }
    return pthread_getspecific(g_tls_keys[dwTlsIndex]);
}

BOOL WG_API VirtualProtect(void *lpAddress, size_t dwSize, DWORD flNewProtect, DWORD *lpflOldProtect){
    (void)lpAddress;
    (void)dwSize;
    (void)flNewProtect;
    if (lpflOldProtect != NULL) {
        *lpflOldProtect = 0x04;
    }
    return 1;
}

typedef struct {
    void *BaseAddress;
    void *AllocationBase;
    DWORD AllocationProtect;
    size_t RegionSize;
    DWORD State;
    DWORD Protect;
    DWORD Type;
} MEMORY_BASIC_INFORMATION_WG;

size_t WG_API VirtualQuery(const void *lpAddress, MEMORY_BASIC_INFORMATION_WG *lpBuffer, size_t dwLength){
    if (lpBuffer == NULL || dwLength < sizeof(MEMORY_BASIC_INFORMATION_WG)) {
        SetLastError(87);
        return 0;
    }
    lpBuffer->BaseAddress = (void *)lpAddress;
    lpBuffer->AllocationBase = (void *)lpAddress;
    lpBuffer->AllocationProtect = 0x04;
    lpBuffer->RegionSize = 4096;
    lpBuffer->State = 0x1000;
    lpBuffer->Protect = 0x04;
    lpBuffer->Type = 0x20000;
    return sizeof(MEMORY_BASIC_INFORMATION_WG);
}

void WG_API ExitProcess(UINT uExitCode){
    exit((int)uExitCode);
}
