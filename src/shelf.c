#define _WIN32_WINNT 0x0a00
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdlib.h>
#include "library.h"
#include "ui.h"

enum { TRAYMSG=WM_APP+21, OPENMSG, CMD_SHOW=40, CMD_RELOAD, CMD_TRASH, CMD_HELP, CMD_EXIT, CMD_SHORTCUT, CMD_KEY=50 };
static NOTIFYICONDATAW tray;
static UINT explorerRestart;
static HWND previous;
static BOOL busy;
static WCHAR className[64];

static void redraw(void) {
    InvalidateRect(win,NULL,FALSE);
}
static void refreshActions(void) {
    BOOL text=GetWindowTextLengthW(edit)>0;
    ShowWindow(child(SAVE),dirty?SW_SHOWNA:SW_HIDE);
    EnableWindow(child(SAVE),dirty && text);
    updateScroll();
    EnableWindow(child(COPYBTN),text);
    ShowWindow(child(DELETEBTN),current && !dirty?SW_SHOWNA:SW_HIDE);
    InvalidateRect(child(COPYBTN),NULL,FALSE);
    InvalidateRect(win,&(RECT){side+1,height-P(69),width,height},FALSE);
}
static void selectRow(int row) {
    current=(row>=0 && row<shown)?hits[row]:NULL;
    SendMessageW(list,LB_SETCURSEL,current?row:-1,0);
    setting=TRUE;
    SetWindowTextW(edit,current?current->body:L"");
    SendMessageW(edit,EM_SETSEL,0,0);
    SendMessageW(edit,EM_SCROLLCARET,0,0);
    setting=FALSE; dirty=FALSE; creating=!current;
    refreshActions();
}
static int findRow(LPCWSTR path) {
    if(path) for(int i=0;i<shown;i++) if(!lstrcmpW(hits[i]->file,path)) return i;
    return -1;
}
static void filter(LPCWSTR selected) {
    WCHAR s[256]; GetWindowTextW(query,s,COUNT(s));
    shown=0;
    for(int i=0;i<total;i++) {
        Entry *e=items[i];
        if(!*s || FindStringOrdinal(FIND_FROMSTART,e->body,-1,s,-1,TRUE)>=0 ||
            FindStringOrdinal(FIND_FROMSTART,e->file+8,-1,s,-1,TRUE)>=0) hits[shown++]=e;
    }
    SendMessageW(list,LB_SETCOUNT,shown,0);
    ShowWindow(list,shown?SW_SHOWNA:SW_HIDE);
    ShowWindow(child(CLEARBTN),*s?SW_SHOWNA:SW_HIDE);
    int row=findRow(selected);
    if(dirty) SendMessageW(list,LB_SETCURSEL,current?findRow(current->file):-1,0);
    else selectRow(row<0 && shown?0:row);
    if(row<0) SendMessageW(list,LB_SETTOPINDEX,0,0);
    InvalidateRect(list,NULL,TRUE);
    redraw();
}
static void resetQuery(void) {
    setting=TRUE; SetWindowTextW(query,L""); setting=FALSE;
}
static void reload(BOOL keep) {
    WCHAR path[MAX_PATH]={0};
    if(keep && current) lstrcpyW(path,current->file);
    BOOL blank=keep && creating && !current && total>0;
    scan(); filter(path);
    if(blank) selectRow(-1);
}
static void focusQuery(void) {
    SetFocus(query);
    SendMessageW(query,EM_SETSEL,0,-1);
}
static BOOL saveEditor(void) {
    if(!dirty) return current!=NULL;
    BOOL replace=current!=NULL;
    if(replace && !existingUnchanged()) {
        if(MessageBoxW(win,L"这条提示词在外部被修改或移走了。\n要保留外部改动，并将你的编辑另存为新条目吗？",
            L"检测到其他修改",MB_YESNO|MB_ICONQUESTION)!=IDYES) return FALSE;
        replace=FALSE;
    }
    WCHAR path[MAX_PATH];
    if(replace) lstrcpyW(path,current->file);
    LPWSTR s=contents(edit);
    BOOL ok=writeEntry(s,path,replace);
    release(s);
    if(!ok) return FALSE;
    dirty=FALSE; resetQuery(); scan(); filter(path);
    if(!current || lstrcmpW(current->file,path)) {
        error(L"文件已写入，但暂时无法重新读取。请打开词库检查文件，再按 F5 刷新。");
        return FALSE;
    }
    return TRUE;
}
static BOOL leaveEditor(void) {
    if(!dirty) return TRUE;
    int answer=MessageBoxW(win,L"当前提示词还没有保存。要保存更改吗？\n\n选择“否”将放弃本次编辑。",L"PromptTap",
        MB_YESNOCANCEL|MB_ICONQUESTION);
    if(answer==IDYES) return saveEditor();
    if(answer==IDNO) { dirty=FALSE; return TRUE; }
    return FALSE;
}
static void choose(int index) {
    if(index<0 || index>=shown) return;
    if(dirty) {
        WCHAR path[MAX_PATH]; lstrcpyW(path,hits[index]->file);
        if(!leaveEditor()) {
            SendMessageW(list,LB_SETCURSEL,current?findRow(current->file):-1,0); SetFocus(edit); return;
        }
        index=findRow(path);
    }
    selectRow(index);
}
static BOOL clipboard(LPCWSTR data) {
    SIZE_T n=(lstrlenW(data)+1)*sizeof(WCHAR);
    HGLOBAL mem=GlobalAlloc(GMEM_MOVEABLE,n);
    if(!mem) return FALSE;
    void *buf=GlobalLock(mem);
    if(buf) {
        CopyMemory(buf,data,n); GlobalUnlock(mem);
        for(int i=0;i<5;i++) {
            if(OpenClipboard(win)) {
                BOOL ok=EmptyClipboard() && SetClipboardData(CF_UNICODETEXT,mem)!=NULL;
                CloseClipboard();
                if(ok) return TRUE;
                break;
            }
            Sleep(15);
        }
    }
    GlobalFree(mem);
    return FALSE;
}
static void hideWindow(void) {
    if(onDemand && !leaveEditor()) return;
    KillTimer(win,1);
    if(GetForegroundWindow()==win && IsWindow(previous) && !IsIconic(previous)) SetForegroundWindow(previous);
    if(onDemand) { DestroyWindow(win); return; }
    ShowWindow(win,SW_HIDE);
    if(!dirty) {
        setting=TRUE; resetQuery(); selectRow(-1);
        SendMessageW(list,LB_SETCOUNT,0,0);
        clearData(); creating=FALSE; setting=FALSE;
    }
}
static void showWindow(void) {
    HWND from=GetForegroundWindow();
    if(from!=win) previous=from;
    if(!dirty) reload(FALSE);
    ShowWindow(win,SW_SHOWNORMAL);
    SetForegroundWindow(win);
    if(dirty || !total) SetFocus(edit); else focusQuery();
    SetTimer(win,1,550,NULL);
}
static void copyPrompt(void) {
    if(!GetWindowTextLengthW(edit)) { SetFocus(edit); return; }
    if(dirty && !saveEditor()) return;
    if(!current) return;
    if(!existingUnchanged()) {
        error(L"文件已被外部修改，已重新加载。请确认内容后再复制。");
        reload(TRUE); return;
    }
    if(!clipboard(current->body)) {
        error(L"无法访问剪贴板，请稍后重试。"); return;
    }
    if(!touch(current)) error(L"已复制，但未能更新时间。请检查文件权限。");
    hideWindow();
}
static void updateTray(BOOL create) {
    if(onDemand) return;
    wsprintfW(tray.szTip,L"PromptTap  ·  %s",keyLabel());
    Shell_NotifyIconW(create?NIM_ADD:NIM_MODIFY,&tray);
}
static BOOL registerKey(int n) {
    const UINT mods[]={MOD_CONTROL|MOD_ALT,MOD_CONTROL|MOD_ALT,MOD_CONTROL|MOD_SHIFT,MOD_ALT|MOD_SHIFT};
    const UINT vk[]={'P','K',VK_SPACE,'P'};
    if(hot==n) return TRUE;
    if(!RegisterHotKey(win,n+1,mods[n]|MOD_NOREPEAT,vk[n])) return FALSE;
    if(hot>=0) UnregisterHotKey(win,hot+1);
    hot=n;
    return TRUE;
}
static void setupHotkey(void) {
    int first=GetPrivateProfileIntW(L"keys",L"index",0,L".\\prompttap.ini");
    if(first<0 || first>=COUNT(keys)) first=0;
    for(int i=0;i<COUNT(keys);i++) if(registerKey((first+i)%COUNT(keys))) break;
    if(hot!=first) {
        WCHAR message[160];
        if(hot>=0) wsprintfW(message,L"%s 已被占用，本次使用 %s。\n可在右上角“更多”中切换快捷键。",keys[first],keys[hot]);
        else lstrcpyW(message,L"快捷键已占用，请单击通知区图标或再次运行 PromptTap。");
        error(message);
    }
}
static void openDir(LPCWSTR folder) {
    CreateDirectoryW(folder,NULL);
    WCHAR path[MAX_PATH];
    DWORD n=GetFullPathNameW(folder,COUNT(path),path,NULL);
    if(!n || n>=COUNT(path) || (INT_PTR)ShellExecuteW(win,L"open",path,NULL,NULL,SW_SHOW)<=32) error(L"无法打开文件夹。");
}
static BOOL writeShortcut(LPCWSTR dest) {
    IShellLinkW *link=NULL; IPersistFile *file=NULL;
    WCHAR exe[MAX_PATH];
    if(!GetModuleFileNameW(NULL,exe,COUNT(exe))) return FALSE;
    if(FAILED(CoInitializeEx(NULL,COINIT_APARTMENTTHREADED))) return FALSE;
    BOOL ok=SUCCEEDED(CoCreateInstance(&CLSID_ShellLink,NULL,CLSCTX_INPROC_SERVER,
        &IID_IShellLinkW,(void**)&link))
        && SUCCEEDED(IShellLinkW_SetPath(link,exe))
        && SUCCEEDED(IShellLinkW_SetArguments(link,L"--once"))
        && SUCCEEDED(IShellLinkW_SetHotkey(link,MAKEWORD('H',HOTKEYF_CONTROL|HOTKEYF_ALT)))
        && SUCCEEDED(IShellLinkW_QueryInterface(link,&IID_IPersistFile,(void**)&file))
        && SUCCEEDED(IPersistFile_Save(file,dest,TRUE));
    if(file) IPersistFile_Release(file);
    if(link) IShellLinkW_Release(link);
    CoUninitialize();
    return ok;
}
static void shortcut(void) {
    WCHAR dest[MAX_PATH];
    if(FAILED(SHGetFolderPathW(NULL,CSIDL_DESKTOPDIRECTORY,NULL,SHGFP_TYPE_CURRENT,dest)) ||
        lstrlenW(dest)>MAX_PATH-32) { error(L"无法找到桌面。"); return; }
    lstrcatW(dest,L"\\PromptTap（按需启动）.lnk");
    if(GetFileAttributesW(dest)!=INVALID_FILE_ATTRIBUTES) {
        error(L"桌面上已有同名快捷方式。请使用原快捷方式，或先将其改名。"); return;
    }
    if(!RegisterHotKey(win,20,MOD_CONTROL|MOD_ALT,'H')) {
        error(L"Ctrl + Alt + H 已被占用，请先释放此组合键。"); return;
    }
    UnregisterHotKey(win,20);
    if(!writeShortcut(dest)) { error(L"创建快捷方式失败，请检查桌面权限。"); return; }
    SHChangeNotify(SHCNE_CREATE,SHCNF_PATHW,dest,NULL);
    MessageBoxW(win,L"桌面快捷方式已创建。\n\n请按 Ctrl + Q 退出当前常驻版，再按 Ctrl + Alt + H 试用。"
        L"在按需模式下，收起窗口会同时退出进程。\n\n删除桌面快捷方式即可取消。",L"按需启动",MB_OK);
}
static void command(int id);
static void menu(BOOL fromTray) {
    HMENU m=CreatePopupMenu(), sub=CreatePopupMenu();
    if(fromTray) AppendMenuW(m,MF_STRING,CMD_SHOW,L"打开 PromptTap");
    else AppendMenuW(m,MF_STRING,CMD_RELOAD,L"刷新词库\tF5");
    if(!onDemand) {
        for(int i=0;i<COUNT(keys);i++) AppendMenuW(sub,MF_STRING|(hot==i?MF_CHECKED:0),CMD_KEY+i,keys[i]);
        AppendMenuW(m,MF_POPUP,(UINT_PTR)sub,L"全局快捷键");
        AppendMenuW(m,MF_STRING,CMD_SHORTCUT,L"创建按需启动桌面快捷方式");
    } else DestroyMenu(sub);
    AppendMenuW(m,MF_STRING,FOLDER,L"打开词库");
    AppendMenuW(m,MF_STRING,CMD_TRASH,L"打开回收站");
    AppendMenuW(m,MF_STRING,CMD_HELP,L"使用说明");
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    AppendMenuW(m,MF_STRING,CMD_EXIT,L"退出 PromptTap\tCtrl + Q");
    POINT pt;
    if(fromTray) GetCursorPos(&pt);
    else {
        RECT r; GetWindowRect(child(MORE),&r);
        pt.x=r.right; pt.y=r.bottom;
    }
    SetForegroundWindow(win);
    int chosen=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTALIGN|TPM_RIGHTBUTTON,pt.x,pt.y,0,win,NULL);
    DestroyMenu(m);
    PostMessageW(win,WM_NULL,0,0);
    if(chosen) command(chosen);
}
static void command(int id) {
    if(id>=CMD_KEY && id<CMD_KEY+COUNT(keys)) {
        if(!registerKey(id-CMD_KEY)) { error(L"该组合已被其他程序占用，原来的设置保持不变。"); return; }
        WCHAR index[]={L'0'+hot,0};
        if(!WritePrivateProfileStringW(L"keys",L"index",index,L".\\prompttap.ini")) error(L"本次已切换。但未能写入配置，重启后将恢复。");
        updateTray(FALSE); redraw(); return;
    }
    switch(id) {
    case CMD_SHOW: showWindow(); break;
    case CMD_SHORTCUT: shortcut(); break;
    case CLOSEX: hideWindow(); break;
    case CMD_EXIT:
        if(dirty && !IsWindowVisible(win)) showWindow();
        if(leaveEditor()) DestroyWindow(win);
        break;
    case NEW:
        if(!leaveEditor()) break;
        resetQuery(); filter(NULL); selectRow(-1); SetFocus(edit); break;
    case SAVE:
        if(dirty && saveEditor()) focusQuery();
        break;
    case COPYBTN: copyPrompt(); break;
    case DELETEBTN:
        if(current && !dirty && MessageBoxW(win,L"将这条提示词移到回收站？\n可以在“更多”中打开回收站找回。",
            L"删除提示词",MB_OKCANCEL|MB_ICONQUESTION|MB_DEFBUTTON2)==IDOK && discardEntry()) {
            reload(FALSE); focusQuery();
        }
        break;
    case FOLDER: openDir(L"prompts"); break;
    case MORE: menu(FALSE); break;
    case CMD_TRASH: openDir(L"trash"); break;
    case CMD_RELOAD: if(leaveEditor()) { reload(TRUE); focusQuery(); } break;
    case CLEARBTN: SetWindowTextW(query,L""); focusQuery(); break;
    case CMD_HELP:
        MessageBoxW(win,
            L"搜索框中按 ↑ ↓ 选择，Enter 复制并收起。\n双击列表也能复制。回到目标位置按 Ctrl + V 粘贴。\n\n"
            L"Ctrl + N   新建\tCtrl + F   搜索\nCtrl + S   保存\tCtrl + Enter   保存并复制\n"
            L"Esc   清空搜索或收起\tCtrl + Q   退出\n\n"
            L"新建、保存、复制后回到顶部。收起时保留未保存的草稿，退出前请保存。\n\n"
            L"智能体可以直接在 prompts 目录中写入 UTF-8 编码的 .txt 文件，每个文件一条。"
            L"空白、编码有误、超出 100 万个 UTF-16 单元或被占用的文件可能无法载入。",L"PromptTap  ·  使用说明",MB_OK);
        break;
    }
}

