/* Parse the template once. Clipboard data and field values are always literal. */
#define MAX_FIELDS 8
#define MAX_TOKENS 4096
#define OUTPUT_LIMIT (2*MAXCHARS)
enum { CLIP=MAX_FIELDS, DATEPART, CLOCKPART, BOTH, CURSOR, PARTS };
typedef struct { int start,end,kind; } Token;
typedef struct {
    LPCWSTR text;
    int count,fields,back;
    BOOL paste,needsClip,updating,valid;
    Token *tokens;
    WCHAR names[MAX_FIELDS][49],values[MAX_FIELDS][257];
    WCHAR date[16],time[16],stamp[32];
    LPWSTR clip,result;
} Plan;
static BOOL prefix(LPCWSTR s,LPCWSTR pattern) {
    return !_wcsnicmp(s,pattern,lstrlenW(pattern));
}
static LPCWSTR parseTemplate(Plan *p) {
    LPCWSTR s=p->text;
    static LPCWSTR patterns[]={L"{clipboard}",L"{date}",L"{time}",L"{datetime}",L"{cursor}",L"[[Clipboard]]"};
    BOOL cursor=FALSE;
    for(int i=0;s[i];) {
        int end=i,kind=-1;
        if(s[i]!='{' && s[i]!='[') { i++; continue; }
        if(prefix(s+i,L"[[Input=")) {
            int split=-1;
            end=i+8;
            while(s[end] && s[end]!='\r' && s[end]!='\n' && !(s[end]==']' && s[end+1]==']')) {
                if(s[end]=='|' && split<0) split=end;
                end++;
            }
            if(s[end]!=']') return TR(L"输入变量缺少 ]]，请检查模板。",L"Missing ]] in an input field. Check the template.");
            int n=(split<0?end:split)-i-8;
            if(n<=0 || n>48 || (split>=0 && end-split>257)) return TR(L"变量名称限 1 到 48 个字符，默认值限 256 个字符。",L"Field names must be 1–48 characters. Defaults can contain up to 256 characters.");
            WCHAR key[49]; lstrcpynW(key,s+i+8,n+1); trim(key);
            if(!*key) return TR(L"请填写变量名称。",L"Enter a field name.");
            for(kind=0;kind<p->fields;kind++) if(equal(key,p->names[kind])) break;
            if(kind==p->fields) {
                if(kind>=MAX_FIELDS) return TR(L"每个模板最多可设置 8 个不同的输入项。",L"Use at most 8 different fields per template.");
                p->fields++; lstrcpyW(p->names[kind],key);
                if(split>=0) lstrcpynW(p->values[kind],s+split+1,end-split);
            }
            end+=2;
        } else {
            for(int j=0;j<COUNT(patterns);j++) if(prefix(s+i,patterns[j])) {
                kind=j==5?CLIP:CLIP+j;
                end=i+lstrlenW(patterns[j]); break;
            }
            if(kind<0) { i++; continue; }
            if(kind==CLIP) p->needsClip=TRUE;
            if(kind==CURSOR) {
                if(cursor) return TR(L"每个模板只能有一个 {cursor}。",L"Use only one {cursor} per template.");
                cursor=TRUE;
            }
        }
        if(p->count==MAX_TOKENS) return TR(L"模板中的占位符过多。",L"Too many placeholders in this template.");
        p->tokens[p->count++]=(Token){i,end,kind};
        i=end;
    }
    return NULL;
}
static LPWSTR textClipboard(void) {
    LPWSTR s=NULL;
    if(!OpenClipboard(win)) return NULL;
    HANDLE data=GetClipboardData(CF_UNICODETEXT);
    if(data) {
        LPCWSTR src=GlobalLock(data);
        if(src) {
            SIZE_T limit=min(GlobalSize(data)/2,(SIZE_T)MAXCHARS+1),len=0;
            while(len<limit && src[len]) ++len;
            if(len && len<limit) { s=alloc((len+1)*2); CopyMemory(s,src,len*2); }
            GlobalUnlock(data);
        }
    }
    CloseClipboard();
    return s;
}
static BOOL expandTemplate(Plan *p) {
    LPCWSTR parts[PARTS]={0};
    int lens[PARTS]={0};
    for(int i=0;i<p->fields;i++) parts[i]=p->values[i];
    parts[CLIP]=p->clip; parts[DATEPART]=p->date; parts[CLOCKPART]=p->time;
    parts[BOTH]=p->stamp; parts[CURSOR]=L"";
    for(int i=0;i<PARTS;i++) if(parts[i]) lens[i]=lstrlenW(parts[i]);
    release(p->result); p->result=NULL; p->back=0;
    int len=lstrlenW(p->text);
    for(int i=0;i<p->count;i++) {
        Token t=p->tokens[i];
        len+=lens[t.kind]-(t.end-t.start);
        if(len>OUTPUT_LIMIT) return FALSE;
    }
    p->result=alloc((len+1)*2);
    int last=0,pos=0,caret=-1;
    for(int i=0;i<p->count;i++) {
        Token t=p->tokens[i];
        CopyMemory(p->result+pos,p->text+last,(t.start-last)*2); pos+=t.start-last;
        if(t.kind==CURSOR) caret=pos;
        CopyMemory(p->result+pos,parts[t.kind],lens[t.kind]*2);
        pos+=lens[t.kind]; last=t.end;
    }
    lstrcpyW(p->result+pos,p->text+last);
    if(caret>=0 && p->paste) for(int i=caret;i<len;i++) {
        WCHAR c=p->result[i];
        if((c=='\r' && p->result[i+1]=='\n') || (c>=0xdc00 && c<=0xdfff)) continue;
        if(++p->back>256) break;
    }
    return TRUE;
}
static void preview(HWND h,Plan *p) {
    BOOL filled=TRUE;
    for(int i=0;i<p->fields;i++) {
        GetDlgItemTextW(h,320+i,p->values[i],257);
        if(!*skipSpace(p->values[i])) filled=FALSE;
    }
    BOOL ok=expandTemplate(p);
    SetDlgItemTextW(h,311,ok?p->result:TR(L"展开后超过 200 万字符，请缩短内容。",L"The result exceeds two million characters. Shorten the input."));
    SetDlgItemTextW(h,310,!filled?TR(L"请填写所有变量",L"Fill in all fields"):p->back>256?TR(L"光标后超过 256 字符，将停留在末尾",L"More than 256 characters follow the cursor. Caret will stay at the end."):
        p->needsClip?TR(L"预览 · 已包含剪贴板文本，请确认内容",L"Preview · Check the included clipboard text"):TR(L"预览 · 填写的内容只用于本次",L"Preview · Values apply only to this use"));
    p->valid=ok && filled && *skipSpace(p->result);
    EnableWindow(GetDlgItem(h,IDOK),p->valid);
}
static void centerDialog(HWND h) {
    RECT a,b; GetWindowRect(win,&a); GetWindowRect(h,&b);
    MONITORINFO info={sizeof(info)};
    GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&info);
    int w=b.right-b.left,k=b.bottom-b.top;
    SetWindowPos(h,NULL,max(info.rcWork.left,min((a.left+a.right-w)/2,info.rcWork.right-w)),
        max(info.rcWork.top,min((a.top+a.bottom-k)/2,info.rcWork.bottom-k)),0,0,SWP_NOSIZE|SWP_NOZORDER);
}
static INT_PTR CALLBACK formProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    Plan *p=(Plan*)GetWindowLongPtrW(h,DWLP_USER);
    if(m==WM_INITDIALOG) {
        p=(Plan*)l; SetWindowLongPtrW(h,DWLP_USER,l);
        p->updating=TRUE;
        SetWindowTextW(h,TR(L"PromptTap  ·  使用模板",L"PromptTap  ·  Use template"));
        SetDlgItemTextW(h,IDOK,p->paste?TR(L"确认并粘贴",L"Paste"):TR(L"确认并复制",L"Copy"));
        SetDlgItemTextW(h,IDCANCEL,TR(L"取消",L"Cancel"));
        SendDlgItemMessageW(h,311,EM_SETLIMITTEXT,OUTPUT_LIMIT,0);
        int rows=(p->fields+1)/2;
        RECT units={0,0,0,rows*39}; MapDialogRect(h,&units);
        RECT wnd; GetWindowRect(h,&wnd);
        MONITORINFO info={sizeof(info)};
        GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&info);
        int shrink=max(0,wnd.bottom-wnd.top+units.bottom-(info.rcWork.bottom-info.rcWork.top-10));
        RECT content; GetWindowRect(GetDlgItem(h,311),&content);
        shrink=min(shrink,max(0,content.bottom-content.top-MulDiv(42,GetDpiForWindow(h),96)));
        int extra=units.bottom-shrink;
        SetWindowPos(h,NULL,0,0,wnd.right-wnd.left,wnd.bottom-wnd.top+extra,SWP_NOMOVE|SWP_NOZORDER);
        int ids[]={310,311,IDOK,IDCANCEL};
        for(int i=0;i<4;i++) {
            HWND item=GetDlgItem(h,ids[i]); RECT r;
            GetWindowRect(item,&r); MapWindowPoints(NULL,h,(POINT*)&r,2);
            MoveWindow(item,r.left,r.top+(i<2?units.bottom:extra),r.right-r.left,
                r.bottom-r.top-(i==1?shrink:0),TRUE);
        }
        for(int i=0;i<p->fields;i++) {
            int x=12+(i%2)*165,y=8+39*(i/2),wide=p->fields==1?322:157;
            for(int field=0;field<2;field++) {
                RECT r={x,y+(field?14:0),x+wide,y+(field?34:14)}; MapDialogRect(h,&r);
                HWND c=CreateWindowExW(field?WS_EX_CLIENTEDGE:0,field?L"EDIT":L"STATIC",
                    field?p->values[i]:p->names[i],WS_CHILD|WS_VISIBLE|
                    (field?WS_TABSTOP|ES_AUTOHSCROLL:SS_NOPREFIX|SS_ENDELLIPSIS),
                    r.left,r.top,r.right-r.left,r.bottom-r.top,h,(HMENU)(INT_PTR)((field?320:340)+i),
                    GetModuleHandleW(NULL),NULL);
                SendMessageW(c,WM_SETFONT,SendMessageW(h,WM_GETFONT,0,0),TRUE);
                if(field) SendMessageW(c,EM_SETLIMITTEXT,256,0);
            }
        }
        /* Native tab order: inputs, confirm, cancel, then the scrollable preview. */
        SetWindowPos(GetDlgItem(h,IDOK),HWND_BOTTOM,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);
        SetWindowPos(GetDlgItem(h,IDCANCEL),HWND_BOTTOM,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE);
        centerDialog(h); p->updating=FALSE; preview(h,p);
        HWND first=GetDlgItem(h,p->fields?320:IDOK); SetFocus(first);
        if(p->fields) SendMessageW(first,EM_SETSEL,0,-1);
        return FALSE;
    }
    if(m==WM_COMMAND && p) {
        int id=LOWORD(w);
        if(id>=320 && id<320+p->fields && HIWORD(w)==EN_CHANGE && !p->updating) {
            KillTimer(h,12); SetTimer(h,12,100,NULL); return TRUE;
        }
        if(id==IDCANCEL) { EndDialog(h,IDCANCEL); return TRUE; }
        if(id==IDOK) {
            preview(h,p);
            if(p->valid) EndDialog(h,IDOK);
            return TRUE;
        }
    }
    if(m==WM_TIMER && w==12) { KillTimer(h,12); preview(h,p); return TRUE; }
    return FALSE;
}
static LPWSTR runTemplate(LPCWSTR text,BOOL paste,int *back) {
    Plan *p=alloc(sizeof(*p));
    p->tokens=alloc(MAX_TOKENS*sizeof(Token)); p->text=text; p->paste=paste;
    LPCWSTR err=parseTemplate(p);
    LPWSTR result=NULL;
    if(!err && p->needsClip && !(p->clip=textClipboard()))
        err=TR(L"请先复制一段纯文本（最多 100 万字符），再使用这个模板。",L"Copy up to one million characters of plain text before using this template.");
    if(err) error(err);
    else {
        SYSTEMTIME t; GetLocalTime(&t);
        wsprintfW(p->date,L"%04d-%02d-%02d",t.wYear,t.wMonth,t.wDay);
        wsprintfW(p->time,L"%02d:%02d",t.wHour,t.wMinute);
        wsprintfW(p->stamp,L"%s %s",p->date,p->time);
        INT_PTR ok=DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(102),win,formProc,(LPARAM)p);
        if(ok==IDOK) {
            result=p->result; p->result=NULL;
            *back=p->back<=256?p->back:0;
        } else if(ok==-1) error(TR(L"无法打开模板预览。",L"Could not open the template preview."));
    }
    release(p->result); release(p->clip); release(p->tokens); release(p);
    return result;
}
