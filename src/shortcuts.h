/* One shortcut table drives dispatch, the settings editor and the menu hints.
   Low byte: virtual key. High byte: the RegisterHotKey modifier flags. */
#define BIND(m,k) ((WORD)(((m)<<8)|(k)))
#define CT(k) BIND(MOD_CONTROL,k)
#define CS(k) BIND(MOD_CONTROL|MOD_SHIFT,k)
#define CA(k) BIND(MOD_CONTROL|MOD_ALT,k)
#define SETTINGS L".\\prompttap.ini"
enum { SC_TOGGLE=1200, SC_TITLE, SC_SEARCH, SC_NEXT, SC_PREV, SC_EDIT2 };
typedef struct { int command; LPCWSTR title,titleEn; WORD initial; } Binding;
/* Append new actions at the end to keep saved profiles compatible. */
static const Binding bindings[]={
    {SC_TOGGLE,L"全局唤起 / 收起",L"Show / hide globally",CA('P')},
    {CMD_PASTE,L"粘贴到原窗口",L"Paste to previous app",CS(VK_RETURN)},
    {CMD_COPY,L"仅复制",L"Copy only",BIND(MOD_ALT,VK_RETURN)},
    {CMD_RAW,L"复制原文",L"Copy raw text",CS('C')},
    {COPYBTN,L"保存并使用",L"Save and use",CT(VK_RETURN)},
    {CMD_GALLERY,L"浏览模板库",L"Browse templates",CT('B')},
    {TEMPLATEBTN,L"模板与变量",L"Template options",CT('T')},
    {NEW,L"新建",L"New",CT('N')},
    {CMD_DUP,L"创建副本",L"Duplicate",CT('D')},
    {SAVE,L"保存",L"Save",CT('S')},
    {SC_TITLE,L"编辑标题",L"Edit title",VK_F2},
    {CMD_EDIT,L"编辑正文",L"Edit prompt",CT('E')},
    {SC_SEARCH,L"搜索词库",L"Search library",CT('F')},
    {FILTERBTN,L"筛选分类",L"Filter categories",CT('G')},
    {CATEGORY,L"设置分类",L"Set category",CT('M')},
    {CMD_NEWGROUP,L"新建分类",L"New category",CS('M')},
    {PINBTN,L"切换置顶",L"Toggle pin",CT('P')},
    {CMD_FIND,L"在正文查找",L"Find in prompt",CT('L')},
    {SC_NEXT,L"查找下一处",L"Find next",VK_F3},
    {SC_PREV,L"查找上一处",L"Find previous",BIND(MOD_SHIFT,VK_F3)},
    {CMD_RELOAD,L"刷新词库",L"Refresh library",VK_F5},
    {DELETEBTN,L"移到回收站",L"Move to Trash",VK_F8},
    {CMD_EXIT,L"退出程序",L"Quit app",CT('Q')},
    {SC_EDIT2,L"编辑正文（备用）",L"Edit (alternate)",VK_F4},
    {CMD_KEYS,L"快捷键设置",L"Keyboard shortcuts",CT(VK_OEM_COMMA)}
};
static LPCWSTR actionName(int i) { return TR(bindings[i].title,bindings[i].titleEn); }
#define NKEYS COUNT(bindings)
typedef struct { WORD key[NKEYS]; } Profile;
static Profile active;
static int registered;
static WORD actual;
static const WORD legacy[]={CA('P'),CA('K'),CS(VK_SPACE),BIND(MOD_ALT|MOD_SHIFT,'P')};

