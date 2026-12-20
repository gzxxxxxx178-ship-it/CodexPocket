#pragma once
#include <windows.h>
#include <strsafe.h>
#include <wctype.h>

namespace Accounts {
constexpr int nameLimit=40;
struct Account {
    wchar_t id[39],name[nameLimit+1];
    bool hidden;
    HWND window;
    bool needsRestart; // runtime only, never saved to accounts.tsv
};
Account *items=nullptr;
int count=0,capacity=0;
wchar_t base[1024],list[1024],legacy[1024];
constexpr DWORD maxFile=1024*1024;
bool folder(const wchar_t* dir){
    if(CreateDirectoryW(dir,nullptr))return true;
    DWORD attr=GetFileAttributesW(dir);
    return attr!=INVALID_FILE_ATTRIBUTES && (attr&FILE_ATTRIBUTE_DIRECTORY) && !(attr&FILE_ATTRIBUTE_REPARSE_POINT);
}
bool grow(){
    if(count<capacity)return true;
    int cap=capacity?capacity*2:8;
    HANDLE heap=GetProcessHeap();
    auto mem=items?HeapReAlloc(heap,0,items,sizeof(Account)*cap):HeapAlloc(heap,0,sizeof(Account)*cap);
    if(!mem)return false;
    capacity=cap;items=(Account*)mem;return true;
}
bool configure(const wchar_t *profile){
    if(!profile || !*profile ||
       FAILED(StringCchPrintfW(base,1024,L"%s\\.codex-pocket",profile)) ||
       FAILED(StringCchPrintfW(list,1024,L"%s\\accounts.tsv",base)) ||
       FAILED(StringCchPrintfW(legacy,1024,L"%s\\.codex-secondary",profile)) || !grow())return false;
    count=2;
    items[0]={L"default",L"主号",false,nullptr};
    items[1]={L"secondary",L"副号",false,nullptr};
    return true;
}
bool validId(const wchar_t *id,int index){
    if(index<2)return !wcscmp(id,index?L"secondary":L"default");
    GUID g;wchar_t buf[39];
    if(wcslen(id)!=38 || id[0]!=L'{' || FAILED(CLSIDFromString(id,&g)) ||
       !StringFromGUID2(g,buf,39) || wcscmp(buf,id))return false;
    for(int j=2;j<index;j++)if(!wcscmp(items[j].id,id))return false;
    return true;
}
const wchar_t *normalize(const wchar_t *src,wchar_t *out,int except){
    if(!src)return L"请输入账号名称";
    while(iswspace(*src)||*src==0x3000)++src;
    size_t len=wcslen(src);
    while(len && (iswspace(src[len-1])||src[len-1]==0x3000))--len;
    if(!len)return L"请输入账号名称";
    if(len>nameLimit)return L"账号名称最多 40 个字符";
    for(size_t i=0;i<len;i++)if(src[i]<32)return L"名称不能包含换行或制表符";
    if(!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,src,(int)len,nullptr,0,nullptr,nullptr))return L"请检查名称中的特殊字符";
    StringCchCopyNW(out,nameLimit+1,src,len);
    for(int i=0;i<count;i++){
        if(i!=except && CompareStringOrdinal(items[i].name,-1,out,-1,TRUE)==CSTR_EQUAL)
            return items[i].hidden?L"已有同名账号，请在「已隐藏」中恢复":L"已有同名账号，请换个名称";
    }
    return nullptr;
}
bool parse(wchar_t *line){
    count=0;
    while(*line){
        wchar_t *end=wcschr(line,L'\n');
        if(!end || !grow())return false;
        *end=0;
        if(end>line&&end[-1]==L'\r')end[-1]=0;
        wchar_t *sep=wcschr(line,L'\t');
        if(!sep)return false;
        *sep=0;
        if(!validId(line,count) || (sep[1]!=L'0'&&sep[1]!=L'1') || sep[2]!=L'\t')return false;
        Account a={};
        StringCchCopyW(a.id,39,line);a.hidden=sep[1]==L'1';
        if(normalize(sep+3,a.name,-1))return false;
        items[count++]=a;
        line=end+1;
    }
    return count>=2;
}
// A damaged file must never be silently replaced with two empty profiles.
bool load(){
    HANDLE f=CreateFileW(list,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    if(f==INVALID_HANDLE_VALUE){
        DWORD e=GetLastError();return e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND;
    }
    LARGE_INTEGER size={};
    if(!GetFileSizeEx(f,&size)||size.QuadPart<=0||size.QuadPart>maxFile){CloseHandle(f);return false;}
    DWORD n=size.LowPart,read=0;
    auto heap=GetProcessHeap();
    auto bytes=(char*)HeapAlloc(heap,0,n);
    auto wide=(wchar_t*)HeapAlloc(heap,HEAP_ZERO_MEMORY,(n+1)*sizeof(wchar_t));
    bool ok=bytes&&wide&&ReadFile(f,bytes,n,&read,nullptr)&&read==n&&!memchr(bytes,0,n)&&
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,n,wide,n)>0 &&parse(wide);
    CloseHandle(f);
    if(bytes)HeapFree(heap,0,bytes);
    if(wide)HeapFree(heap,0,wide);
    return ok;
}
bool save(){
    if(!folder(base))return false;
    wchar_t tmp[1100];
    StringCchPrintfW(tmp,1100,L"%s.%lu.tmp",list,GetCurrentProcessId());
    HANDLE f=CreateFileW(tmp,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;
    DWORD total=0;
    bool ok=true;
    for(int i=0;i<count&&ok;++i){
        auto &a=items[i];wchar_t line[128];char text[512];DWORD written=0;
        StringCchPrintfW(line,128,L"%s\t%d\t%s\n",a.id,(int)a.hidden,a.name);
        int len=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,line,(int)wcslen(line),text,sizeof(text),nullptr,nullptr);
        total+=len;
        ok=len>0&&total<=maxFile&&WriteFile(f,text,len,&written,nullptr)&&written==(DWORD)len;
    }
    ok=ok&&FlushFileBuffers(f);
    CloseHandle(f);
    if(ok&&MoveFileExW(tmp,list,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
    DeleteFileW(tmp);return false;
}
const wchar_t *update(int slot,const wchar_t *name,bool hidden){
    bool add=slot==count;
    if(slot<0||slot>count||(add&&!grow()))return L"无法添加账号";
    Account old=add?Account{}:items[slot],next=old;
    auto problem=normalize(name,next.name,slot);
    if(problem)return problem;
    if(add){
        GUID guid;
        if(FAILED(CoCreateGuid(&guid))||!StringFromGUID2(guid,next.id,39)||!validId(next.id,slot))return L"无法创建账号标识";
        ++count;
    }
    next.hidden=hidden;items[slot]=next;
    if(save())return nullptr;
    items[slot]=old;if(add)--count;
    return L"保存失败，请检查用户目录权限和磁盘空间";
}
int total(bool hidden){
    int n=0;for(int i=0;i<count;i++)if(items[i].hidden==hidden)++n;
    return n;
}
int at(int ordinal,bool hidden){
    for(int i=0;i<count;i++)if(items[i].hidden==hidden && ordinal--==0)return i;
    return -1;
}
int position(int slot){
    int n=0;
    for(int i=0;i<slot;i++)if(items[i].hidden==items[slot].hidden)++n;
    return n;
}
}
