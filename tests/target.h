/* Model a source application's window and focus. No desktop input is sent. */
#include "mock.h"
static HWND testTarget=(HWND)(INT_PTR)77312;
static HWND testForeground(void) {
    HWND h=FindWindowW(NULL,L"PromptTap");
    if(h && IsWindowVisible(h)) {
        DWORD pid; GetWindowThreadProcessId(h,&pid);
        if(pid==GetCurrentProcessId()) return h;
    }
    return testTarget;
}
static DWORD testPid(HWND h,DWORD *pid) {
    if(h!=testTarget) return GetWindowThreadProcessId(h,pid);
    if(pid) *pid=1;
    return 1;
}
static BOOL testFocus(DWORD id,GUITHREADINFO *out) {
    if(id!=1) return GetGUIThreadInfo(id,out);
    out->hwndFocus=GetFileAttributesW(L"changed.tmp")==INVALID_FILE_ATTRIBUTES?testTarget:(HWND)(INT_PTR)43215;
    return TRUE;
}
#define GetForegroundWindow() testForeground()
#define GetWindowThreadProcessId(h,p) testPid(h,p)
#define IsWindow(h) ((h)==testTarget || IsWindow(h))
#define GetGUIThreadInfo(t,g) testFocus(t,g)
#define SetForegroundWindow(h) ((void)(h))
#define GetAsyncKeyState(k) 0
#define GetClipboardSequenceNumber() 17