static WORD chord(UINT k) {
    int mod=0;
    if(GetKeyState(VK_CONTROL)<0) mod|=MOD_CONTROL;
    if(GetKeyState(VK_MENU)<0) mod|=MOD_ALT;
    if(GetKeyState(VK_SHIFT)<0) mod|=MOD_SHIFT;
    return BIND(mod,k);
}
static void keyText(WORD code,LPWSTR out) {
    *out=0;
    if(!code) { lstrcpyW(out,TR(L"未设置",L"Unassigned")); return; }
    UINT k=LOBYTE(code),m=HIBYTE(code);
    if(m&MOD_CONTROL) lstrcatW(out,L"Ctrl + ");
    if(m&MOD_ALT) lstrcatW(out,L"Alt + ");
    if(m&MOD_SHIFT) lstrcatW(out,L"Shift + ");
    WCHAR key[32]={0};
    if(k==VK_RETURN) lstrcpyW(key,L"Enter");
    else if(k==VK_SPACE) lstrcpyW(key,L"Space");
    else if(k>=VK_F1 && k<=VK_F24) wsprintfW(key,L"F%d",k-VK_F1+1);
    else if((k>='A' && k<='Z') || (k>='0' && k<='9')) key[0]=(WCHAR)k;
    else if(!GetKeyNameTextW((LONG)(MapVirtualKeyW(k,MAPVK_VK_TO_VSC)<<16),key,COUNT(key)))
        wsprintfW(key,L"VK %u",k);
    lstrcatW(out,key);
}
static LPCWSTR reserved(WORD code,BOOL global) {
    if(!code) return NULL;
    UINT k=LOBYTE(code),m=HIBYTE(code);
    if(m&~(MOD_CONTROL|MOD_ALT|MOD_SHIFT)) return TR(L"请使用 Ctrl、Alt 或 Shift。",L"Use Ctrl, Alt or Shift.");
    if(code==BIND(MOD_SHIFT,VK_RETURN) || code==VK_RETURN)
        return TR(L"回车与 Shift + Enter 保留给换行和列表操作。",L"Enter and Shift + Enter are reserved for new lines and list actions.");
    if(code==BIND(MOD_ALT,VK_F4) || code==BIND(MOD_ALT,VK_SPACE) || k==VK_F12 || code==CS(VK_ESCAPE))
        return TR(L"此组合保留给系统。",L"This shortcut is reserved by Windows.");
    if(code==CT('C') || code==CT('X') || code==CT('V') || code==CT('A') ||
       code==CT('Y') || code==CT('Z') || code==CS('Z'))
        return TR(L"请保留常用文字编辑快捷键。",L"This shortcut is reserved for text editing.");
    if(k>=VK_F1 && k<=VK_F24) return NULL;
    if(!(m&(MOD_CONTROL|MOD_ALT))) return TR(L"请加上 Ctrl 或 Alt，或使用功能键。",L"Add Ctrl or Alt, or use a function key.");
    if(global && k==VK_RETURN) return TR(L"全局快捷键请使用字母、数字、空格或功能键。",L"Use a letter, number, space or function key for the global shortcut.");
    if((k>='A' && k<='Z') || (k>='0' && k<='9') || k==VK_RETURN || k==VK_SPACE ||
       (k>=VK_OEM_1 && k<=VK_OEM_3) || (k>=VK_OEM_4 && k<=VK_OEM_7)) return NULL;
    return TR(L"请选择字母、数字、空格、标点、回车或功能键。",L"Choose a letter, digit, space, punctuation, Enter or function key.");
}
static int ownerOf(const Profile *p,WORD code,int skip) {
    if(code) for(int i=0;i<NKEYS;i++) if(i!=skip && p->key[i]==code) return i;
    return -1;
}
static void defaults(Profile *p) {
    for(int i=0;i<NKEYS;i++) p->key[i]=bindings[i].initial;
}
static BOOL readKeys(Profile *p) {
    defaults(p);
    WCHAR data[NKEYS*4+4];
    int n=GetPrivateProfileStringW(L"shortcuts",L"v1",L"",data,COUNT(data),SETTINGS);
    if(!n) {
        UINT i=GetPrivateProfileIntW(L"keys",L"index",0,SETTINGS);
        if(i<sizeof(legacy)/sizeof(legacy[0])) p->key[0]=legacy[i];
        return TRUE;
    }
    if(n%4 || n>NKEYS*4) return FALSE;
    for(int i=0;i<n/4;i++) {
        WORD code=0;
        for(int j=0;j<4;j++) {
            WCHAR c=data[4*i+j];
            if((c<'0'||c>'9') && (c<'A'||c>'F')) return FALSE;
            code=(WORD)(code*16+(c<='9'?c-'0':10+c-'A'));
        }
        p->key[i]=code;
    }
    for(int i=0;i<NKEYS;i++)
        if(reserved(p->key[i],i==0) || ownerOf(p,p->key[i],i)>=0) return FALSE;
    return TRUE;
}
static BOOL storeKeys(const Profile *p) {
    WCHAR data[NKEYS*4+1];
    for(int i=0;i<NKEYS;i++) wsprintfW(data+i*4,L"%04X",(UINT)p->key[i]);
    return WritePrivateProfileStringW(L"shortcuts",L"v1",data,SETTINGS);
}
static WORD bindingFor(int cmd) {
    for(int i=0;i<NKEYS;i++) if(bindings[i].command==cmd) return active.key[i];
    return 0;
}
static void appendAction(HMENU m,int cmd,LPCWSTR name) {
    WCHAR txt[160],key[80]; WORD c=bindingFor(cmd);
    lstrcpynW(txt,name,76);
    if(c) { keyText(c,key); lstrcatW(txt,L"\t"); lstrcatW(txt,key); }
    AppendMenuW(m,MF_STRING,cmd,txt);
}
static void updateLabels(void) {
    keyText(actual,hotLabel);
    if(bindingFor(SAVE)) {
        keyText(bindingFor(SAVE),saveLabel); lstrcatW(saveLabel,TR(L" 保存",L" to save"));
    } else lstrcpyW(saveLabel,TR(L"编辑后点击保存",L"Click Save when done"));
    InvalidateRect(win,NULL,TRUE); InvalidateRect(edit,NULL,TRUE);
}
/* Acquire a new registration before retiring the old one. On write failure
   only the provisional registration is released. */
