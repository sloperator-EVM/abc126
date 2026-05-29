#ifndef WINRUN_FUNCTION_MAPVIRTUALKEYA_H
#define WINRUN_FUNCTION_MAPVIRTUALKEYA_H
#include "../lib.h"

UINT WG_API MapVirtualKeyA(UINT uCode, UINT uMapType){
    winapi_debug_log("MapVirtualKeyA", "code=%u mapType=%u", uCode, uMapType);
    switch (uMapType) {
    case MAPVK_VK_TO_VSC:
        return (UINT)winapi_to_linux_key((int)uCode);
    case MAPVK_VSC_TO_VK:
        return (UINT)linux_to_winapi_key((int)uCode);
    case MAPVK_VK_TO_CHAR:
        return uCode;
    case MAPVK_VSC_TO_VK_EX:
        switch(uCode) {
        case 0x1D: return VK_RCONTROL;
        case 0x38: return VK_RMENU;
        case 0x2A: return VK_LSHIFT;
        case 0x36: return VK_RSHIFT;
        case 0x5B: return VK_LWIN;
        case 0x5C: return VK_RWIN;
        case 0x5D: return VK_APPS;
        default: return MapVirtualKeyA(uCode, MAPVK_VSC_TO_VK);
        }
    case MAPVK_VK_TO_VSC_EX:
        return MapVirtualKeyA(uCode, MAPVK_VK_TO_VSC);
    default:
        return (UINT)-1;
    }
}
#endif
