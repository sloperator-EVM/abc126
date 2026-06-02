#define _POSIX_C_SOURCE 200809L

#include "input_backend.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define WINRUN_INPUT_MOUSE 0U
#define WINRUN_INPUT_KEYBOARD 1U
#define WINRUN_MOUSEEVENTF_MOVE 0x0001U
#define WINRUN_MOUSEEVENTF_LEFTDOWN 0x0002U
#define WINRUN_MOUSEEVENTF_LEFTUP 0x0004U
#define WINRUN_MOUSEEVENTF_RIGHTDOWN 0x0008U
#define WINRUN_MOUSEEVENTF_RIGHTUP 0x0010U
#define WINRUN_MOUSEEVENTF_MIDDLEDOWN 0x0020U
#define WINRUN_MOUSEEVENTF_MIDDLEUP 0x0040U
#define WINRUN_MOUSEEVENTF_WHEEL 0x0800U
#define WINRUN_MOUSEEVENTF_HWHEEL 0x1000U
#define WINRUN_MOUSEEVENTF_ABSOLUTE 0x8000U
#define WINRUN_KEYEVENTF_EXTENDEDKEY 0x0001U
#define WINRUN_KEYEVENTF_KEYUP 0x0002U
#define WINRUN_KEYEVENTF_UNICODE 0x0004U
#define WINRUN_KEYEVENTF_SCANCODE 0x0008U

static int g_mouse_fd = -1;
static int g_keyboard_fd = -1;
static winrun_point g_cursor_pos;
static winrun_byte g_keyboard_state[256];
static bool g_hyprctl_available = false;
static bool g_hyprctl_checked = false;

static void emit_event(int fd, int type, int code, int value) {
    if (fd < 0) return;
    struct input_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.type = (uint16_t)type;
    ev.code = (uint16_t)code;
    ev.value = value;
    (void)write(fd, &ev, sizeof(ev));
}

static void emit_syn(int fd) {
    emit_event(fd, EV_SYN, SYN_REPORT, 0);
}

static void settle_device(void) {
    struct timespec req = { .tv_sec = 0, .tv_nsec = 10000000L };
    while (nanosleep(&req, &req) != 0 && errno == EINTR) {
    }
}

static int init_mouse(void) {
    if (g_mouse_fd >= 0) return 0;
    g_mouse_fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (g_mouse_fd < 0) return -1;

    ioctl(g_mouse_fd, UI_SET_EVBIT, EV_KEY);
    ioctl(g_mouse_fd, UI_SET_KEYBIT, BTN_LEFT);
    ioctl(g_mouse_fd, UI_SET_KEYBIT, BTN_RIGHT);
    ioctl(g_mouse_fd, UI_SET_KEYBIT, BTN_MIDDLE);
    ioctl(g_mouse_fd, UI_SET_EVBIT, EV_REL);
    ioctl(g_mouse_fd, UI_SET_RELBIT, REL_X);
    ioctl(g_mouse_fd, UI_SET_RELBIT, REL_Y);
    ioctl(g_mouse_fd, UI_SET_RELBIT, REL_WHEEL);
    ioctl(g_mouse_fd, UI_SET_RELBIT, REL_HWHEEL);

    struct uinput_setup setup;
    memset(&setup, 0, sizeof(setup));
    setup.id.bustype = BUS_USB;
    setup.id.vendor = 0x1234;
    setup.id.product = 0x5678;
    snprintf(setup.name, sizeof(setup.name), "winrun virtual mouse");
    if (ioctl(g_mouse_fd, UI_DEV_SETUP, &setup) < 0 || ioctl(g_mouse_fd, UI_DEV_CREATE) < 0) {
        close(g_mouse_fd);
        g_mouse_fd = -1;
        return -1;
    }
    settle_device();
    return 0;
}

