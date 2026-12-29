/* Optional first line: #!PT1<TAB>flags<TAB>category<TAB>title.
   A plain file has no header. Keep the original bytes out of the editor. */
#define TITLELEN 80
#define GROUPLEN 32
#define HEADLEN 128
#define CACHE_LIMIT 16384
#define HEADER L"#!PT1\t"
typedef struct {
    WCHAR title[TITLELEN+1],group[GROUPLEN+1];
    BOOL pin,tmpl;
} Meta;
typedef struct {
    WCHAR file[MAX_PATH],head[HEADLEN+1],initials[HEADLEN+1];
    FILETIME time;
    WCHAR *raw,*body;
    Meta meta;
    BOOL large;
} Entry;

static BOOL equal(LPCWSTR a,LPCWSTR b) {
    return CompareStringOrdinal(a,-1,b,-1,TRUE)==CSTR_EQUAL;
}
static void trim(WCHAR *s) {
    LPCWSTR first=skipSpace(s);
    int n=lstrlenW(first);
    while(n && (first[n-1]<=32 || first[n-1]==0x3000)) --n;
    for(int i=0;i<n;i++) s[i]=first[i]<=31?' ':first[i];
    s[n]=0;
}
static WCHAR initial(WCHAR c) {
    /* GB2312 level-one ideographs, ordered by their common Mandarin reading. */
    static const WORD start[]={45217,45253,45761,46318,46826,47010,47297,47614,48119,
        49062,49324,49896,50371,50614,50622,50906,51387,51446,52218,52698,52980,53689,54481};
    static const WCHAR letters[]=L"abcdefghjklmnopqrstwxyz";
    if(c<128) return c;
    if(c<0x4e00 || c>0x9fff) return 0;
    BYTE b[2]; BOOL fallback=TRUE;
    if(WideCharToMultiByte(936,WC_NO_BEST_FIT_CHARS,&c,1,(char*)b,2,NULL,&fallback)!=2 ||
        fallback || b[1]<161 || b[1]>254) return 0;
    int code=b[0]*256+b[1];
    if(code>55289) return 0;
    for(int i=22;i>=0;i--) if(code>=start[i]) return letters[i];
    return 0;
}
static int fieldEnd(LPCWSTR s,int limit) {
    int i=0;
    while(i<=limit && s[i]>=32) ++i;
    return i;
}
static LPWSTR parseMeta(LPWSTR text,Meta *m) {
    ZeroMemory(m,sizeof(*m));
    if(wcsncmp(text,HEADER,6)) return text;
    LPWSTR f=text+6;
    int nf=fieldEnd(f,2);
    if(!nf || nf>2 || f[nf]!='\t') return text;
    BOOL pin=f[0]=='P', tmpl=f[0]=='T' || (pin && nf==2 && f[1]=='T');
    if((nf==2 && !(pin && tmpl)) || (!pin && !tmpl && *f!='-')) return text;
    LPWSTR group=f+nf+1;
    int ng=fieldEnd(group,GROUPLEN);
    if(ng>GROUPLEN || group[ng]!='\t') return text;
    LPWSTR title=group+ng+1;
    int nt=fieldEnd(title,TITLELEN);
    if(nt>TITLELEN || title[nt]!='\r' || title[nt+1]!='\n' || !*skipSpace(title+nt+2)) return text;
    m->pin=pin; m->tmpl=tmpl;
    CopyMemory(m->group,group,ng*2); CopyMemory(m->title,title,nt*2);
    trim(m->group); trim(m->title);
    return title+nt+2;
}
static LPWSTR encodeEntry(LPCWSTR body,const Meta *m) {
    int n=lstrlenW(body);
    LPWSTR data=alloc((n+TITLELEN+GROUPLEN+24)*sizeof(WCHAR));
    if(*m->title || *m->group || m->pin || m->tmpl || !wcsncmp(body,HEADER,6)) {
        LPCWSTR flags=m->pin?(m->tmpl?L"PT":L"P"):(m->tmpl?L"T":L"-");
        wsprintfW(data,HEADER L"%s\t%s\t%s\r\n",flags,m->group,m->title);
    }
    lstrcatW(data,body);
    return data;
}
static void describe(Entry *e) {
    e->body=parseMeta(e->raw,&e->meta);
    LPCWSTR h=*e->meta.title?e->meta.title:skipSpace(e->body);
    int j=0,i=0;
    for(;i<HEADLEN && h[i] && h[i]!='\r' && h[i]!='\n';i++) {
        e->head[i]=h[i]=='\t'?' ':h[i];
        WCHAR c=initial(h[i]);
        if(c>32) e->initials[j++]=c;
    }
    e->head[i]=0; e->initials[j]=0;
    e->large=lstrlenW(e->raw)>CACHE_LIMIT;
}
static BOOL contains(LPCWSTR s,LPCWSTR key) {
    return FindStringOrdinal(FIND_FROMSTART,s,-1,key,-1,TRUE)>=0;
}
static BOOL matches(Entry *e,LPCWSTR search) {
    WCHAR token[256];
    LPCWSTR from=skipSpace(search);
    LPWSTR loaded=NULL;
    BOOL match=TRUE;
    while(*from) {
        int n=0;
        while(*from>32 && *from!=0x3000 && n<255) token[n++]=*from++;
        token[n]=0; from=skipSpace(from);
        if(contains(e->head,token) || contains(e->meta.group,token) ||
            contains(e->file+8,token) || (n>1 && contains(e->initials,token))) continue;
        if(!e->body && !loaded) loaded=loadFile(e->file);
        if(!e->body && !loaded) { match=FALSE; break; }
        Meta meta;
        if(!contains(e->body?e->body:parseMeta(loaded,&meta),token)) { match=FALSE; break; }
    }
    release(loaded); return match;
}
static void uncache(Entry *e) {
    if(e && e->large) { release(e->raw); e->raw=e->body=NULL; }
}
