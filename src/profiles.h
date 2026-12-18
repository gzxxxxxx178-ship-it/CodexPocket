#pragma once
#include <windows.h>
#include <appmodel.h>
#include <shlobj.h>
#include <wbemidl.h>
#include <strsafe.h>

namespace Profiles {
const wchar_t family[]=L"OpenAI.Codex_2p2nqsd0c76g0";
const wchar_t appId[]=L"shell:AppsFolder\\OpenAI.Codex_2p2nqsd0c76g0!App";
wchar_t root[1024],home[1024],data[1024],exe[2048];
HWND windows[2]={};
bool configure(const wchar_t *profile) {
    return profile && profile[0] && SUCCEEDED(StringCchPrintfW(root,1024,L"%s\\.codex-secondary",profile))
      && SUCCEEDED(StringCchPrintfW(home,1024,L"%s\\CodexHome",root))
      && SUCCEEDED(StringCchPrintfW(data,1024,L"%s\\DesktopData",root));
}
bool init() {
    PWSTR profile=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_Profile,0,nullptr,&profile)))return false;
    bool ok=configure(profile);
    CoTaskMemFree(profile);
    return ok;
}
bool installed(){
    UINT32 count=64,length=16384;
    WCHAR names[16384]; PWSTR packages[64];
    if(GetPackagesByPackageFamily(family,&count,packages,&length,names)!=ERROR_SUCCESS)return false;
    for(UINT32 i=0;i<count;++i) {
        UINT32 n=2048;
        if(GetPackagePathByFullName(packages[i],&n,exe)!=ERROR_SUCCESS)continue;
        if(FAILED(StringCchCatW(exe,2048,L"\\app\\ChatGPT.exe")))continue;
        if(GetFileAttributesW(exe)!=INVALID_FILE_ATTRIBUTES)return true;
    }
    return false;
}
int classify(const wchar_t *cmd){
    if(!cmd||!*cmd)return -1;
    int n=0;
    LPWSTR *args=CommandLineToArgvW(cmd,&n);
    if(!args)return -1;
    int result=0;
    for(int i=1;i<n;++i){
        if(!_wcsnicmp(args[i],L"--type=",7)){result=-1;break;}
        if(!_wcsnicmp(args[i],L"--user-data-dir",15)){
            const wchar_t *dir=args[i][15]==L'=' ? args[i]+16 :
                (!args[i][15] && i+1<n ? args[i+1] : L"");
            result=!_wcsicmp(dir,data)?1:-1;
            if(result<0)break;
        }
    }
    LocalFree(args);
    return result;
}
struct Found {DWORD pid;HWND wnd;};
BOOL CALLBACK match(HWND w,LPARAM arg){
    Found *f=(Found*)arg;
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    if(pid==f->pid && IsWindowVisible(w) && !GetWindow(w,GW_OWNER) &&
       !(GetWindowLongPtrW(w,GWL_EXSTYLE)&WS_EX_TOOLWINDOW) && GetWindowTextLengthW(w)>0){
        f->wnd=w;return FALSE;
    }
    return TRUE;
}
// Query only desktop-app processes in this Windows session. Do not inspect login files.
bool scan() {
    windows[0]=windows[1]=nullptr;
    IWbemLocator *loc=nullptr;
    if(FAILED(CoCreateInstance(CLSID_WbemLocator,nullptr,CLSCTX_INPROC_SERVER,IID_IWbemLocator,(void**)&loc)))return false;
    IWbemServices *svc=nullptr;
    BSTR ns=SysAllocString(L"ROOT\\CIMV2");
    HRESULT hr=loc->ConnectServer(ns,nullptr,nullptr,nullptr,WBEM_FLAG_CONNECT_USE_MAX_WAIT,nullptr,nullptr,&svc);
    SysFreeString(ns);loc->Release();
    if(FAILED(hr))return false;
    hr=CoSetProxyBlanket(svc,RPC_C_AUTHN_WINNT,RPC_C_AUTHZ_NONE,nullptr,RPC_C_AUTHN_LEVEL_CALL,
        RPC_C_IMP_LEVEL_IMPERSONATE,nullptr,EOAC_NONE);
    if(FAILED(hr)){svc->Release();return false;}
    DWORD session=0;ProcessIdToSessionId(GetCurrentProcessId(),&session);
    wchar_t query[256];
    StringCchPrintfW(query,256,L"SELECT ProcessId,ExecutablePath,CommandLine FROM Win32_Process WHERE Name='ChatGPT.exe' AND SessionId=%lu",session);
    BSTR lang=SysAllocString(L"WQL"),sql=SysAllocString(query);
    IEnumWbemClassObject *rows=nullptr;
    hr=svc->ExecQuery(lang,sql,WBEM_FLAG_FORWARD_ONLY|WBEM_FLAG_RETURN_IMMEDIATELY,nullptr,&rows);
    SysFreeString(sql);SysFreeString(lang);svc->Release();
    if(FAILED(hr))return false;
    IWbemClassObject *row=nullptr;ULONG fetched=0;
    while((hr=rows->Next(1000,1,&row,&fetched))==S_OK && fetched){
        VARIANT path={},cmd={},id={};
        row->Get(L"ExecutablePath",0,&path,nullptr,nullptr);
        row->Get(L"ProcessId",0,&id,nullptr,nullptr);
        row->Get(L"CommandLine",0,&cmd,nullptr,nullptr);
        if(path.vt==VT_BSTR && path.bstrVal && wcsstr(path.bstrVal,L"\\OpenAI.Codex_") &&
           wcsstr(path.bstrVal,L"\\app\\ChatGPT.exe") && cmd.vt==VT_BSTR && id.vt==VT_I4){
            int slot=classify(cmd.bstrVal);
            if(slot>=0){
                Found f={(DWORD)id.lVal,nullptr};EnumWindows(match,(LPARAM)&f);
                if(f.wnd)windows[slot]=f.wnd;
            }
        }
        VariantClear(&path);VariantClear(&cmd);VariantClear(&id);row->Release();
        if(windows[0]&&windows[1])break;
    }
    rows->Release();
    return SUCCEEDED(hr) && hr!=WBEM_S_TIMEDOUT;
}
bool focus(HWND w){
    if(!w||!IsWindow(w))return false;
    if(IsIconic(w))ShowWindowAsync(w,SW_RESTORE);
    if(!SetForegroundWindow(w) && GetForegroundWindow()!=w)FlashWindow(w,TRUE);
    return true;
}
bool mkdirSafe(const wchar_t* dir){
    if(CreateDirectoryW(dir,nullptr))return true;
    DWORD attr=GetFileAttributesW(dir);
    return attr!=INVALID_FILE_ATTRIBUTES && (attr&FILE_ATTRIBUTE_DIRECTORY) && !(attr&FILE_ATTRIBUTE_REPARSE_POINT);
}
// Construct an explicit environment for the secondary child, leaving the parent untouched.
wchar_t *environment(){
    LPWCH src=GetEnvironmentStringsW();
    if(!src)return nullptr;
    size_t cap=0;
    for(auto s=src;*s;s+=wcslen(s)+1)cap+=wcslen(s)+1;
    cap+=wcslen(home)+wcslen(data)+128;
    auto block=(wchar_t*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,cap*sizeof(wchar_t));
    if(block){
        wchar_t extra[2][1100];
        StringCchPrintfW(extra[0],1100,L"CODEX_ELECTRON_USER_DATA_PATH=%s",data);
        StringCchPrintfW(extra[1],1100,L"CODEX_HOME=%s",home);
        auto dst=block;int k=0;
        for(auto s=src;*s;s+=wcslen(s)+1){
            if(!_wcsnicmp(s,L"CODEX_",6)||!_wcsnicmp(s,L"OPENAI_",7))continue;
            while(k<2 && _wcsicmp(extra[k],s)<0){
                size_t n=wcslen(extra[k])+1; CopyMemory(dst,extra[k++],n*sizeof(wchar_t));dst+=n;
            }
            size_t n=wcslen(s)+1;CopyMemory(dst,s,n*sizeof(wchar_t));dst+=n;
        }
        while(k<2){size_t n=wcslen(extra[k])+1;CopyMemory(dst,extra[k++],n*sizeof(wchar_t));dst+=n;}
    }
    FreeEnvironmentStringsW(src);
    return block;
}
const wchar_t* launch(int slot){
    if(!installed())return L"未找到兼容的 ChatGPT 桌面版。请先从 Microsoft Store 安装含 Codex 的官方应用，启动一次后重试。";
    if(slot==0){
        wchar_t explorer[1024];
        UINT n=GetWindowsDirectoryW(explorer,1024);
        if(!n||n>=1024 || FAILED(StringCchCatW(explorer,1024,L"\\explorer.exe")) ||
           (INT_PTR)ShellExecuteW(nullptr,L"open",explorer,appId,nullptr,SW_SHOWNORMAL)<=32)
            return L"无法打开主号，请检查 Windows 开始菜单里的 ChatGPT。";
        return nullptr;
    }
    if(slot!=1 || !mkdirSafe(root)||!mkdirSafe(home)||!mkdirSafe(data))
        return L"无法创建副号目录，请检查用户目录的访问权限和磁盘空间。";
    wchar_t cmd[4096];
    if(FAILED(StringCchPrintfW(cmd,4096,L"\"%s\" --user-data-dir=\"%s\"",exe,data)))return L"安装路径过长。";
    auto env=environment();if(!env)return L"无法创建独立的启动环境。";
    STARTUPINFOW si={};si.cb=sizeof(si);PROCESS_INFORMATION pi={};
    BOOL ok=CreateProcessW(exe,cmd,nullptr,nullptr,FALSE,CREATE_UNICODE_ENVIRONMENT,env,root,&si,&pi);
    HeapFree(GetProcessHeap(),0,env);
    if(!ok)return L"无法启动副号，请检查官方应用是否已更新。";
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
    return nullptr;
}
}