static int init_keyboard(void) {
    if (g_keyboard_fd >= 0) return 0;
    g_keyboard_fd = open("/dev/uinput", O_WRONLY | O_NONBLOCK | O_CLOEXEC);
    if (g_keyboard_fd < 0) return -1;

    ioctl(g_keyboard_fd, UI_SET_EVBIT, EV_KEY);
    for (int key = 1; key < KEY_MAX; ++key) ioctl(g_keyboard_fd, UI_SET_KEYBIT, key);

    struct uinput_setup setup;
    memset(&setup, 0, sizeof(setup));
    setup.id.bustype = BUS_USB;
    setup.id.vendor = 0x1234;
    setup.id.product = 0x5679;
    snprintf(setup.name, sizeof(setup.name), "winrun virtual keyboard");
    if (ioctl(g_keyboard_fd, UI_DEV_SETUP, &setup) < 0 || ioctl(g_keyboard_fd, UI_DEV_CREATE) < 0) {
        close(g_keyboard_fd);
        g_keyboard_fd = -1;
        return -1;
    }
    settle_device();
    return 0;
}

static int command_exists(const char *cmd) {
    char path[256];
    snprintf(path, sizeof(path), "command -v %s >/dev/null 2>&1", cmd);
    return system(path) == 0;
}

static bool hyprctl_available(void) {
    if (!g_hyprctl_checked) {
        const char *desktop = getenv("XDG_CURRENT_DESKTOP");
        const char *hypr_sig = getenv("HYPRLAND_INSTANCE_SIGNATURE");
        g_hyprctl_available = ((desktop && strstr(desktop, "Hyprland")) || hypr_sig) && command_exists("hyprctl");
        g_hyprctl_checked = true;
    }
    return g_hyprctl_available;
}

static int hyprctl_cursor_pos(winrun_point *point) {
    FILE *pipe = popen("hyprctl cursorpos 2>/dev/null", "r");
    if (!pipe) return 0;
    int x = 0, y = 0;
    int ok = fscanf(pipe, "%d, %d", &x, &y) == 2;
    pclose(pipe);
    if (ok) {
        point->x = x;
        point->y = y;
        g_cursor_pos = *point;
    }
    return ok;
}

static int hyprctl_move_cursor(int x, int y) {
    char cmd[128];
    snprintf(cmd, sizeof(cmd), "hyprctl -q dispatch movecursor %d %d >/dev/null 2>&1", x, y);
    return system(cmd) == 0;
}

int winrun_input_get_cursor_pos(winrun_point *point) {
    if (!point) return 0;
    if (hyprctl_available() && hyprctl_cursor_pos(point)) return 1;
    *point = g_cursor_pos;
    return 1;
}

int winrun_input_set_cursor_pos(int x, int y) {
    g_cursor_pos.x = x;
    g_cursor_pos.y = y;
    if (hyprctl_available() && hyprctl_move_cursor(x, y)) return 1;
    return 1;
}

static int vk_to_linux_key(unsigned vk) {
    if (vk >= 'A' && vk <= 'Z') {
        static const int letters[] = {
            KEY_A, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I, KEY_J, KEY_K, KEY_L, KEY_M,
            KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R, KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z,
        };
        return letters[vk - 'A'];
    }
    if (vk >= '0' && vk <= '9') {
        static const int nums[] = { KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9 };
        return nums[vk - '0'];
    }
    switch (vk) {
        case 0x01: return BTN_LEFT; case 0x02: return BTN_RIGHT; case 0x04: return BTN_MIDDLE;
        case 0x08: return KEY_BACKSPACE; case 0x09: return KEY_TAB; case 0x0D: return KEY_ENTER;
        case 0x10: return KEY_LEFTSHIFT; case 0x11: return KEY_LEFTCTRL; case 0x12: return KEY_LEFTALT;
        case 0x1B: return KEY_ESC; case 0x20: return KEY_SPACE; case 0x21: return KEY_PAGEUP;
        case 0x22: return KEY_PAGEDOWN; case 0x23: return KEY_END; case 0x24: return KEY_HOME;
        case 0x25: return KEY_LEFT; case 0x26: return KEY_UP; case 0x27: return KEY_RIGHT; case 0x28: return KEY_DOWN;
        case 0x2D: return KEY_INSERT; case 0x2E: return KEY_DELETE;
        case 0xBA: return KEY_SEMICOLON; case 0xBB: return KEY_EQUAL; case 0xBC: return KEY_COMMA;
        case 0xBD: return KEY_MINUS; case 0xBE: return KEY_DOT; case 0xBF: return KEY_SLASH;
        case 0xC0: return KEY_GRAVE; case 0xDB: return KEY_LEFTBRACE; case 0xDC: return KEY_BACKSLASH;
        case 0xDD: return KEY_RIGHTBRACE; case 0xDE: return KEY_APOSTROPHE;
        default: break;
    }
    if (vk >= 0x70 && vk <= 0x7B) return KEY_F1 + (int)(vk - 0x70);
    return KEY_RESERVED;
}

