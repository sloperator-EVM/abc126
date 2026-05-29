#include <stdio.h>
#include "getAbsPos.h"
#include <pthread.h>
#include <time.h>
#include <unistd.h>
#include "absMove.h"
#include "keyboard.h"
#include "getKeyState.h"

bool is_initilized = false;
pthread_t cursor_pos_thread;
PBYTE current_keybd_state[256];
PBYTE current_pressed_buttons[256];


void *update_cursor_pos(void *arg){
  while (true){
        wl_display_dispatch(display);
  }
}

void MAIN_INIT(){
    //printf("Inniting \n");
    is_initilized = true;
    init_tablet();
    init_virtual_mouse();
    initilize_keyboard();
    init_libinput();
    init_layer_shell();
    wl_display_dispatch(display);
    pthread_t check_buttons_thread;
    //pthread_t cursor_pos_thread;
    //pthread_create(&cursor_pos_thread, NULL, update_cursor_pos, NULL); 
    pthread_create(&check_buttons_thread, NULL, check_buttons, NULL);
    
}
void MAIN_DESTROY(){
    printf("des");
    destroy_tablet();
    destroy_layer_shell();
    destroy_virtual_mouse();
    destroy_keyboard();
    destroy_libinput();
}

void SetCursorPos(int x, int y) {
    if (!is_initilized) MAIN_INIT();
    if (tablet.fd < 0) {
        perror("Tablet is not is_initilized \n");
        return;
    }
    send_absolute(x, y); 
}


























const char* GetKeyNameFromScanCode(UINT scanCode) {
    static struct {
        UINT scanCode;
        const char* name;
    } keyTable[] = {
        {0x01, "Escape"}, {0x0E, "Backspace"}, {0x0F, "Tab"},
        {0x1C, "Return"}, {0x1D, "Control"}, {0x2A, "Shift"},
        {0x36, "Shift"}, {0x38, "Alt"}, {0x39, "Space"},
        {0x3A, "Caps Lock"}, {0x45, "NumLock"}, {0x46, "Scroll Lock"},
        
        {0x3B, "F1"}, {0x3C, "F2"}, {0x3D, "F3"}, {0x3E, "F4"},
        {0x3F, "F5"}, {0x40, "F6"}, {0x41, "F7"}, {0x42, "F8"},
        {0x43, "F9"}, {0x44, "F10"}, {0x45, "F11"}, {0x46, "F12"},
        
        {0x47, "Home"}, {0x48, "Up"}, {0x49, "Page Up"},
        {0x4B, "Left"}, {0x4D, "Right"}, {0x4F, "End"},
        {0x50, "Down"}, {0x51, "Page Down"}, {0x52, "Insert"},
        {0x53, "Delete"}, {0x54, "Print Screen"}, {0x55, "Pause"},
        
        {0x02, "1"}, {0x03, "2"}, {0x04, "3"}, {0x05, "4"},
        {0x06, "5"}, {0x07, "6"}, {0x08, "7"}, {0x09, "8"},
        {0x0A, "9"}, {0x0B, "0"},
        
        {0x10, "Q"}, {0x11, "W"}, {0x12, "E"}, {0x13, "R"},
        {0x14, "T"}, {0x15, "Y"}, {0x16, "U"}, {0x17, "I"},
        {0x18, "O"}, {0x19, "P"}, {0x1E, "A"}, {0x1F, "S"},
        {0x20, "D"}, {0x21, "F"}, {0x22, "G"}, {0x23, "H"},
        {0x24, "J"}, {0x25, "K"}, {0x26, "L"}, {0x2C, "Z"},
        {0x2D, "X"}, {0x2E, "C"}, {0x2F, "V"}, {0x30, "B"},
        {0x31, "N"}, {0x32, "M"},
        
        {0x0C, "-"}, {0x0D, "="}, {0x1A, "["}, {0x1B, "]"},
        {0x27, ";"}, {0x28, "'"}, {0x29, "`"}, {0x2B, "\\"},
        {0x33, ","}, {0x34, "."}, {0x35, "/"}
    };
    
    for (int i = 0; i < sizeof(keyTable) / sizeof(keyTable[0]); i++) {
        if (keyTable[i].scanCode == scanCode) {
            return keyTable[i].name;
        }
    }
    
    return "UNKNOWN";
}

int GetKeyNameTextA(LONG lParam, LPSTR lpString, int cchSize){
    UINT scanCode = (lParam >> 16) & 0xFF;
    strncpy(lpString, GetKeyNameFromScanCode(scanCode), cchSize - 1);
    return 0;
}