static LPCWSTR applyKeys(const Profile *p,BOOL persist) {
    WORD requested=onDemand?0:p->key[0];
    int next=registered;
    if(actual!=requested) {
        next=requested?(registered==1?2:1):0;
        if(next && !RegisterHotKey(win,next,HIBYTE(requested)|MOD_NOREPEAT,LOBYTE(requested)))
            return TR(L"全局快捷键已被占用。请换一个组合，原设置仍有效。",L"Global shortcut in use. Choose another. Your old settings still apply.");
    }
    if(persist && !storeKeys(p)) {
        if(next && next!=registered) UnregisterHotKey(win,next);
        return TR(L"无法写入 prompttap.ini，请检查文件夹权限。",L"Cannot write prompttap.ini. Check permissions.");
    }
    if(registered && registered!=next) UnregisterHotKey(win,registered);
    registered=next; actual=requested; active=*p;
    updateLabels();
    return NULL;
}
static void setupHotkey(void) {
    Profile p;
    if(!readKeys(&p)) {
        defaults(&p);
        error(TR(L"快捷键配置无效，本次使用默认设置。可在“快捷键设置”中重新保存。",L"Invalid shortcut settings. Defaults are active. Save again in Keyboard shortcuts."));
    }
    if(!applyKeys(&p,FALSE)) return;
    WCHAR requested[80],msg[210]; keyText(p.key[0],requested);
    for(int i=0;i<COUNT(legacy);i++) {
        if(ownerOf(&p,legacy[i],0)>=0) continue;
        p.key[0]=legacy[i];
        if(!applyKeys(&p,FALSE)) {
            wsprintfW(msg,TR(L"%s 已被占用，本次使用 %s。可在“快捷键设置”中更换。",L"%s is busy. Using %s for this session. Change it in Keyboard shortcuts."),requested,hotLabel);
            error(msg); return;
        }
    }
    p.key[0]=0; applyKeys(&p,FALSE);
    error(TR(L"快捷键已占用。请从通知区域打开 PromptTap 并更改快捷键。",L"No shortcut available. Use the tray icon to set a different shortcut."));
}
typedef struct { Profile pending; WNDPROC old; int selected; } KeyEditor;
static void keyRow(HWND h,KeyEditor *ed,int i,BOOL replace) {
    HWND listbox=GetDlgItem(h,401);
    WCHAR row[144],key[80]; keyText(ed->pending.key[i],key);
    wsprintfW(row,L"%s\t%s",actionName(i),key);
    if(replace) SendMessageW(listbox,LB_DELETESTRING,i,0);
    SendMessageW(listbox,LB_INSERTSTRING,i,(LPARAM)row);
}
static void keySelection(HWND h,KeyEditor *ed,int row) {
    if(row<0 || row>=NKEYS) return;
    ed->selected=row;
    SendDlgItemMessageW(h,401,LB_SETCURSEL,row,0);
    WCHAR text[80]; keyText(ed->pending.key[row],text);
    SetDlgItemTextW(h,402,actionName(row));
    SetDlgItemTextW(h,403,text);
    SetDlgItemTextW(h,407,row==0 && onDemand?TR(L"仅对常驻模式生效。按需模式由桌面快捷方式管理。",L"On-demand launch uses the Windows desktop shortcut."):L"");
}
static void propose(HWND h,KeyEditor *ed,WORD code) {
    int i=ed->selected;
    LPCWSTR reason=reserved(code,i==0);
    if(reason) { SetDlgItemTextW(h,407,reason); return; }
    int used=ownerOf(&ed->pending,code,i);
    if(used>=0) {
        WCHAR msg[128]; wsprintfW(msg,TR(L"与“%s”冲突。请先清除该项或换一组键。",L"Conflicts with “%s”. Clear it first or choose another shortcut."),actionName(used));
        SetDlgItemTextW(h,407,msg); return;
    }
    ed->pending.key[i]=code;
    int first=(int)SendDlgItemMessageW(h,401,LB_GETTOPINDEX,0,0);
    keyRow(h,ed,i,TRUE); keySelection(h,ed,i);
    SendDlgItemMessageW(h,401,LB_SETTOPINDEX,first,0);
    SendDlgItemMessageW(h,403,EM_SETSEL,0,-1);
}
static LRESULT CALLBACK captureKey(HWND c,UINT m,WPARAM w,LPARAM l) {
    HWND h=GetParent(c);
    KeyEditor *ed=(KeyEditor*)GetWindowLongPtrW(h,DWLP_USER);
    if(m==WM_GETDLGCODE && w!=VK_TAB && w!=VK_ESCAPE) return DLGC_WANTALLKEYS;
    if(m==WM_KEYDOWN || m==WM_SYSKEYDOWN) {
        if(w!=VK_TAB && w!=VK_ESCAPE && w!=VK_CONTROL && w!=VK_SHIFT && w!=VK_MENU &&
            w!=VK_LWIN && w!=VK_RWIN && !(l&(1L<<30))) propose(h,ed,chord((UINT)w));
        return 0;
    }
    if(m==WM_CHAR || m==WM_SYSCHAR) return 0;
    return CallWindowProcW(ed->old,c,m,w,l);
}
static INT_PTR CALLBACK keysProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    KeyEditor *ed=(KeyEditor*)GetWindowLongPtrW(h,DWLP_USER);
    if(m==WM_INITDIALOG) {
        ed=(KeyEditor*)l; SetWindowLongPtrW(h,DWLP_USER,l);
        ed->pending=active;
        SetWindowTextW(h,TR(L"PromptTap  ·  快捷键设置",L"PromptTap  ·  Keyboard shortcuts"));
        SetDlgItemTextW(h,400,TR(L"选择操作，点击右侧按键框或按 Tab，然后按下新组合。",L"Select an action, click the key box or press Tab, then press a shortcut."));
        SetDlgItemTextW(h,404,TR(L"支持 Ctrl、Alt、Shift 组合及功能键。\r\nShift + Enter 保留给换行。",L"Use Ctrl, Alt, Shift or function keys.\r\nShift + Enter inserts a new line."));
        SetDlgItemTextW(h,405,TR(L"清除",L"Clear")); SetDlgItemTextW(h,406,TR(L"恢复此项",L"Restore"));
        SetDlgItemTextW(h,408,TR(L"全部恢复默认",L"Reset all"));
        SetDlgItemTextW(h,IDOK,TR(L"保存",L"Save")); SetDlgItemTextW(h,IDCANCEL,TR(L"取消",L"Cancel"));
        int tab=86;
        SendDlgItemMessageW(h,401,LB_SETTABSTOPS,1,(LPARAM)&tab);
        for(int i=0;i<NKEYS;i++) keyRow(h,ed,i,FALSE);
        keySelection(h,ed,0);
        ed->old=(WNDPROC)SetWindowLongPtrW(GetDlgItem(h,403),GWLP_WNDPROC,(LONG_PTR)captureKey);
        centerDialog(h); return TRUE;
    }
    if(m==WM_COMMAND && ed) {
        int id=LOWORD(w);
        if(id==401 && (HIWORD(w)==LBN_SELCHANGE || HIWORD(w)==LBN_DBLCLK)) {
            keySelection(h,ed,(int)SendDlgItemMessageW(h,401,LB_GETCURSEL,0,0));
            if(HIWORD(w)==LBN_DBLCLK) SetFocus(GetDlgItem(h,403));
            return TRUE;
        }
        if(id==405 || id==406) { propose(h,ed,id==405?0:bindings[ed->selected].initial); return TRUE; }
        if(id==408) {
            defaults(&ed->pending);
            SendDlgItemMessageW(h,401,LB_RESETCONTENT,0,0);
            for(int i=0;i<NKEYS;i++) keyRow(h,ed,i,FALSE);
            keySelection(h,ed,ed->selected); return TRUE;
        }
        if(id==IDOK) {
            LPCWSTR msg=applyKeys(&ed->pending,TRUE);
            if(msg) { keySelection(h,ed,0); SetDlgItemTextW(h,407,msg); return TRUE; }
            updateTray(FALSE);
        }
        if(id==IDOK || id==IDCANCEL) { EndDialog(h,id); return TRUE; }
    }
    return FALSE;
}
static void editKeys(void) {
    KeyEditor ed={0};
    if(DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(103),win,keysProc,(LPARAM)&ed)==-1)
        error(TR(L"无法打开快捷键设置。",L"Could not open keyboard shortcuts."));
}
