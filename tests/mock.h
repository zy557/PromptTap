/* Compile only the test copy with this header. Do not open the user's clipboard. */
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#define _WIN32_WINNT 0x0a00
#include <windows.h>
#include <shlobj.h>
static HANDLE capture(UINT type,HANDLE mem) {
    if(type!=CF_UNICODETEXT) return NULL;
    LPWSTR txt=GlobalLock(mem);
    if(!txt) return NULL;
    DWORD written=0;
    HANDLE f=CreateFileW(L"clip.bin",GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);
    BOOL ok=WriteFile(f,txt,lstrlenW(txt)*2,&written,NULL);
    CloseHandle(f); GlobalUnlock(mem);
    if(!ok) return NULL;
    GlobalFree(mem);
    return (HANDLE)1;
}
static HRESULT isolatedFolder(LPWSTR dest) {
    return GetCurrentDirectoryW(MAX_PATH,dest)?S_OK:E_FAIL;
}
#define OpenClipboard(a) TRUE
#define EmptyClipboard() TRUE
#define CloseClipboard() ((void)0)
#define SetClipboardData capture
#define SHGetFolderPathW(a,b,c,d,e) isolatedFolder(e)
static HANDLE testClip(void) {
    static HGLOBAL m;
    static const WCHAR s[]=L"摘要：本文比较了三种文献检索方法。\r\n附录：{date} [[Input=原样保留]]";
    if(!m) {
        m=GlobalAlloc(GMEM_MOVEABLE,sizeof(s));
        CopyMemory(GlobalLock(m),s,sizeof(s)); GlobalUnlock(m);
    }
    return m;
}
static UINT captureInput(UINT count,INPUT *keys) {
    HANDLE f=CreateFileW(L"input.bin",GENERIC_WRITE,0,NULL,CREATE_ALWAYS,0,NULL);
    DWORD n;
    for(UINT i=0;i<count;i++) WriteFile(f,&keys[i].ki.wVk,2,&n,NULL);
    CloseHandle(f); return count;
}
#define GetClipboardData(t) testClip()
#define SendInput(n,p,sz) captureInput(n,p)