static BOOL keyDown(MSG *msg) {
    HWND f=GetFocus(); UINT k=(UINT)msg->wParam;
    BOOL ctrl=GetKeyState(VK_CONTROL)<0;
    if(k==VK_ESCAPE) {
        if(GetWindowTextLengthW(query)) command(CLEARBTN);
        else hideWindow();
        return TRUE;
    }
    if(k==VK_TAB) {
        HWND next=GetNextDlgTabItem(win,f,GetKeyState(VK_SHIFT)<0);
        if(next) SetFocus(next);
        return TRUE;
    }
    if(k==VK_F5) { command(CMD_RELOAD); return TRUE; }
    if(ctrl) {
        switch(k) {
        case 'N': command(NEW); return TRUE;
        case 'F': focusQuery(); return TRUE;
        case 'S': command(SAVE); return TRUE;
        case 'Q': command(CMD_EXIT); return TRUE;
        case VK_RETURN: command(COPYBTN); return TRUE;
        case 'A':
            if(f==edit || f==query) { SendMessageW(f,EM_SETSEL,0,-1); return TRUE; }
        }
    }
    if(f==list && k==VK_DELETE) { command(DELETEBTN); return TRUE; }
    if(f==query && (k==VK_UP || k==VK_DOWN || k==VK_PRIOR || k==VK_NEXT)) {
        int row=(int)SendMessageW(list,LB_GETCURSEL,0,0);
        int delta=(k==VK_UP || k==VK_DOWN)?1:max(1,(height-P(211))/P(42));
        if(k==VK_UP || k==VK_PRIOR) delta=-delta;
        choose(max(0,min(row+delta,shown-1))); return TRUE;
    }
    if(k==VK_RETURN && f!=edit) {
        if(f==query || f==list) {
            if(dirty) {
                if(shown) choose(0);
                else SetFocus(edit);
            } else command(COPYBTN);
        } else if(f && f!=win) command(GetDlgCtrlID(f));
        return TRUE;
    }
    return FALSE;
}
static LRESULT CALLBACK windowProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    if(explorerRestart && m==explorerRestart) { updateTray(TRUE); return 0; }
    switch(m) {
    case WM_CREATE: win=h; createUI(); return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mi=(MINMAXINFO*)l;
        mi->ptMinTrackSize.x=P(718); mi->ptMinTrackSize.y=P(406);
        return 0;
    }
    case WM_NCCALCSIZE: return 0;
    case WM_NCHITTEST: {
        POINT pt={(short)LOWORD(l),(short)HIWORD(l)}; ScreenToClient(h,&pt);
        int x=pt.x,y=pt.y,b=P(6);
        if(y<b) return x<b?HTTOPLEFT:x>=width-b?HTTOPRIGHT:HTTOP;
        if(y>=height-b) return x<b?HTBOTTOMLEFT:x>=width-b?HTBOTTOMRIGHT:HTBOTTOM;
        if(x<b) return HTLEFT;
        if(x>=width-b) return HTRIGHT;
        if(y<P(58) && x<width-P(202)) return HTCAPTION;
        return HTCLIENT;
    }
    case WM_DPICHANGED: {
        RECT *r=(RECT*)l; dpi=HIWORD(w); makeFonts();
        SetWindowPos(h,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        layout(); return 0;
    }
    case WM_SIZE: if(query && w!=SIZE_MINIMIZED) layout(); return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT p; HDC dc=BeginPaint(h,&p); background(dc); EndPaint(h,&p); return 0;
    }
    case WM_MEASUREITEM: ((MEASUREITEMSTRUCT*)l)->itemHeight=P(42); return TRUE;
    case WM_DRAWITEM: {
        DRAWITEMSTRUCT *d=(DRAWITEMSTRUCT*)l;
        int state=SaveDC(d->hDC);
        if(d->CtlID==LIST) row(d); else button(d);
        RestoreDC(d->hDC,state);
        return TRUE;
    }
    case WM_CTLCOLOREDIT:
        SetBkColor((HDC)w,WHITE); SetTextColor((HDC)w,INK); return (LRESULT)white;
    case WM_CTLCOLORLISTBOX:
        SetBkColor((HDC)w,PAPER); return (LRESULT)paper;
    case WM_LBUTTONDOWN:
        if(LOWORD(l)<side && HIWORD(l)>P(76) && HIWORD(l)<P(114)) SetFocus(query);
        return 0;
    case WM_ACTIVATE:
        if(LOWORD(w)!=WA_INACTIVE && l && (HWND)l!=win && GetWindow((HWND)l,GW_OWNER)!=win) previous=(HWND)l;
        return 0;
    case WM_COMMAND: {
        int id=LOWORD(w),note=HIWORD(w);
        if(setting) return 0;
        if(id==EDITOR && note==EN_CHANGE) {
            dirty=TRUE; refreshActions(); InvalidateRect(edit,NULL,TRUE); return 0;
        }
        if(id==EDITOR && (note==EN_MAXTEXT || note==EN_ERRSPACE)) {
            error(L"输入超出容量，部分文字没有载入，请缩短后再保存。"); return 0;
        }
        if(id==SEARCH) {
            if(note==EN_CHANGE) filter(NULL);
            else if(note==EN_SETFOCUS || note==EN_KILLFOCUS) redraw();
            return 0;
        }
        if(busy) return 0;
        busy=TRUE;
        if(id==LIST) {
            if(note==LBN_SELCHANGE) choose((int)SendMessageW(list,LB_GETCURSEL,0,0));
            if(note==LBN_DBLCLK && !dirty) command(COPYBTN);
        } else if(id>=NEW && note==BN_CLICKED) command(id);
        busy=FALSE; return 0;
    }
    case WM_TIMER:
        if(!dirty && !busy && IsWindowVisible(h) && changes && changes!=INVALID_HANDLE_VALUE &&
           WaitForSingleObject(changes,0)==WAIT_OBJECT_0) reload(TRUE);
        return 0;
    case TRAYMSG:
    case OPENMSG:
    case WM_HOTKEY:
    case WM_CLOSE:
        if(busy) return 0;
        busy=TRUE;
        if(m==TRAYMSG && l==WM_RBUTTONUP) menu(TRUE);
        else if(m==WM_CLOSE || (m==WM_HOTKEY && IsWindowVisible(h) && GetForegroundWindow()==h)) hideWindow();
        else if(m!=TRAYMSG || l==WM_LBUTTONUP) showWindow();
        busy=FALSE;
        return 0;
    case WM_DESTROY:
        if(!onDemand) Shell_NotifyIconW(NIM_DELETE,&tray);
        if(hot>=0) UnregisterHotKey(h,hot+1);
        clearData(); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