static int scancode_to_linux_key(unsigned scan) {
    static const int map[128] = {
        [0x01]=KEY_ESC,[0x02]=KEY_1,[0x03]=KEY_2,[0x04]=KEY_3,[0x05]=KEY_4,[0x06]=KEY_5,[0x07]=KEY_6,[0x08]=KEY_7,[0x09]=KEY_8,[0x0A]=KEY_9,[0x0B]=KEY_0,
        [0x0C]=KEY_MINUS,[0x0D]=KEY_EQUAL,[0x0E]=KEY_BACKSPACE,[0x0F]=KEY_TAB,[0x10]=KEY_Q,[0x11]=KEY_W,[0x12]=KEY_E,[0x13]=KEY_R,[0x14]=KEY_T,[0x15]=KEY_Y,[0x16]=KEY_U,[0x17]=KEY_I,[0x18]=KEY_O,[0x19]=KEY_P,[0x1A]=KEY_LEFTBRACE,[0x1B]=KEY_RIGHTBRACE,[0x1C]=KEY_ENTER,[0x1D]=KEY_LEFTCTRL,
        [0x1E]=KEY_A,[0x1F]=KEY_S,[0x20]=KEY_D,[0x21]=KEY_F,[0x22]=KEY_G,[0x23]=KEY_H,[0x24]=KEY_J,[0x25]=KEY_K,[0x26]=KEY_L,[0x27]=KEY_SEMICOLON,[0x28]=KEY_APOSTROPHE,[0x29]=KEY_GRAVE,[0x2A]=KEY_LEFTSHIFT,[0x2B]=KEY_BACKSLASH,[0x2C]=KEY_Z,[0x2D]=KEY_X,[0x2E]=KEY_C,[0x2F]=KEY_V,[0x30]=KEY_B,[0x31]=KEY_N,[0x32]=KEY_M,[0x33]=KEY_COMMA,[0x34]=KEY_DOT,[0x35]=KEY_SLASH,[0x36]=KEY_RIGHTSHIFT,[0x38]=KEY_LEFTALT,[0x39]=KEY_SPACE,
        [0x3B]=KEY_F1,[0x3C]=KEY_F2,[0x3D]=KEY_F3,[0x3E]=KEY_F4,[0x3F]=KEY_F5,[0x40]=KEY_F6,[0x41]=KEY_F7,[0x42]=KEY_F8,[0x43]=KEY_F9,[0x44]=KEY_F10,[0x57]=KEY_F11,[0x58]=KEY_F12,
    };
    return scan < 128 ? map[scan] : KEY_RESERVED;
}

int16_t winrun_input_get_key_state(int vk) {
    if (vk < 0 || vk > 255) return 0;
    return g_keyboard_state[vk] ? (int16_t)0x8000 : 0;
}

int winrun_input_get_keyboard_state(winrun_byte *state) {
    if (!state) return 0;
    memcpy(state, g_keyboard_state, 256);
    return 1;
}

