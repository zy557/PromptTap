#define WHITE RGB(255,255,255)
#define PAPER RGB(247,248,247)
#define INK RGB(24,27,28)
#define MUTED RGB(100,106,106)
#define LINE RGB(228,231,229)
#define TEAL RGB(49,94,32)
#define MINT RGB(227,247,195)
#define KEY RGB(235,238,235)
#define GRAY RGB(129,145,152)
#define DANGER RGB(174,54,48)
#define P(n) MulDiv((n),dpi,96)
#define SM 0
#define NORMAL 1
#define BOLD 2
#define BODYFONT 3
#define TITLE 4
#define SYMBOL 5
#define SMALLBOLD 6
#define COUNT(a) (int)(sizeof(a)/sizeof((a)[0]))
enum { SEARCH=10, LIST, EDITOR, NEW, MORE, CLOSEX, FOLDER, DELETEBTN, SAVE, COPYBTN, CLEARBTN,
       FILTERBTN, CATEGORY, PINBTN, TEMPLATEBTN, ACTIONS, TITLEEDIT, LANGBTN };
static HWND query, list, edit, hover, titleEdit;
enum { ALL, PINNED, TEMPLATES, UNFILED, CUSTOM };
static int view;
static WCHAR groupName[GROUPLEN+1];
static Meta draft;
static BOOL pasteDefault;
static LPCWSTR viewName(void) {
    LPCWSTR labels[]={TR(L"全部分类",L"All categories"),TR(L"已置顶",L"Pinned"),TR(L"模板",L"Templates"),TR(L"未分类",L"Unfiled"),groupName};
    return labels[view];
}
static HFONT fonts[7];
static HBRUSH white, paper;
static HICON logo;
static int width,height,side,dpi=96;
static BOOL dirty,setting,creating,onDemand;
static WNDPROC origButton,origEdit;
static WCHAR hotLabel[80],saveLabel[96];
static LPCWSTR keyLabel(void) { return onDemand ? TR(L"按需模式",L"On demand") : hotLabel; }
static HWND child(int id) { return GetDlgItem(win,id); }
static void fill(HDC dc, RECT r, COLORREF c) {
    SetDCBrushColor(dc,c); FillRect(dc,&r,GetStockObject(DC_BRUSH));
}
static void box(HDC dc,RECT r,int radius,COLORREF bg,COLORREF stroke) {
    SelectObject(dc,GetStockObject(DC_BRUSH)); SetDCBrushColor(dc,bg);
    SelectObject(dc,GetStockObject(DC_PEN)); SetDCPenColor(dc,stroke);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,radius*2,radius*2);
}
static void label(HDC dc, LPCWSTR s, RECT r, int font, COLORREF color, UINT align) {
    SelectObject(dc,fonts[font]); SetTextColor(dc,color); SetBkMode(dc,TRANSPARENT);
    DrawTextW(dc,s,-1,&r,align|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
}
static void glyph(HDC dc,LPCWSTR s,int x,int y,COLORREF c) {
    label(dc,s,(RECT){x-P(12),y-P(12),x+P(12),y+P(12)},SYMBOL,c,DT_CENTER);
}
static void makeFonts(void) {
    int sizes[]={12,14,14,16,20,15,12};
    for(int i=0;i<COUNT(fonts);i++) {
        if(fonts[i]) DeleteObject(fonts[i]);
        fonts[i]=CreateFontW(-P(sizes[i]),0,0,0,(i==TITLE||i==BOLD||i==SMALLBOLD)?FW_BOLD:FW_NORMAL,
            FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,
            i==SYMBOL?L"Segoe MDL2 Assets":i==TITLE?L"Segoe UI":L"Microsoft YaHei UI");
    }
    SendMessageW(query,WM_SETFONT,(WPARAM)fonts[NORMAL],TRUE);
    SendMessageW(edit,WM_SETFONT,(WPARAM)fonts[BODYFONT],TRUE);
    SendMessageW(titleEdit,WM_SETFONT,(WPARAM)fonts[BOLD],TRUE);
    SendMessageW(list,WM_SETFONT,(WPARAM)fonts[NORMAL],TRUE);
    SendMessageW(list,LB_SETITEMHEIGHT,0,P(42));
}
static void pos(int id,int x,int y,int w,int h) {
    MoveWindow(child(id),x,y,w,h,TRUE);
}
static void updateScroll(void) {
    if(!edit) return;
    RECT r; GetClientRect(edit,&r);
    HDC dc=GetDC(edit); HGDIOBJ old=SelectObject(dc,fonts[BODYFONT]);
    TEXTMETRICW m; GetTextMetricsW(dc,&m); SelectObject(dc,old); ReleaseDC(edit,dc);
    BOOL needed=SendMessageW(edit,EM_GETLINECOUNT,0,0)*m.tmHeight>r.bottom;
    if(needed!=!!(GetWindowLongW(edit,GWL_STYLE)&WS_VSCROLL)) ShowScrollBar(edit,SB_VERT,needed);
}
static void layout(void) {
    RECT r; GetClientRect(win,&r);
    width=r.right; height=r.bottom;
    side=max(P(258),min(P(382),width*35/100));
    pos(LANGBTN,width-P(252),P(12),P(50),P(34));
    pos(NEW,width-P(192),P(12),P(85),P(34));
    pos(MORE,width-P(92),P(12),P(34),P(34));
    pos(CLOSEX,width-P(50),P(12),P(34),P(34));
    pos(SEARCH,P(46),P(84),side-P(95),P(23));
    pos(CLEARBTN,side-P(44),P(82),P(24),P(24));
    pos(FILTERBTN,P(15),P(121),side-P(77),P(32));
    pos(LIST,P(10),P(159),side-P(20),height-P(219));
    pos(FOLDER,P(12),height-P(49),P(112),P(34));
    pos(TITLEEDIT,side+P(26),P(81),width-side-P(207),P(24));
    pos(CATEGORY,width-P(172),P(75),P(113),P(32));
    pos(PINBTN,width-P(53),P(75),P(32),P(32));
    pos(EDITOR,side+P(26),P(132),width-side-P(45),height-P(212));
    pos(DELETEBTN,side+P(14),height-P(53),P(77),P(36));
    pos(TEMPLATEBTN,side+P(95),height-P(53),P(116),P(36));
    pos(SAVE,width-P(238),height-P(54),P(60),P(38));
    pos(COPYBTN,width-P(171),height-P(54),P(114),P(38));
    pos(ACTIONS,width-P(54),height-P(54),P(32),P(38));
    updateScroll();
    InvalidateRect(win,NULL,TRUE);
}
static void prettyTime(FILETIME time,LPWSTR buf) {
    SYSTEMTIME st,now;
    FILETIME local;
    GetLocalTime(&now);
    FileTimeToLocalFileTime(&time,&local); FileTimeToSystemTime(&local,&st);
    if(st.wYear!=now.wYear) wsprintfW(buf,L"%04d/%02d",st.wYear,st.wMonth);
    else if(st.wMonth!=now.wMonth || st.wDay!=now.wDay) wsprintfW(buf,L"%02d/%02d",st.wMonth,st.wDay);
    else wsprintfW(buf,L"%02d:%02d",st.wHour,st.wMinute);
}
static void row(DRAWITEMSTRUCT *d) {
    if(d->itemID>=(UINT)shown) return;
    Entry *e=hits[d->itemID]; RECT r=d->rcItem;
    HDC dc=d->hDC;
    BOOL on=(d->itemState&ODS_SELECTED)!=0;
    fill(dc,r,PAPER);
    if(on) {
        RECT b=r; InflateRect(&b,-P(1),-P(1));
        box(dc,b,P(7),MINT,(d->itemState&ODS_FOCUS)?RGB(126,167,88):MINT);
    }
    WCHAR tm[32];
    prettyTime(e->time,tm);
    int l=r.left+P(13),t=r.top,b=r.right-P(12);
    if(e->meta.pin || e->meta.tmpl) {
        glyph(dc,e->meta.pin?L"\xe840":L"\xe943",l+P(7),(t+r.bottom)/2,TEAL); l+=P(24);
    }
    label(dc,e->head,(RECT){l,t,b-P(54),r.bottom},on?BOLD:NORMAL,INK,0);
    label(dc,tm,(RECT){b-P(54),t,b,r.bottom},SM,on?TEAL:MUTED,DT_RIGHT);
}
static void button(DRAWITEMSTRUCT *d) {
    int id=d->CtlID; HDC dc=d->hDC;
    RECT r=d->rcItem;
    BOOL down=d->itemState&ODS_SELECTED, focus=d->itemState&ODS_FOCUS;
    BOOL over=hover==d->hwndItem || down;
    BOOL off=(d->itemState&ODS_DISABLED)!=0;
    COLORREF base=(id==FOLDER || id==FILTERBTN)?PAPER:WHITE;
    COLORREF bg=over&&!off?KEY:base,fg=off?GRAY:MUTED,edge;
    fill(dc,r,base);
    if(id==COPYBTN || id==ACTIONS) {
        bg=off?KEY:down?RGB(159,213,63):over?RGB(181,240,64):RGB(196,249,86);
        fg=off?GRAY:INK;
    } else if((id==PINBTN && draft.pin) || (id==TEMPLATEBTN && draft.tmpl) ||
            (id==FILTERBTN && view!=ALL) || (id==CATEGORY && *draft.group)) {
        bg=MINT; fg=TEAL;
    } else if(id==NEW || id==CATEGORY) {
        bg=over?KEY:PAPER; fg=INK;
    } else if(id==DELETEBTN && over) {
        bg=RGB(255,238,236); fg=DANGER;
    } else if(id==SAVE && !off) fg=INK;
    edge=id==SAVE?LINE:bg;
    box(dc,r,P(7),bg,focus?INK:edge);
    int cx=r.right/2,cy=r.bottom/2;
    if(id==FILTERBTN || id==CATEGORY || id==TEMPLATEBTN) {
        LPCWSTR s=id==FILTERBTN?viewName():id==CATEGORY?(*draft.group?draft.group:TR(L"未分类",L"Unfiled")):
            (draft.tmpl?TR(L"模板已开",L"Template on"):TR(L"模板",L"Template"));
        int type=id==FILTERBTN?BOLD:(english && id==TEMPLATEBTN && draft.tmpl)?SMALLBOLD:NORMAL;
        label(dc,s,(RECT){P(10),0,r.right-P(27),r.bottom},type,fg,0);
        glyph(dc,L"\xe70d",r.right-P(15),cy,fg);
    } else if(id==PINBTN || id==ACTIONS) {
        glyph(dc,id==ACTIONS?L"\xe70d":draft.pin?L"\xe77a":L"\xe718",cx,cy,fg);
    } else if(id==MORE || id==CLOSEX || id==CLEARBTN) {
        glyph(dc,id==MORE?L"\xe712":L"\xe711",cx,cy,fg);
    } else if(id==LANGBTN) {
        label(dc,TR(L"EN",L"中文"),r,SMALLBOLD,TEAL,DT_CENTER);
    } else if(id==NEW) {
        glyph(dc,L"\xe710",P(22),cy,fg);
        label(dc,TR(L"新建",L"New"),(RECT){P(40),0,r.right,r.bottom},NORMAL,fg,0);
    } else if(id==SAVE) {
        label(dc,TR(L"保存",L"Save"),r,NORMAL,fg,DT_CENTER);
    } else if(id==COPYBTN) {
        if(dirty) label(dc,pasteDefault?TR(L"保存并粘贴",L"Save + paste"):TR(L"保存并复制",L"Save + copy"),r,BOLD,fg,DT_CENTER);
        else {
            label(dc,pasteDefault?TR(L"粘贴",L"Paste"):TR(L"复制",L"Copy"),(RECT){P(18),0,r.right,r.bottom},BOLD,fg,0);
            glyph(dc,L"\xe751",P(88),cy,fg);
        }
    } else {
        glyph(dc,id==FOLDER?L"\xe8da":L"\xe74d",P(18),cy,fg);
        r.left+=P(34);
        label(dc,id==DELETEBTN?TR(L"删除",L"Delete"):TR(L"打开词库",L"Library"),r,
            english && id==DELETEBTN?SM:NORMAL,fg,0);
    }
}
static void background(HDC dc) {
    int w=width,h=height,a=side;
    fill(dc,(RECT){0,0,w,h},WHITE);
    fill(dc,(RECT){0,P(58),a,h},PAPER);
    fill(dc,(RECT){a,P(58),a+1,h},LINE);
    fill(dc,(RECT){0,P(58)-1,w,P(58)},LINE);
    DrawIconEx(dc,P(20),P(15),logo,P(28),P(28),0,NULL,DI_NORMAL);
    label(dc,L"PromptTap",(RECT){P(58),0,P(180),P(57)},TITLE,INK,0);
    label(dc,keyLabel(),(RECT){P(184),0,P(388),P(58)},SM,MUTED,0);
    box(dc,(RECT){P(15),P(76),a-P(15),P(114)},P(8),WHITE,GetFocus()==query?RGB(84,98,76):LINE);
    glyph(dc,L"\xe721",P(32),P(95),MUTED);
    WCHAR buf[120];
    wsprintfW(buf,L"%d",shown);
    label(dc,buf,(RECT){a-P(61),P(120),a-P(22),P(153)},SM,MUTED,DT_RIGHT);
    if(skipped) {
        wsprintfW(buf,TR(L"跳过 %d 个文件",L"Skipped %d"),skipped);
        label(dc,buf,(RECT){P(130),h-P(49),a-P(17),h-P(15)},SM,DANGER,DT_RIGHT);
    }
    fill(dc,(RECT){a+P(24),P(116),w-P(24),P(116)+1},LINE);
    if(!shown) {
        int y=(h+P(91))/2;
        label(dc,total?TR(L"没有匹配的提示词",L"No matches"):TR(L"还没有提示词",L"No prompts yet"),(RECT){0,y-P(16),a,y+P(16)},NORMAL,MUTED,DT_CENTER);
    }
    fill(dc,(RECT){a+P(24),h-P(70),w-P(24),h-P(70)+1},LINE);
    if(dirty) label(dc,TR(L"未保存",L"Unsaved"),(RECT){a+P(24),h-P(54),a+P(90),h-P(16)},SM,MUTED,0);
}
static LRESULT CALLBACK buttonProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    if(m==WM_MOUSEMOVE && hover!=h) {
        TRACKMOUSEEVENT tr={sizeof(tr),TME_LEAVE,h,0}; TrackMouseEvent(&tr);
        hover=h; InvalidateRect(h,NULL,FALSE);
    }
    if(m==WM_MOUSELEAVE && hover==h) { hover=NULL; InvalidateRect(h,NULL,FALSE); }
    return CallWindowProcW(origButton,h,m,w,l);
}
static LRESULT CALLBACK editProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    LRESULT result=CallWindowProcW(origEdit,h,m,w,l);
    if(m==WM_PAINT && !GetWindowTextLengthW(h)) {
        HDC dc=GetDC(h); RECT r; GetClientRect(h,&r);
        r.left=P(2); r.bottom=P(25);
        label(dc,TR(L"输入或粘贴提示词…",L"Type or paste a prompt…"),r,BODYFONT,GRAY,0);
        OffsetRect(&r,0,P(36));
        label(dc,saveLabel,r,NORMAL,MUTED,0);
        ReleaseDC(h,dc);
    }
    return result;
}
static HWND control(LPCWSTR cls,LPCWSTR text,DWORD style,int id) {
    return CreateWindowExW(0,cls,text,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,0,0,10,10,win,
        (HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
}
static void createUI(void) {
    dpi=GetDpiForWindow(win);
    white=CreateSolidBrush(WHITE); paper=CreateSolidBrush(PAPER);
    query=control(L"EDIT",L"",ES_AUTOHSCROLL,SEARCH);
    SendMessageW(query,EM_SETLIMITTEXT,255,0);
    list=control(L"LISTBOX",L"",LBS_NOTIFY|LBS_NODATA|LBS_OWNERDRAWFIXED|LBS_NOINTEGRALHEIGHT|WS_VSCROLL,LIST);
    titleEdit=control(L"EDIT",L"",ES_AUTOHSCROLL,TITLEEDIT);
    SendMessageW(titleEdit,EM_SETLIMITTEXT,TITLELEN,0);
    edit=control(L"EDIT",L"",ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|WS_VSCROLL,EDITOR);
    SendMessageW(edit,EM_SETLIMITTEXT,MAXCHARS,0);
    origEdit=(WNDPROC)SetWindowLongPtrW(edit,GWLP_WNDPROC,(LONG_PTR)editProc);
    for(int i=NEW;i<=LANGBTN;i++) {
        if(i==TITLEEDIT) continue;
        HWND b=control(L"BUTTON",L"",BS_OWNERDRAW,i);
        origButton=(WNDPROC)SetWindowLongPtrW(b,GWLP_WNDPROC,(LONG_PTR)buttonProc);
    }
    makeFonts();
    layout();
}
static void translateControls(void) {
    SendMessageW(query,EM_SETCUEBANNER,TRUE,(LPARAM)TR(L"搜索正文、标题或首字母",L"Search prompts"));
    SendMessageW(titleEdit,EM_SETCUEBANNER,TRUE,(LPARAM)TR(L"标题（选填，不复制）",L"Title (optional, excluded from copy)"));
    LPCWSTR names[]={ TR(L"新建",L"New"),TR(L"更多选项",L"More options"),TR(L"收起",L"Hide"),TR(L"打开词库",L"Open folder"),TR(L"删除",L"Delete"),TR(L"保存",L"Save"),TR(L"使用提示词",L"Use prompt"),TR(L"清空搜索",L"Clear search"),
        TR(L"筛选分类",L"Filter categories"),TR(L"设置分类",L"Set category"),TR(L"置顶或取消置顶",L"Pin or unpin"),TR(L"模板与变量",L"Template options"),TR(L"复制与粘贴选项",L"Copy and paste options") };
    for(int i=0;i<COUNT(names);i++) SetWindowTextW(child(NEW+i),names[i]);
    SetWindowTextW(child(LANGBTN),TR(L"English",L"简体中文"));
}
