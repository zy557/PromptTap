/* Isolate keyboard modifiers, pasted data and the target application. */
#include "target.h"
static SHORT mockKeyState(int key) {
    LPCWSTR file=key==VK_SHIFT?L"shift.tmp":key==VK_CONTROL?L"control.tmp":L"alt.tmp";
    return GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES?0:(SHORT)0x8000;
}
#define GetKeyState mockKeyState