int winrun_input_set_keyboard_state(const winrun_byte *state) {
    if (!state) return 0;
    memcpy(g_keyboard_state, state, 256);
    return 1;
}

static bool unicode_to_linux_key(unsigned codepoint, int *key, bool *needs_shift) {
    *needs_shift = false;
    if (codepoint >= 'a' && codepoint <= 'z') {
        static const int letters[] = {
            KEY_A, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I, KEY_J, KEY_K, KEY_L, KEY_M,
            KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R, KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z,
        };
        *key = letters[codepoint - 'a'];
        return true;
    }
    if (codepoint >= 'A' && codepoint <= 'Z') {
        static const int letters[] = {
            KEY_A, KEY_B, KEY_C, KEY_D, KEY_E, KEY_F, KEY_G, KEY_H, KEY_I, KEY_J, KEY_K, KEY_L, KEY_M,
            KEY_N, KEY_O, KEY_P, KEY_Q, KEY_R, KEY_S, KEY_T, KEY_U, KEY_V, KEY_W, KEY_X, KEY_Y, KEY_Z,
        };
        *key = letters[codepoint - 'A'];
        *needs_shift = true;
        return true;
    }
    if (codepoint >= '0' && codepoint <= '9') {
        static const int nums[] = { KEY_0, KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9 };
        *key = nums[codepoint - '0'];
        return true;
    }
    switch (codepoint) {
        case ' ': *key = KEY_SPACE; return true;
        case '\t': *key = KEY_TAB; return true;
        case '\r':
        case '\n': *key = KEY_ENTER; return true;
        case '-': *key = KEY_MINUS; return true;
        case '_': *key = KEY_MINUS; *needs_shift = true; return true;
        case '=': *key = KEY_EQUAL; return true;
        case '+': *key = KEY_EQUAL; *needs_shift = true; return true;
        case '[': *key = KEY_LEFTBRACE; return true;
        case '{': *key = KEY_LEFTBRACE; *needs_shift = true; return true;
        case ']': *key = KEY_RIGHTBRACE; return true;
        case '}': *key = KEY_RIGHTBRACE; *needs_shift = true; return true;
        case '\\': *key = KEY_BACKSLASH; return true;
        case '|': *key = KEY_BACKSLASH; *needs_shift = true; return true;
        case ';': *key = KEY_SEMICOLON; return true;
        case ':': *key = KEY_SEMICOLON; *needs_shift = true; return true;
        case '\'': *key = KEY_APOSTROPHE; return true;
        case '"': *key = KEY_APOSTROPHE; *needs_shift = true; return true;
        case '`': *key = KEY_GRAVE; return true;
        case '~': *key = KEY_GRAVE; *needs_shift = true; return true;
        case ',': *key = KEY_COMMA; return true;
        case '<': *key = KEY_COMMA; *needs_shift = true; return true;
        case '.': *key = KEY_DOT; return true;
        case '>': *key = KEY_DOT; *needs_shift = true; return true;
        case '/': *key = KEY_SLASH; return true;
        case '?': *key = KEY_SLASH; *needs_shift = true; return true;
        case '!': *key = KEY_1; *needs_shift = true; return true;
        case '@': *key = KEY_2; *needs_shift = true; return true;
        case '#': *key = KEY_3; *needs_shift = true; return true;
        case '$': *key = KEY_4; *needs_shift = true; return true;
        case '%': *key = KEY_5; *needs_shift = true; return true;
        case '^': *key = KEY_6; *needs_shift = true; return true;
        case '&': *key = KEY_7; *needs_shift = true; return true;
        case '*': *key = KEY_8; *needs_shift = true; return true;
        case '(': *key = KEY_9; *needs_shift = true; return true;
        case ')': *key = KEY_0; *needs_shift = true; return true;
        default: return false;
    }
}

static void emit_keycode(int key, int pressed) {
    emit_event(g_keyboard_fd, EV_KEY, key, pressed);
    emit_syn(g_keyboard_fd);
}