void start(void) {
    WCHAR path[MAX_PATH];
    DWORD len=GetModuleFileNameW(NULL,path,COUNT(path));
    if(!len || len>=COUNT(path)) ExitProcess(1);
    while(len && path[len-1]!='\\') --len;
    path[len]=0;
    if(!SetCurrentDirectoryW(path) || len>MAX_PATH-64) {
        error(L"路径太长或不可访问，请将 PromptTap 移入较短的可写文件夹。"); ExitProcess(1);
    }
    DWORD id=0;
    CharUpperBuffW(path,len);
    for(DWORD i=0;i<len;i++) id=id*31+path[i];
    wsprintfW(className,L"PromptTap_PromptShelf_%08x",id);
    HANDLE single=CreateMutexW(NULL,FALSE,className);
    if(single && GetLastError()==ERROR_ALREADY_EXISTS) {
        for(int i=0;i<25;i++) {
            HWND other=FindWindowW(className,NULL);
            if(other) {
                DWORD pid; GetWindowThreadProcessId(other,&pid); AllowSetForegroundWindow(pid);
                PostMessageW(other,OPENMSG,0,0); break;
            }
            Sleep(40);
        }
        ExitProcess(0);
    }
    HINSTANCE inst=GetModuleHandleW(NULL);
    int argc=0;
    LPWSTR *argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    onDemand=argv && argc==2 && !lstrcmpW(argv[1],L"--once");
    if(argv) LocalFree(argv);
    logo=LoadIconW(inst,MAKEINTRESOURCEW(1));
    WNDCLASSW wc={0};
    wc.lpfnWndProc=windowProc; wc.hInstance=inst; wc.hIcon=logo;
    wc.hCursor=LoadCursorW(NULL,IDC_ARROW); wc.lpszClassName=className;
    if(!RegisterClassW(&wc)) ExitProcess(1);
    dpi=GetDpiForSystem();
    RECT area; SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    int w=min(P(812),area.right-area.left),h=min(P(508),area.bottom-area.top);
    win=CreateWindowExW(WS_EX_APPWINDOW,className,L"PromptTap",
        WS_POPUP|WS_THICKFRAME|WS_SYSMENU|WS_CLIPCHILDREN,
        (area.left+area.right-w)/2,(area.top+area.bottom-h)/2,w,h,NULL,NULL,inst,NULL);
    if(!win) { error(L"无法创建窗口。"); ExitProcess(1); }
    tray.cbSize=sizeof(tray); tray.hWnd=win; tray.uID=1;
    tray.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE; tray.uCallbackMessage=TRAYMSG;
    tray.hIcon=logo;
    explorerRestart=RegisterWindowMessageW(L"TaskbarCreated");
    if(!onDemand) { setupHotkey(); updateTray(TRUE); }
    showWindow();
    MSG msg;
    while(GetMessageW(&msg,NULL,0,0)>0) {
        if(msg.message==WM_KEYDOWN && !busy) {
            busy=TRUE;
            BOOL handled=keyDown(&msg);
            busy=FALSE;
            if(handled) continue;
        }
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    ExitProcess(0);
}
