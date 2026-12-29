/* Static library. Only an explicit selection creates an editable draft. */
static int exampleIndex(HWND h) {
    HWND box=GetDlgItem(h,422);
    int row=(int)SendMessageW(box,LB_GETCURSEL,0,0);
    return row<0?-1:(int)SendMessageW(box,LB_GETITEMDATA,row,0);
}
static void previewExample(HWND h) {
    int i=exampleIndex(h);
    BOOL ok=i>=0 && i<EXAMPLE_COUNT;
    EnableWindow(GetDlgItem(h,IDOK),ok);
    if(!ok) {
        SetDlgItemTextW(h,423,TR(L"未找到模板",L"No matching templates"));
        SetDlgItemTextW(h,424,TR(L"试试其他关键词，或选择“全部分类”。",L"Try another keyword or select All categories."));
        SetDlgItemTextW(h,425,L"");
        return;
    }
    const Example *s=examples+i;
    WCHAR label[128]; wsprintfW(label,L"%s  ·  %s",s->name,s->group);
    SetDlgItemTextW(h,423,label); SetDlgItemTextW(h,424,s->text);
    SetDlgItemTextW(h,425,s->source?s->source:TR(L"PromptTap · 内置示例",L"PromptTap · Built-in template"));
}
static BOOL matchExample(const Example *s,LPCWSTR q) {
    WCHAR initials[80]; int j=0;
    for(int i=0;s->name[i] && j<COUNT(initials)-1;i++) {
        WCHAR c=initial(s->name[i]); if(c>32) initials[j++]=c;
    }
    initials[j]=0;
    for(q=skipSpace(q);*q;q=skipSpace(q)) {
        WCHAR word[128]; int n=0;
        while(*q>32 && *q!=0x3000 && n<COUNT(word)-1) word[n++]=*q++;
        word[n]=0;
        if(!contains(s->name,word) && !contains(s->group,word) && !contains(s->text,word) &&
           !(s->source && contains(s->source,word)) && !(n>1 && contains(initials,word))) return FALSE;
    }
    return TRUE;
}
static void filterExamples(HWND h) {
    WCHAR q[128],group[GROUPLEN+1]={0},label[80];
    HWND box=GetDlgItem(h,422);
    GetDlgItemTextW(h,420,q,COUNT(q));
    if(SendDlgItemMessageW(h,421,CB_GETCURSEL,0,0)>0)
        GetDlgItemTextW(h,421,group,COUNT(group));
    SendMessageW(box,LB_RESETCONTENT,0,0);
    for(int i=0;i<EXAMPLE_COUNT;i++) {
        const Example *s=examples+i;
        if((*group && !equal(group,s->group)) || !matchExample(s,q)) continue;
        LRESULT row=SendMessageW(box,LB_ADDSTRING,0,(LPARAM)s->name);
        if(row>=0) SendMessageW(box,LB_SETITEMDATA,row,i);
    }
    int n=(int)SendMessageW(box,LB_GETCOUNT,0,0);
    if(n>0) SendMessageW(box,LB_SETCURSEL,0,0);
    wsprintfW(label,TR(L"%d / %d  ·  保存草稿后才会加入词库",L"%d / %d  ·  Save a draft to add it to your library"),n,EXAMPLE_COUNT);
    SetDlgItemTextW(h,426,label);
    previewExample(h);
}
static LRESULT CALLBACK gallerySearch(HWND c,UINT m,WPARAM w,LPARAM l) {
    HWND h=GetParent(c);
    if(w==VK_UP || w==VK_DOWN) {
        if(m==WM_GETDLGCODE) return DLGC_WANTMESSAGE;
        if(m==WM_KEYDOWN) {
            HWND box=GetDlgItem(h,422);
            int row=(int)SendMessageW(box,LB_GETCURSEL,0,0);
            int n=(int)SendMessageW(box,LB_GETCOUNT,0,0);
            if(n>0) {
                row+=w==VK_UP?-1:1;
                SendMessageW(box,LB_SETCURSEL,max(0,min(row,n-1)),0);
                previewExample(h);
            }
            return 0;
        }
    }
    return CallWindowProcW((WNDPROC)GetWindowLongPtrW(h,DWLP_USER),c,m,w,l);
}
static INT_PTR CALLBACK galleryProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    (void)l;
    if(m==WM_INITDIALOG) {
        SetWindowTextW(h,TR(L"PromptTap  ·  模板库",L"PromptTap  ·  Templates"));
        SetDlgItemTextW(h,IDOK,TR(L"用此模板新建",L"Use template"));
        SetDlgItemTextW(h,IDCANCEL,TR(L"取消",L"Cancel"));
        HWND search=GetDlgItem(h,420),combo=GetDlgItem(h,421);
        SendMessageW(search,EM_SETLIMITTEXT,127,0);
        SendMessageW(search,EM_SETCUEBANNER,TRUE,(LPARAM)TR(L"搜索标题、正文或来源",L"Search by title, text or source"));
        SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)TR(L"全部分类",L"All categories"));
        for(int i=0;i<EXAMPLE_COUNT;i++) {
            LPARAM name=(LPARAM)examples[i].group;
            if(SendMessageW(combo,CB_FINDSTRINGEXACT,-1,name)==CB_ERR)
                SendMessageW(combo,CB_ADDSTRING,0,name);
        }
        SendMessageW(combo,CB_SETCURSEL,0,0);
        SetWindowLongPtrW(h,DWLP_USER,SetWindowLongPtrW(search,GWLP_WNDPROC,(LONG_PTR)gallerySearch));
        filterExamples(h); centerDialog(h); return TRUE;
    }
    if(m==WM_CLOSE || (m==WM_COMMAND && LOWORD(w)==IDCANCEL)) {
        EndDialog(h,0); return TRUE;
    }
    if(m==WM_COMMAND) {
        int id=LOWORD(w),note=HIWORD(w);
        if((id==420 && note==EN_CHANGE) || (id==421 && note==CBN_SELCHANGE)) {
            filterExamples(h); return TRUE;
        }
        if(id==422 && note==LBN_SELCHANGE) { previewExample(h); return TRUE; }
        if(id==IDOK || (id==422 && note==LBN_DBLCLK)) {
            int i=exampleIndex(h);
            if(i>=0 && i<EXAMPLE_COUNT) EndDialog(h,i+1);
            return TRUE;
        }
    }
    return FALSE;
}
static void openGallery(void) {
    INT_PTR pick=DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(104),win,galleryProc,0);
    if(pick>0 && pick<=EXAMPLE_COUNT) beginDraft(CMD_GALLERY,&examples[pick-1]);
    if(pick<0) error(TR(L"无法打开模板库。",L"Could not open templates."));
}