static bool send_unicode_key(const winrun_keyboard_input *ki) {
    int key = KEY_RESERVED;
    bool needs_shift = false;
    if (!unicode_to_linux_key(ki->wScan, &key, &needs_shift)) return false;
    if (init_keyboard() != 0) return false;

    int pressed = (ki->dwFlags & WINRUN_KEYEVENTF_KEYUP) ? 0 : 1;
    if (pressed) {
        if (needs_shift) emit_keycode(KEY_LEFTSHIFT, 1);
        emit_keycode(key, 1);
    } else {
        emit_keycode(key, 0);
        if (needs_shift) emit_keycode(KEY_LEFTSHIFT, 0);
    }
    return true;
}

static bool send_key(const winrun_keyboard_input *ki) {
    if (ki->dwFlags & WINRUN_KEYEVENTF_UNICODE) {
        return send_unicode_key(ki);
    }

    unsigned vk = ki->wVk;
    int key = (ki->dwFlags & WINRUN_KEYEVENTF_SCANCODE) ? scancode_to_linux_key(ki->wScan) : vk_to_linux_key(vk);
    if (key <= KEY_RESERVED) return false;
    int pressed = (ki->dwFlags & WINRUN_KEYEVENTF_KEYUP) ? 0 : 1;
    if (init_keyboard() != 0) return false;
    emit_keycode(key, pressed);
    if (vk <= 255) g_keyboard_state[vk] = pressed ? 0x80 : 0x00;
    return true;
}

static bool send_mouse_button(int button, int pressed) {
    if (init_mouse() != 0) return false;
    emit_event(g_mouse_fd, EV_KEY, button, pressed);
    emit_syn(g_mouse_fd);
    return true;
}

static bool send_mouse(const winrun_mouse_input *mi) {
    bool ok = true;
    if ((mi->dwFlags & WINRUN_MOUSEEVENTF_MOVE) && (mi->dwFlags & WINRUN_MOUSEEVENTF_ABSOLUTE)) {
        winrun_input_set_cursor_pos((int)mi->dx, (int)mi->dy);
    } else if (mi->dwFlags & WINRUN_MOUSEEVENTF_MOVE) {
        if (init_mouse() == 0) {
            emit_event(g_mouse_fd, EV_REL, REL_X, (int)mi->dx);
            emit_event(g_mouse_fd, EV_REL, REL_Y, (int)mi->dy);
            emit_syn(g_mouse_fd);
        } else {
            ok = false;
        }
        g_cursor_pos.x += mi->dx;
        g_cursor_pos.y += mi->dy;
    }
    if (mi->dwFlags & WINRUN_MOUSEEVENTF_LEFTDOWN) ok = send_mouse_button(BTN_LEFT, 1) && ok;
    if (mi->dwFlags & WINRUN_MOUSEEVENTF_LEFTUP) ok = send_mouse_button(BTN_LEFT, 0) && ok;
    if (mi->dwFlags & WINRUN_MOUSEEVENTF_RIGHTDOWN) ok = send_mouse_button(BTN_RIGHT, 1) && ok;
    if (mi->dwFlags & WINRUN_MOUSEEVENTF_RIGHTUP) ok = send_mouse_button(BTN_RIGHT, 0) && ok;
    if (mi->dwFlags & WINRUN_MOUSEEVENTF_MIDDLEDOWN) ok = send_mouse_button(BTN_MIDDLE, 1) && ok;
    if (mi->dwFlags & WINRUN_MOUSEEVENTF_MIDDLEUP) ok = send_mouse_button(BTN_MIDDLE, 0) && ok;
    if ((mi->dwFlags & WINRUN_MOUSEEVENTF_WHEEL) && init_mouse() == 0) {
        emit_event(g_mouse_fd, EV_REL, REL_WHEEL, (int)((int32_t)mi->mouseData / 120));
        emit_syn(g_mouse_fd);
    } else if (mi->dwFlags & WINRUN_MOUSEEVENTF_WHEEL) {
        ok = false;
    }
    if ((mi->dwFlags & WINRUN_MOUSEEVENTF_HWHEEL) && init_mouse() == 0) {
        emit_event(g_mouse_fd, EV_REL, REL_HWHEEL, (int)((int32_t)mi->mouseData / 120));
        emit_syn(g_mouse_fd);
    } else if (mi->dwFlags & WINRUN_MOUSEEVENTF_HWHEEL) {
        ok = false;
    }
    return ok;
}

