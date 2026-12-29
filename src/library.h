/* Each UTF-8 text file is a complete prompt. Its last write time is its rank. */
#define DIR L"prompts\\"
#define BIN L"trash\\"
#define MAXCHARS 1000000
#define FILELIMIT (MAXCHARS+140)
static int total, shown, skipped;
static HANDLE changes;
static HWND win;

static void error(LPCWSTR msg) {
    MessageBoxW(win, msg, L"PromptTap", MB_OK | MB_ICONWARNING);
}
static void *alloc(SIZE_T bytes) {
    void *v = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, bytes);
    if (!v) {
        error(TR(L"内存不足，请关闭其他应用后重试。",L"Close other applications to free memory and try again."));
        ExitProcess(1);
    }
    return v;
}
static void release(void *p) { if (p) HeapFree(GetProcessHeap(), 0, p); }
static LPWSTR contents(HWND control) {
    int n = GetWindowTextLengthW(control) + 1;
    LPWSTR s = alloc(n * sizeof(WCHAR));
    GetWindowTextW(control, s, n);
    return s;
}
static LPCWSTR skipSpace(LPCWSTR s) {
    while (*s && (*s <= 32 || *s == 0x3000)) ++s;
    return s;
}
static LPWSTR loadFile(LPCWSTR path) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_DELETE,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER size;
    LPWSTR out = NULL;
    if (GetFileSizeEx(f,&size) && size.QuadPart > 0 && size.QuadPart <= FILELIMIT * 3 + 3) {
        DWORD n = size.LowPart, got = 0;
        BYTE *b = alloc(n + 3);
        if (ReadFile(f,b,n,&got,NULL) && got == n) {
            int bom = b[0]==0xef && b[1]==0xbb && b[2]==0xbf ? 3 : 0;
            LPSTR p = (LPSTR)b + bom;
            int m = MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,p,n-bom,NULL,0);
            if (m && m <= FILELIMIT) {
                LPWSTR u = alloc((m+1)*2);
                MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,p,n-bom,u,m);
                int k = m;
                for (int i=0;i<m;i++) {
                    if (!u[i]) { k = 0; break; }
                    if ((u[i]=='\n' && (!i || u[i-1]!='\r')) ||
                        (u[i]=='\r' && u[i+1]!='\n')) k++;
                }
                if (k && k <= FILELIMIT && *skipSpace(u)) {
                    out = alloc((k+1)*2);
                    int j=0;
                    for (int i=0;i<m;i++) {
                        if (u[i]=='\n' && (!i || u[i-1]!='\r')) out[j++]='\r';
                        out[j++] = u[i];
                        if (u[i]=='\r' && u[i+1]!='\n') out[j++]='\n';
                    }
                }
                release(u);
            }
        }
        release(b);
    }
    CloseHandle(f);
    return out;
}
#include "entry.h"
static Entry **items, **hits, *current;
static int __cdecl newestFirst(const void *a, const void *b) {
    Entry *x=*(Entry *const*)a, *y=*(Entry *const*)b;
    if(x->meta.pin!=y->meta.pin) return y->meta.pin-x->meta.pin;
    int ord=CompareFileTime(&y->time,&x->time);
    return ord ? ord : lstrcmpW(x->file,y->file);
}
static void clearData(void) {
    for(int i=0;i<total;i++) {
        release(items[i]->raw);
        release(items[i]);
    }
    release(items); release(hits);
    items=hits=NULL; current=NULL;
    total=shown=skipped=0;
    if(changes && changes!=INVALID_HANDLE_VALUE) FindCloseChangeNotification(changes);
    changes=NULL;
}
static void scan(void) {
    clearData();
    CreateDirectoryW(L"prompts", NULL);
    changes=FindFirstChangeNotificationW(L"prompts", FALSE,
        FILE_NOTIFY_CHANGE_FILE_NAME|FILE_NOTIFY_CHANGE_LAST_WRITE|FILE_NOTIFY_CHANGE_SIZE);
    WIN32_FIND_DATAW d;
    HANDLE h=FindFirstFileW(DIR L"*.txt",&d);
    if(h==INVALID_HANDLE_VALUE) { if(GetLastError()!=ERROR_FILE_NOT_FOUND) ++skipped; return; }
    int cap=0;
    do {
        if (d.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        int len=lstrlenW(d.cFileName);
        if(len<4 || lstrcmpiW(d.cFileName+len-4,L".txt")) continue;
        if(len>MAX_PATH-10) { skipped++; continue; }
        Entry *e=alloc(sizeof(Entry));
        lstrcpyW(e->file,DIR); lstrcatW(e->file,d.cFileName);
        e->time=d.ftLastWriteTime;
        e->raw=loadFile(e->file);
        if(!e->raw) { release(e); skipped++; continue; }
        describe(e);
        if(lstrlenW(e->body)>MAXCHARS) { release(e->raw); release(e); skipped++; continue; }
        uncache(e);
        if(total==cap) {
            cap=cap?cap*2:32;
            Entry **v=alloc(cap*sizeof(*v));
            if(items) CopyMemory(v,items,total*sizeof(*v));
            release(items); items=v;
        }
        items[total++]=e;
    } while (FindNextFileW(h,&d));
    FindClose(h);
    if(total) {
        qsort(items,total,sizeof(*items),newestFirst);
        hits=alloc(total*sizeof(*hits));
    }
}
static BOOL existingUnchanged(void) {
    LPWSTR latest=loadFile(current->file);
    BOOL same=latest && current->raw && CompareStringOrdinal(latest,-1,current->raw,-1,FALSE)==CSTR_EQUAL;
    release(latest);
    return same;
}
static void makeName(LPWSTR name, LPCWSTR prefix, LPCWSTR ext) {
    SYSTEMTIME t; GetLocalTime(&t);
    wsprintfW(name,L"%s%04d%02d%02d-%02d%02d%02d-%03d-%x%s",prefix,t.wYear,t.wMonth,
        t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,GetCurrentProcessId(),ext);
}
static BOOL writeEntry(LPCWSTR body, LPWSTR path, BOOL replace) {
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,body,-1,NULL,0,NULL,NULL)-1;
    if(n<=0 || !*skipSpace(body)) { error(TR(L"请先输入提示词。",L"Enter a prompt first.")); return FALSE; }
    CreateDirectoryW(L"prompts",NULL);
    WCHAR tmp[MAX_PATH];
    makeName(tmp,DIR L".writing-",L".tmp");
    if(!replace) makeName(path,DIR,L".txt");
    HANDLE f=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f!=INVALID_HANDLE_VALUE) {
        char *b=alloc(n+1);
        WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,body,-1,b,n+1,NULL,NULL);
        DWORD done;
        BOOL ok=WriteFile(f,b,n,&done,NULL) && done==(DWORD)n && FlushFileBuffers(f);
        release(b); CloseHandle(f);
        if(ok && replace && !existingUnchanged()) {
            DeleteFileW(tmp);
            error(TR(L"原文件刚刚发生变化。请再按一次保存，将内容另存为新条目。",L"The original file changed. Save again to create a new entry."));
            return FALSE;
        }
        if(ok && MoveFileExW(tmp,path,MOVEFILE_WRITE_THROUGH|(replace?MOVEFILE_REPLACE_EXISTING:0))) return TRUE;
        DeleteFileW(tmp);
    }
    error(TR(L"未能保存。请检查词库是否可写、文件是否被占用，或稍后重试。",L"Could not save. Check the folder permissions and try again."));
    return FALSE;
}
static BOOL touch(Entry *e) {
    HANDLE f=CreateFileW(e->file,FILE_WRITE_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                          NULL,OPEN_EXISTING,0,NULL);
    if(f==INVALID_HANDLE_VALUE) return FALSE;
    FILETIME t; GetSystemTimeAsFileTime(&t);
    BOOL ok=SetFileTime(f,NULL,NULL,&t);
    CloseHandle(f);
    return ok;
}
static BOOL discardEntry(void) {
    if(!existingUnchanged()) { error(TR(L"原文件已改变或已移走。请刷新词库后重试。",L"The file changed or moved. Refresh the library and try again.")); return FALSE; }
    CreateDirectoryW(L"trash",NULL);
    WCHAR dst[MAX_PATH]; makeName(dst,BIN,L".txt");
    if(MoveFileW(current->file,dst)) return TRUE;
    error(TR(L"移入回收站失败，请检查文件权限。",L"Could not move the file to Trash. Check file permissions."));
    return FALSE;
}
