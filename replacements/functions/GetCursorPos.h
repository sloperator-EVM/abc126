#ifndef WINRUN_FUNCTION_GETCURSORPOS_H
#define WINRUN_FUNCTION_GETCURSORPOS_H
#include "../lib.h"

BOOL WG_API GetCursorPos(POINT *point){
    winapi_debug_log("GetCursorPos", "point=%p", (void *)point);
    if (!point) {
        SetLastError(87);
        return 0;
    }
    if (!is_initilized) MAIN_INIT();
    wl_display_dispatch(display);
    (*point).x = cursor_x;
    (*point).y = cursor_y;
    winapi_debug_log("GetCursorPos", "return x=%d y=%d", point->x, point->y);
    return 1;
}
#endif