winrun_uint winrun_input_send(winrun_uint count, const winrun_input *inputs, int input_size) {
    if (!inputs && count != 0) return 0;
    if (input_size != 0 && input_size < (int)sizeof(winrun_input)) return 0;
    winrun_uint sent = 0;
    for (winrun_uint i = 0; i < count; ++i) {
        if (inputs[i].type == WINRUN_INPUT_MOUSE) {
            if (send_mouse(&inputs[i].mi)) ++sent;
        } else if (inputs[i].type == WINRUN_INPUT_KEYBOARD) {
            if (send_key(&inputs[i].ki)) ++sent;
        }
    }
    return sent;
}

void winrun_input_keybd_event(winrun_byte vk, winrun_byte scan, winrun_dword flags, winrun_ulong_ptr extra_info) {
    (void)extra_info;
    winrun_keyboard_input ki = { .wVk = vk, .wScan = scan, .dwFlags = flags };
    (void)send_key(&ki);
}

void winrun_input_mouse_event(winrun_dword flags, winrun_dword dx, winrun_dword dy, winrun_dword data, winrun_ulong_ptr extra_info) {
    (void)extra_info;
    winrun_mouse_input mi = { .dx = (winrun_long)dx, .dy = (winrun_long)dy, .mouseData = data, .dwFlags = flags };
    (void)send_mouse(&mi);
}

winrun_uint winrun_input_map_virtual_key(winrun_uint code, winrun_uint map_type) {
    if (map_type == 0) return (winrun_uint)vk_to_linux_key(code);
    if (map_type == 1) return code;
    return code;
}

int winrun_input_get_key_name_text(winrun_long lparam, char *string, int size) {
    if (!string || size <= 0) return 0;
    unsigned scan = ((unsigned)lparam >> 16) & 0xffU;
    const char *name = "UNKNOWN";
    int key = scancode_to_linux_key(scan);
    static const struct { int key; const char *name; } key_names[] = {
        { KEY_A, "A" }, { KEY_B, "B" }, { KEY_C, "C" }, { KEY_D, "D" }, { KEY_E, "E" }, { KEY_F, "F" },
        { KEY_G, "G" }, { KEY_H, "H" }, { KEY_I, "I" }, { KEY_J, "J" }, { KEY_K, "K" }, { KEY_L, "L" },
        { KEY_M, "M" }, { KEY_N, "N" }, { KEY_O, "O" }, { KEY_P, "P" }, { KEY_Q, "Q" }, { KEY_R, "R" },
        { KEY_S, "S" }, { KEY_T, "T" }, { KEY_U, "U" }, { KEY_V, "V" }, { KEY_W, "W" }, { KEY_X, "X" },
        { KEY_Y, "Y" }, { KEY_Z, "Z" },
    };
    for (size_t i = 0; i < sizeof(key_names) / sizeof(key_names[0]); ++i) {
        if (key_names[i].key == key) {
            name = key_names[i].name;
            break;
        }
    }
    if (key >= KEY_1 && key <= KEY_9) {
        static char num[2];
        num[0] = (char)('1' + (key - KEY_1)); num[1] = '\0'; name = num;
    } else if (key == KEY_0) name = "0";
    else if (key == KEY_SPACE) name = "Space";
    else if (key == KEY_ENTER) name = "Enter";
    else if (key == KEY_ESC) name = "Escape";
    else if (key == KEY_TAB) name = "Tab";
    snprintf(string, (size_t)size, "%s", name);
    return (int)strlen(string);
}
