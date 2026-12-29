#define _WIN32_WINNT 0x0a00
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <stdlib.h>
#include <wchar.h>
static BOOL english;
#define TR(zh,en) (english?(en):(zh))
#include "library.h"
#include "ui.h"
#include "templates.h"

enum { TRAYMSG=WM_APP+21, OPENMSG, CMD_SHOW=40, CMD_RELOAD, CMD_TRASH, CMD_HELP, CMD_EXIT, CMD_SHORTCUT };
enum { CMD_DUP=60,CMD_PASTE,CMD_COPY,CMD_RAW,CMD_DEFAULT,CMD_NEWGROUP,CMD_EDIT,CMD_FIND,
       CMD_ENABLE=69,CMD_GALLERY,CMD_KEYS,CMD_INSERT=80,CMD_FILTER=100,CMD_GROUP=110 };
static NOTIFYICONDATAW tray;
static UINT explorerRestart;
static HWND previous,previousFocus;
static DWORD previousPid;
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
    EnableWindow(child(ACTIONS),text);
    ShowWindow(child(DELETEBTN),current && !dirty?SW_SHOWNA:SW_HIDE);
    for(int i=CATEGORY;i<=ACTIONS;i++) InvalidateRect(child(i),NULL,FALSE);
    InvalidateRect(child(COPYBTN),NULL,FALSE);
    InvalidateRect(win,&(RECT){side+1,height-P(69),width,height},FALSE);
}
static void selectRow(int row) {
    Entry *next=(row>=0 && row<shown)?hits[row]:NULL;
    if(current!=next) uncache(current);
    current=next;
    if(current && !current->raw) {
        current->raw=loadFile(current->file);
        if(current->raw) describe(current);
        if(!current->raw || lstrlenW(current->body)>MAXCHARS) {
            uncache(current); current=NULL; skipped++;
        }
    }
    SendMessageW(list,LB_SETCURSEL,current?row:-1,0);
    setting=TRUE;
    ZeroMemory(&draft,sizeof(draft));
    if(current) draft=current->meta;
    else if(view==CUSTOM) lstrcpyW(draft.group,groupName);
    SetWindowTextW(titleEdit,draft.title);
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
        if((view==PINNED && !e->meta.pin) || (view==TEMPLATES && !e->meta.tmpl) ||
           (view==UNFILED && *e->meta.group) || (view==CUSTOM && !equal(e->meta.group,groupName))) continue;
        if(matches(e,s)) hits[shown++]=e;
    }
    SendMessageW(list,LB_SETCOUNT,shown,0);
    ShowWindow(list,shown?SW_SHOWNA:SW_HIDE);
    ShowWindow(child(CLEARBTN),*s?SW_SHOWNA:SW_HIDE);
    int row=findRow(selected);
    if(dirty) SendMessageW(list,LB_SETCURSEL,current?findRow(current->file):-1,0);
    else selectRow(row<0 && shown?0:row);
    if(row<0) SendMessageW(list,LB_SETTOPINDEX,0,0);
    InvalidateRect(list,NULL,TRUE);
    InvalidateRect(child(FILTERBTN),NULL,TRUE);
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
    GetWindowTextW(titleEdit,draft.title,COUNT(draft.title)); trim(draft.title);
    if(!GetWindowTextLengthW(edit)) { SetFocus(edit); error(TR(L"请先输入正文。",L"Enter some text first.")); return FALSE; }
    BOOL replace=current!=NULL;
    if(replace && !existingUnchanged()) {
        if(MessageBoxW(win,TR(L"这条提示词在外部被修改或移走了。\n要保留外部改动，并将你的编辑另存为新条目吗？",L"The prompt was changed or moved outside PromptTap.\nKeep the external changes and save your edits as a new prompt?"),
            TR(L"检测到其他修改",L"External changes"),MB_YESNO|MB_ICONQUESTION)!=IDYES) return FALSE;
        replace=FALSE;
    }
    WCHAR path[MAX_PATH];
    if(replace) lstrcpyW(path,current->file);
    LPWSTR body=contents(edit);
    if(!*skipSpace(body)) { release(body); error(TR(L"正文不能为空。",L"The prompt cannot be empty.")); return FALSE; }
    LPWSTR s=encodeEntry(body,&draft);
    release(body);
    BOOL ok=writeEntry(s,path,replace);
    release(s);
    if(!ok) return FALSE;
    dirty=FALSE; resetQuery();
    if((view==PINNED && !draft.pin) || (view==TEMPLATES && !draft.tmpl) ||
       (view==UNFILED && *draft.group) || (view==CUSTOM && !equal(draft.group,groupName))) view=ALL;
    scan(); filter(path);
    if(!current || lstrcmpW(current->file,path)) {
        error(TR(L"文件已写入，但暂时无法重新读取。请打开词库检查文件，再刷新词库。",L"Saved, but could not reload the file. Check the folder and refresh the library."));
        return FALSE;
    }
    return TRUE;
}
static BOOL leaveEditor(void) {
    if(!dirty) return TRUE;
    int answer=MessageBoxW(win,TR(L"当前提示词还没有保存。要保存更改吗？\n\n选择“否”将放弃本次编辑。",L"Save your changes to this prompt?\n\nChoose No to discard your edits."),L"PromptTap",
        MB_YESNOCANCEL|MB_ICONQUESTION);
    if(answer==IDYES) return saveEditor();
    if(answer==IDNO) { dirty=FALSE; selectRow(current?findRow(current->file):-1); return TRUE; }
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
        view=ALL; resetQuery(); selectRow(-1);
        SendMessageW(list,LB_SETCOUNT,0,0);
        clearData(); creating=FALSE; setting=FALSE;
    }
}
static void showWindow(void) {
    HWND from=GetForegroundWindow();
    if(from!=win) {
        previous=from; previousFocus=NULL; previousPid=0;
        GUITHREADINFO g={sizeof(g)};
        DWORD tid=from?GetWindowThreadProcessId(from,&previousPid):0;
        if(tid && GetGUIThreadInfo(tid,&g)) previousFocus=g.hwndFocus;
    }
    if(!dirty) reload(FALSE);
    ShowWindow(win,SW_SHOWNORMAL);
    SetForegroundWindow(win);
    if(dirty || !total) SetFocus(edit); else focusQuery();
    SetTimer(win,1,550,NULL);
}
static BOOL pasteTarget(void) {
    DWORD pid=0;
    if(!previous || !previousFocus || GetForegroundWindow()!=previous) return FALSE;
    DWORD tid=GetWindowThreadProcessId(previous,&pid);
    GUITHREADINFO g={sizeof(g)};
    return tid && pid==previousPid && pid!=GetCurrentProcessId() &&
        GetGUIThreadInfo(tid,&g) && g.hwndFocus==previousFocus && !g.hwndMenuOwner && !g.hwndMoveSize;
}
static BOOL sendPaste(DWORD sequence,int back) {
    /* Never redirect a paste to a newly focused application or into a menu. */
    for(int i=0;i<50;i++) {
        if(GetClipboardSequenceNumber()!=sequence) return FALSE;
        if(!(0x8000&(GetAsyncKeyState(VK_CONTROL)|GetAsyncKeyState(VK_MENU)|
            GetAsyncKeyState(VK_SHIFT)|GetAsyncKeyState(VK_RETURN)|GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN)))
            && pasteTarget()) break;
        Sleep(10);
        if(i==49) return FALSE;
    }
    UINT count=4+back*2;
    INPUT *keys=alloc(sizeof(INPUT)*count);
    for(UINT i=0;i<count;i++) {
        keys[i].type=INPUT_KEYBOARD;
        keys[i].ki.wVk=i>=4?VK_LEFT:(i==0 || i==3)?VK_CONTROL:'V';
        keys[i].ki.dwFlags=(i>=4?KEYEVENTF_EXTENDEDKEY:0) |
            ((i==2 || i==3 || (i>=4 && i%2))?KEYEVENTF_KEYUP:0);
    }
    BOOL ok=pasteTarget() && sequence==GetClipboardSequenceNumber() && SendInput(count,keys,sizeof(INPUT))==count;
    release(keys); return ok;
}
static void copyPrompt(BOOL paste,BOOL raw) {
    if(!GetWindowTextLengthW(edit)) { SetFocus(edit); return; }
    LPWSTR payload=contents(edit);
    int back=0;
    if(draft.tmpl && !raw) {
        LPWSTR expanded=runTemplate(payload,paste,&back);
        release(payload); payload=expanded;
        if(!payload) return;
    }
    if((dirty && !saveEditor()) || !current) { release(payload); return; }
    if(!existingUnchanged()) {
        release(payload);
        error(TR(L"文件已被外部修改，已重新加载。请确认内容后再复制。",L"Reloaded a file changed by another app. Check the text before copying."));
        reload(TRUE); return;
    }
    BOOL ok=clipboard(payload);
    release(payload);
    if(!ok) {
        error(TR(L"无法访问剪贴板，请稍后重试。",L"Could not access the clipboard. Try again.")); return;
    }
    DWORD sequence=GetClipboardSequenceNumber();
    if(!touch(current)) error(TR(L"已复制，但未能更新时间。请检查文件权限。",L"Copied, but the timestamp was not updated. Check file permissions."));
    if(paste && (!previousFocus || !IsWindow(previous))) {
        error(TR(L"已复制。未找到原输入框，请手动粘贴。",L"Copied. Paste manually because the original input could not be found.")); paste=FALSE;
    }
    hideWindow();
    if(paste && !sendPaste(sequence,back))
        MessageBoxW(NULL,TR(L"未能确认原输入框或剪贴板已变化，已停止自动粘贴。请检查后手动粘贴。",L"The target or clipboard may have changed. Check both and paste manually."),L"PromptTap",MB_OK);
}
static void updateTray(BOOL create) {
    if(onDemand) return;
    wsprintfW(tray.szTip,L"PromptTap  ·  %s",keyLabel());
    Shell_NotifyIconW(create?NIM_ADD:NIM_MODIFY,&tray);
}
#include "shortcuts.h"
static void openDir(LPCWSTR folder) {
    CreateDirectoryW(folder,NULL);
    WCHAR path[MAX_PATH];
    DWORD n=GetFullPathNameW(folder,COUNT(path),path,NULL);
    if(!n || n>=COUNT(path) || (INT_PTR)ShellExecuteW(win,L"open",path,NULL,NULL,SW_SHOW)<=32) error(TR(L"无法打开文件夹。",L"Could not open the folder."));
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
        lstrlenW(dest)>MAX_PATH-32) { error(TR(L"无法找到桌面。",L"Could not find the desktop.")); return; }
    lstrcatW(dest,TR(L"\\PromptTap（按需启动）.lnk",L"\\PromptTap (On demand).lnk"));
    if(GetFileAttributesW(dest)!=INVALID_FILE_ATTRIBUTES) {
        error(TR(L"桌面上已有同名快捷方式。请使用原快捷方式，或先将其改名。",L"A shortcut with this name exists. Use it or rename it first.")); return;
    }
    if(!RegisterHotKey(win,20,MOD_CONTROL|MOD_ALT,'H')) {
        error(TR(L"Ctrl + Alt + H 已被占用，请先释放此组合键。",L"Ctrl + Alt + H is in use. Free this shortcut first.")); return;
    }
    UnregisterHotKey(win,20);
    if(!writeShortcut(dest)) { error(TR(L"创建快捷方式失败，请检查桌面权限。",L"Could not create the shortcut. Check desktop permissions.")); return; }
    SHChangeNotify(SHCNE_CREATE,SHCNF_PATHW,dest,NULL);
    MessageBoxW(win,TR(L"桌面快捷方式已创建。\n\n请在菜单中退出当前常驻版，再按 Ctrl + Alt + H 试用。"
            L"在按需模式下，收起窗口会同时退出进程。\n\n删除桌面快捷方式即可取消。",
            L"Desktop shortcut created.\n\nQuit PromptTap from the menu, then press Ctrl + Alt + H.\n"
            L"In on-demand mode, hiding the window quits the app.\n\nDelete the shortcut to remove it."),TR(L"按需启动",L"On demand"),MB_OK);
}
static void command(int id);
#include "actions.h"
static void useLanguage(void) {
    examples=TR(examplesZh,examplesEn);
    inserts[0]=TR(L"[[Input=变量名|默认值]]",L"[[Input=Field|Default]]");
    translateControls();
    updateLabels();
    layout();
    RedrawWindow(win,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}
static void switchLanguage(void) {
    if(!WritePrivateProfileStringW(L"ui",L"language",english?L"zh":L"en",SETTINGS)) {
        error(TR(L"无法保存语言设置，请检查文件夹权限。",L"Cannot save language. Check folder permissions."));
        return;
    }
    english=!english;
    useLanguage();
    updateTray(FALSE);
}
static void menu(BOOL fromTray) {
    HMENU m=CreatePopupMenu();
    if(fromTray) AppendMenuW(m,MF_STRING,CMD_SHOW,TR(L"打开 PromptTap",L"Open PromptTap"));
    else {
        appendAction(m,CMD_GALLERY,TR(L"浏览模板库…",L"Browse templates…"));
        appendAction(m,CMD_DUP,TR(L"创建副本",L"Duplicate"));
        appendAction(m,CMD_EDIT,TR(L"编辑正文",L"Edit prompt"));
        appendAction(m,CMD_FIND,TR(L"文内查找",L"Find in prompt"));
        appendAction(m,CMD_RELOAD,TR(L"刷新词库",L"Refresh library"));
        AppendMenuW(m,MF_SEPARATOR,0,NULL);
    }
    AppendMenuW(m,MF_STRING,LANGBTN,TR(L"切换到 English",L"简体中文"));
    appendAction(m,CMD_KEYS,TR(L"快捷键设置…",L"Keyboard shortcuts…"));
    if(!onDemand) AppendMenuW(m,MF_STRING,CMD_SHORTCUT,TR(L"创建按需启动桌面快捷方式",L"Create on-demand desktop shortcut"));
    AppendMenuW(m,MF_STRING,FOLDER,TR(L"打开词库",L"Open folder"));
    AppendMenuW(m,MF_STRING,CMD_TRASH,TR(L"打开回收站",L"Open Trash"));
    AppendMenuW(m,MF_STRING,CMD_HELP,TR(L"使用说明",L"Quick guide"));
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    appendAction(m,CMD_EXIT,TR(L"退出 PromptTap",L"Quit PromptTap"));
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
    if(id>=CMD_INSERT && id<CMD_INSERT+COUNT(inserts)) {
        draft.tmpl=TRUE; SetFocus(edit);
        SendMessageW(edit,EM_REPLACESEL,TRUE,(LPARAM)inserts[id-CMD_INSERT]); return;
    }
    if(id>=CMD_FILTER && id<=CMD_FILTER+UNFILED) { changeView(id-CMD_FILTER,L""); return; }
    switch(id) {
    case LANGBTN: switchLanguage(); break;
    case CMD_KEYS: editKeys(); break;
    case CMD_GALLERY: openGallery(); break;
    case CMD_SHOW: showWindow(); break;
    case CMD_SHORTCUT: shortcut(); break;
    case CLOSEX: hideWindow(); break;
    case CMD_EXIT:
        if(dirty && !IsWindowVisible(win)) showWindow();
        if(leaveEditor()) DestroyWindow(win);
        break;
    case NEW: case CMD_DUP: beginDraft(id,NULL); break;
    case FILTERBTN: groups(FALSE); break;
    case CATEGORY: groups(TRUE); break;
    case CMD_NEWGROUP: newGroup(); break;
    case PINBTN:
        draft.pin=!draft.pin;
        if(current || dirty) dirtyMeta(); else refreshActions();
        break;
    case CMD_ENABLE:
        draft.tmpl=!draft.tmpl;
        if(current || dirty) dirtyMeta(); else refreshActions();
        break;
    case TEMPLATEBTN: templateMenu(); break;
    case ACTIONS: actionMenu(); break;
    case CMD_DEFAULT:
        pasteDefault=!pasteDefault;
        if(!WritePrivateProfileStringW(L"keys",L"paste",pasteDefault?L"1":L"0",L".\\prompttap.ini"))
            error(TR(L"本次已切换，未能保存默认操作。",L"Changed for this session. Could not save the default action."));
        refreshActions(); break;
    case CMD_EDIT: SetFocus(edit); break;
    case CMD_FIND: findInside(TRUE,FALSE); break;
    case SAVE:
        if(dirty && saveEditor()) focusQuery();
        break;
    case COPYBTN: copyPrompt(pasteDefault,FALSE); break;
    case CMD_COPY: copyPrompt(FALSE,FALSE); break;
    case CMD_PASTE: copyPrompt(TRUE,FALSE); break;
    case CMD_RAW: copyPrompt(FALSE,TRUE); break;
    case DELETEBTN:
        if(current && !dirty && MessageBoxW(win,TR(L"将这条提示词移到回收站？\n可以在“更多”中打开回收站找回。",L"Move this prompt to Trash?\nYou can recover it from More → Open Trash."),
            TR(L"删除提示词",L"Delete prompt"),MB_OKCANCEL|MB_ICONQUESTION|MB_DEFBUTTON2)==IDOK && discardEntry()) {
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
            TR(L"输入关键词或标题拼音首字母，用方向键选择，回车使用。\n"
            L"正文内 Enter 和 Shift + Enter 都换行。\n\n"
            L"右上角“快捷键设置”可以查看和重设所有操作组合键。\n"
            L"右下角箭头可选择仅复制、粘贴到原窗口或更改回车行为。\n\n"
            L"打开“浏览模板库”搜索示例，选择后生成可编辑草稿。保存后加入个人词库。"
            L"模板会先预览，再按确认内容复制。每条提示词保存在 prompts 下的一个 UTF-8 文本文件中。",
            L"Search by keyword or pinyin initials. Use arrow keys to select and Enter to use.\n"
            L"In the editor, Enter and Shift + Enter both insert a new line.\n\n"
            L"Choose Keyboard shortcuts from the top-right menu to change bindings.\n"
            L"Use the bottom-right arrow to copy, paste or change the Enter action.\n\n"
            L"Choose Browse templates to create an editable draft. Save to add it to your library.\n"
            L"Preview values before copying. Each prompt is a UTF-8 text file in prompts/."),
            TR(L"PromptTap  1.3  ·  使用说明",L"PromptTap  1.3  ·  Quick guide"),MB_OK);
        break;
    }
}

static BOOL keyDown(MSG *msg) {
    HWND f=GetFocus(); UINT k=(UINT)msg->wParam;
    WORD code=chord(k);
    if(k==VK_RETURN && code==BIND(MOD_SHIFT,VK_RETURN)) {
        if(f==edit) SendMessageW(edit,EM_REPLACESEL,TRUE,(LPARAM)L"\r\n");
        return TRUE;
    }
    if(k==VK_ESCAPE) {
        if(GetWindowTextLengthW(query)) command(CLEARBTN);
        else if(view!=ALL && !dirty) changeView(ALL,L"");
        else hideWindow();
        return TRUE;
    }
    if(k==VK_TAB) {
        HWND next=GetNextDlgTabItem(win,f,GetKeyState(VK_SHIFT)<0);
        if(next) SetFocus(next);
        return TRUE;
    }
    if(code==CT('A') && (f==edit || f==query || f==titleEdit)) {
        SendMessageW(f,EM_SETSEL,0,-1); return TRUE;
    }
    int slot=ownerOf(&active,code,0);
    if(slot>0) {
        if(msg->lParam&(1L<<30)) return TRUE;
        int id=bindings[slot].command;
        switch(id) {
        case SC_TITLE: SetFocus(titleEdit); SendMessageW(titleEdit,EM_SETSEL,0,-1); break;
        case SC_EDIT2: SetFocus(edit); break;
        case SC_SEARCH: focusQuery(); break;
        case SC_NEXT: case SC_PREV: findInside(FALSE,id==SC_PREV); break;
        default: command(id); break;
        }
        return TRUE;
    }
    if(HIBYTE(code)) return FALSE;
    if(f==list && k==VK_DELETE) { command(DELETEBTN); return TRUE; }
    if(f==query && (k==VK_UP || k==VK_DOWN || k==VK_PRIOR || k==VK_NEXT)) {
        int row=(int)SendMessageW(list,LB_GETCURSEL,0,0);
        int delta=(k==VK_UP || k==VK_DOWN)?1:max(1,(height-P(219))/P(42));
        if(k==VK_UP || k==VK_PRIOR) delta=-delta;
        choose(max(0,min(row+delta,shown-1))); return TRUE;
    }
    if(k==VK_RETURN && f!=edit) {
        if(f==titleEdit) SetFocus(edit);
        else if(f==query || f==list) {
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
        if(y<P(58) && x<width-P(266)) return HTCAPTION;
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
    case WM_COMMAND: {
        int id=LOWORD(w),note=HIWORD(w);
        if(setting) return 0;
        if((id==EDITOR || id==TITLEEDIT) && note==EN_CHANGE) {
            dirty=TRUE; refreshActions(); return 0;
        }
        if(id==EDITOR && (note==EN_MAXTEXT || note==EN_ERRSPACE)) {
            error(TR(L"输入超出容量，部分文字没有载入，请缩短后再保存。",L"Some text was not loaded. Shorten the input before saving.")); return 0;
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
        if(busy || (m==WM_HOTKEY && (int)w!=registered)) return 0;
        busy=TRUE;
        if(m==TRAYMSG && l==WM_RBUTTONUP) menu(TRUE);
        else if(m==WM_CLOSE || (m==WM_HOTKEY && IsWindowVisible(h) && GetForegroundWindow()==h)) hideWindow();
        else if(m!=TRAYMSG || l==WM_LBUTTONUP) showWindow();
        busy=FALSE;
        return 0;
    case WM_DESTROY:
        if(!onDemand) Shell_NotifyIconW(NIM_DELETE,&tray);
        if(registered) UnregisterHotKey(h,registered);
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
        error(TR(L"路径太长或不可访问，请将 PromptTap 移入较短的可写文件夹。",L"Move PromptTap to a writable folder with a shorter path.")); ExitProcess(1);
    }
    WCHAR language[8];
    GetPrivateProfileStringW(L"ui",L"language",L"",language,COUNT(language),SETTINGS);
    english=equal(language,L"en") || (!*language && PRIMARYLANGID(GetUserDefaultUILanguage())!=LANG_CHINESE);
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
    int w=min(P(812),area.right-area.left),h=min(P(516),area.bottom-area.top);
    win=CreateWindowExW(WS_EX_APPWINDOW,className,L"PromptTap",
        WS_POPUP|WS_THICKFRAME|WS_SYSMENU|WS_CLIPCHILDREN,
        (area.left+area.right-w)/2,(area.top+area.bottom-h)/2,w,h,NULL,NULL,inst,NULL);
    if(!win) { error(TR(L"无法创建窗口。",L"Could not create the window.")); ExitProcess(1); }
    tray.cbSize=sizeof(tray); tray.hWnd=win; tray.uID=1;
    tray.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE; tray.uCallbackMessage=TRAYMSG;
    tray.hIcon=logo;
    explorerRestart=RegisterWindowMessageW(L"TaskbarCreated");
    pasteDefault=GetPrivateProfileIntW(L"keys",L"paste",0,L".\\prompttap.ini")==1;
    setupHotkey(); useLanguage(); updateTray(TRUE);
    showWindow();
    MSG msg;
    while(GetMessageW(&msg,NULL,0,0)>0) {
        if((msg.message==WM_KEYDOWN || msg.message==WM_SYSKEYDOWN) && !busy) {
            busy=TRUE;
            BOOL handled=keyDown(&msg);
            busy=FALSE;
            if(handled) continue;
        }
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }
    ExitProcess(0);
}
