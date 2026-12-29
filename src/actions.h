/* Menus use standard Windows keyboard navigation. Example prompts are unsaved drafts. */
typedef struct { LPCWSTR name,group,text,source; } Example;
static const Example examplesZh[]={
    {L"论文精读",L"论文阅读",
     L"请用[[Input=语言|中文]]梳理下文，回答以下问题。\r\n\r\n"
     L"1. 作者试图解决什么问题？相对于已有方法做了什么改变？\r\n"
     L"2. 哪些实验支持主要结论？列出数据集、基线和指标。\r\n"
     L"3. 还有哪些条件未经验证？\r\n\r\n"
     L"请区分原文事实和你的推断。找不到依据时写“材料未提供”。\r\n\r\n{clipboard}"},
    {L"模拟审稿",L"论文审稿",
     L"请从[[Input=投稿会议|WWW]]审稿人的角度评估下文，重点看[[Input=关注点|创新性和实验设计]]。\r\n\r\n"
     L"先概括贡献，再按影响程度列出主要疑问。对每个疑问，给出原文依据和可以解答它的实验或补充说明。"
     L"不要虚构相关工作或审稿标准。\r\n\r\n{clipboard}"},
    {L"学术润色",L"学术写作",
     L"润色以下[[Input=领域|计算机科学]]论文段落，目标语言为[[Input=目标语言|英语]]。\r\n"
     L"保留公式、引用、数值和论断强度。先给出可替换的段落，再单列可能改变原意的修改及原因。\r\n\r\n{clipboard}"},
    {L"术语一致的翻译",L"中英翻译",
     L"将下文翻译成[[Input=目标语言|学术英语]]。保留 LaTeX 和引用键，不要增删结论。"
     L"多义术语按[[Input=研究方向|机器学习]]的语境处理，并在译文后列出需确认的术语。\r\n\r\n{clipboard}"},
    {L"文献对照表",L"文献调研",
     L"围绕“[[Input=研究问题]]”对照以下文献摘录。以研究对象、假设、方法、数据、主要发现和局限为列生成表格。"
     L"每项标明摘录编号，缺失项写“未报告”。最后列出仍需核对原文的地方。\r\n\r\n{clipboard}"},
    {L"研究想法拆解",L"研究思路",
     L"围绕“[[Input=研究主题]]”，把下面的想法拆成一个可验证的假设。给出最小实验、对照组、主要指标和足以否定假设的结果。\r\n\r\n{cursor}"},
#include "catalog.h"
};
#include "catalog_en.h"
#define EXAMPLE_COUNT COUNT(examplesZh)
_Static_assert(COUNT(examplesEn)==EXAMPLE_COUNT,"Missing English templates");
static const Example *examples=examplesZh;
static LPCWSTR inserts[]={L"",L"{clipboard}",L"{date}",L"{time}",L"{datetime}",L"{cursor}"};
static WCHAR findText[256];
typedef struct { LPCWSTR caption; LPWSTR value; int capacity; } Question;
static INT_PTR CALLBACK askProc(HWND h,UINT m,WPARAM w,LPARAM l) {
    Question *q=(Question*)GetWindowLongPtrW(h,DWLP_USER);
    if(m==WM_INITDIALOG) {
        q=(Question*)l; SetWindowLongPtrW(h,DWLP_USER,l);
        SetWindowTextW(h,q->caption); SetDlgItemTextW(h,IDOK,TR(L"确定",L"OK"));
        SetDlgItemTextW(h,IDCANCEL,TR(L"取消",L"Cancel"));
        SendDlgItemMessageW(h,301,EM_SETLIMITTEXT,q->capacity-1,0);
        SetDlgItemTextW(h,301,q->value);
        SendDlgItemMessageW(h,301,EM_SETSEL,0,-1);
        centerDialog(h); return TRUE;
    }
    if(m==WM_COMMAND && (LOWORD(w)==IDOK || LOWORD(w)==IDCANCEL)) {
        if(LOWORD(w)==IDOK) {
            GetDlgItemTextW(h,301,q->value,q->capacity);
            trim(q->value);
            if(!*q->value) { SetFocus(GetDlgItem(h,301)); return TRUE; }
        }
        EndDialog(h,LOWORD(w)); return TRUE;
    }
    return FALSE;
}
static BOOL ask(LPCWSTR caption,LPWSTR value,int capacity) {
    Question q={caption,value,capacity};
    return DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(101),win,askProc,(LPARAM)&q)==IDOK;
}
static void findInside(BOOL prompt,BOOL reverse) {
    if(!GetWindowTextLengthW(edit)) return;
    if(prompt || !*findText) {
        if(GetWindowTextLengthW(query)) GetWindowTextW(query,findText,COUNT(findText));
        if(!ask(TR(L"在正文中查找",L"Find in prompt"),findText,COUNT(findText))) return;
    }
    DWORD a=0,b=0;
    SendMessageW(edit,EM_GETSEL,(WPARAM)&a,(LPARAM)&b);
    LPWSTR body=contents(edit);
    int off=-1,len=lstrlenW(body);
    if(reverse && a) off=FindStringOrdinal(FIND_FROMEND,body,(int)a,findText,-1,TRUE);
    if(!reverse && (int)b<len) {
        off=FindStringOrdinal(FIND_FROMSTART,body+b,-1,findText,-1,TRUE);
        if(off>=0) off+=(int)b;
    }
    if(off<0) off=FindStringOrdinal(reverse?FIND_FROMEND:FIND_FROMSTART,body,-1,findText,-1,TRUE);
    release(body);
    if(off<0) { error(TR(L"正文中没有找到这个词。",L"No matches in this prompt.")); return; }
    SetFocus(edit);
    SendMessageW(edit,EM_SETSEL,off,off+lstrlenW(findText));
    SendMessageW(edit,EM_SCROLLCARET,0,0);
}
static int runMenu(HMENU m,int anchor) {
    RECT r; GetWindowRect(child(anchor),&r);
    BOOL right=anchor==CATEGORY || anchor==ACTIONS || anchor==MORE;
    int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON|(right?TPM_RIGHTALIGN:0),
        right?r.right:r.left,r.bottom,0,win,NULL);
    DestroyMenu(m); return id;
}
static void dirtyMeta(void) {
    BOOL immediate=current && !dirty;
    dirty=TRUE; refreshActions();
    if(immediate && saveEditor()) focusQuery();
}
static void setGroup(LPCWSTR s) {
    if(equal(draft.group,s)) return;
    lstrcpynW(draft.group,s,COUNT(draft.group));
    if(!current && !GetWindowTextLengthW(edit)) { refreshActions(); SetFocus(edit); }
    else dirtyMeta();
}
static void newGroup(void) {
    WCHAR name[GROUPLEN+1]={0};
    if(ask(TR(L"输入分类名称   ·   最多 32 个字符",L"Category name  ·  Up to 32 characters"),name,COUNT(name))) setGroup(name);
}
static void changeView(int target,LPCWSTR name) {
    WCHAR copy[GROUPLEN+1]; lstrcpynW(copy,name,COUNT(copy));
    if(!leaveEditor()) return;
    view=target; lstrcpyW(groupName,copy); filter(NULL); focusQuery();
}
static void groups(BOOL assigning) {
    HMENU m=CreatePopupMenu();
    if(assigning) {
        appendAction(m,CMD_NEWGROUP,TR(L"新分类…",L"New category…"));
        AppendMenuW(m,MF_STRING|(!*draft.group?MF_CHECKED:0),CMD_GROUP,TR(L"未分类",L"Unfiled"));
    } else {
        LPCWSTR names[]={TR(L"全部分类",L"All categories"),TR(L"仅置顶",L"Pinned only"),TR(L"仅模板",L"Templates only"),TR(L"未分类",L"Unfiled")};
        for(int i=0;i<COUNT(names);i++) AppendMenuW(m,MF_STRING|(i==view?MF_CHECKED:0),CMD_FILTER+i,names[i]);
    }
    LPWSTR *names=alloc((total+1)*sizeof(LPWSTR));
    int count=0;
    for(int i=0;i<total;i++) {
        LPWSTR name=items[i]->meta.group;
        if(!*name) continue;
        int j=0; while(j<count && !equal(name,names[j])) j++;
        if(j<count) continue;
        if(!count) AppendMenuW(m,MF_SEPARATOR,0,NULL);
        names[count++]=name;
        BOOL active=assigning?equal(name,draft.group):(view==CUSTOM && equal(name,groupName));
        WCHAR label[2*GROUPLEN+1]; int k=0;
        for(int z=0;name[z];z++) {
            if(name[z]=='&') label[k++]='&';
            label[k++]=name[z];
        }
        label[k]=0;
        AppendMenuW(m,MF_STRING|(active?MF_CHECKED:0),CMD_GROUP+count,label);
    }
    int picked=runMenu(m,assigning?CATEGORY:FILTERBTN);
    WCHAR name[GROUPLEN+1]={0};
    if(picked>CMD_GROUP && picked<=CMD_GROUP+count) lstrcpyW(name,names[picked-CMD_GROUP-1]);
    release(names);
    if(!picked) return;
    if(picked==CMD_NEWGROUP) newGroup();
    else if(assigning) setGroup(name);
    else changeView(picked>=CMD_GROUP?CUSTOM:picked-CMD_FILTER,name);
}
static void templateMenu(void) {
    HMENU m=CreatePopupMenu();
    appendAction(m,CMD_GALLERY,TR(L"浏览模板库…",L"Browse templates…"));
    AppendMenuW(m,MF_STRING|(draft.tmpl?MF_CHECKED:0),CMD_ENABLE,TR(L"启用模板变量",L"Enable template variables"));
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    LPCWSTR labels[]={TR(L"输入项\t[[Input=变量名|默认值]]",L"Input\t[[Input=Field|Default]]"),TR(L"剪贴板\t{clipboard}",L"Clipboard\t{clipboard}"),TR(L"日期\t{date}",L"Date\t{date}"),
        TR(L"时间\t{time}",L"Time\t{time}"),TR(L"日期和时间\t{datetime}",L"Date and time\t{datetime}"),TR(L"粘贴后光标\t{cursor}",L"Cursor after paste\t{cursor}")};
    for(int i=0;i<COUNT(labels);i++) AppendMenuW(m,MF_STRING,CMD_INSERT+i,labels[i]);
    int id=runMenu(m,TEMPLATEBTN);
    if(id) command(id);
}
static void actionMenu(void) {
    HMENU m=CreatePopupMenu();
    appendAction(m,CMD_COPY,TR(L"仅复制",L"Copy only"));
    appendAction(m,CMD_PASTE,TR(L"粘贴到原窗口",L"Paste to previous app"));
    appendAction(m,CMD_RAW,TR(L"复制原文（不展开）",L"Copy raw text"));
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    AppendMenuW(m,MF_STRING|(pasteDefault?MF_CHECKED:0),CMD_DEFAULT,TR(L"回车默认粘贴",L"Paste on Enter"));
    int id=runMenu(m,ACTIONS);
    if(id) command(id);
}
static void beginDraft(int id,const Example *s) {
    if(!leaveEditor()) return;
    Meta meta={0};
    LPWSTR body=NULL;
    if(id==CMD_DUP) {
        if(!current) return;
        meta=current->meta; meta.pin=FALSE;
        lstrcpynW(meta.title,current->head,TITLELEN-6); lstrcatW(meta.title,TR(L" · 副本",L" · Copy"));
        body=contents(edit);
    } else if(s) {
        lstrcpyW(meta.title,s->name); lstrcpyW(meta.group,s->group); meta.tmpl=TRUE;
    } else if(view==CUSTOM) lstrcpyW(meta.group,groupName);
    else if(view==TEMPLATES) meta.tmpl=TRUE;
    resetQuery(); filter(NULL); selectRow(-1);
    draft=meta;
    setting=TRUE;
    SetWindowTextW(titleEdit,meta.title);
    if(body) SetWindowTextW(edit,body);
    else if(s) SetWindowTextW(edit,s->text);
    release(body);
    setting=FALSE; dirty=id!=NEW;
    refreshActions(); SetFocus(edit); SendMessageW(edit,EM_SETSEL,0,0);
}

#include "gallery.h"
