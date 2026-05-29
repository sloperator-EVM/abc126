#include "../lib.h"

bool GetCursorPos(POINT *point){
    if (!is_initilized) MAIN_INIT();
    sleep(1);
    wl_display_dispatch(display);
    wl_display_dispatch(display);
    wl_display_dispatch(display);
    
    (*point).x = cursor_x;
    (*point).y = cursor_y;
    return 1;
}
