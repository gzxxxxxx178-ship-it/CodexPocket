#pragma once
#include <windows.h>
#include <appmodel.h>
#include <shlobj.h>
#include <wbemidl.h>
#include <strsafe.h>

#include "accounts.h"
namespace Profiles {
const wchar_t family[]=L"OpenAI.Codex_2p2nqsd0c76g0";
const wchar_t appId[]=L"shell:AppsFolder\\OpenAI.Codex_2p2nqsd0c76g0!App";
wchar_t root[1024],home[1024],data[1024];
bool paths(int slot){
    if(slot<1||slot>=Accounts::count)return false;
    HRESULT result=slot==1?StringCchCopyW(root,1024,Accounts::legacy):
        StringCchPrintfW(root,1024,L"%s\\%s",Accounts::base,Accounts::items[slot].id);
    return SUCCEEDED(result)
      && SUCCEEDED(StringCchPrintfW(home,1024,L"%s\\CodexHome",root))
      && SUCCEEDED(StringCchPrintfW(data,1024,L"%s\\DesktopData",root));
}
bool configure(const wchar_t *profile){
    return Accounts::configure(profile)&&paths(1);
}
bool init() {
    PWSTR profile=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_Profile,0,nullptr,&profile)))return false;
    bool ok=configure(profile);
    CoTaskMemFree(profile);
    return ok;
}
bool installed(){
    wchar_t exe[2048];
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
// Resolve the registered alias inside this package's own namespace. Never
// search PATH or fall back to the raw WindowsApps executable (error 15700).
bool isAppAlias(const wchar_t *path){
    HANDLE h=CreateFileW(path,FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    FILE_ATTRIBUTE_TAG_INFO tag={};
    bool valid=GetFileInformationByHandleEx(h,FileAttributeTagInfo,&tag,sizeof(tag)) &&
               tag.ReparseTag==IO_REPARSE_TAG_APPEXECLINK;
    CloseHandle(h);
    return valid;
}
bool desktopAlias(wchar_t *path,size_t length){
    PWSTR local=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&local)))return false;
    HRESULT result=StringCchPrintfW(path,length,L"%s\\Microsoft\\WindowsApps\\%s\\chatgpt-desktop.exe",local,family);
    CoTaskMemFree(local);
    return SUCCEEDED(result)&&isAppAlias(path);
}
LONG identity(HANDLE process){
    wchar_t actual[256]={};
    UINT32 n=256;
    LONG status=GetPackageFamilyName(process,&n,actual);
    if(status!=ERROR_SUCCESS)return status;
    return _wcsicmp(actual,family)==0?ERROR_SUCCESS:ERROR_INVALID_DATA;
}
bool missingIdentity(DWORD pid){
    HANDLE process=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
    if(!process)return false;
    LONG status=identity(process);
    CloseHandle(process);
    return status==APPMODEL_ERROR_NO_PACKAGE;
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
            result=-1;
            for(int slot=1;slot<Accounts::count;slot++){
                if(paths(slot)&&!_wcsicmp(dir,data)){result=slot;break;}
            }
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
    for(int i=0;i<Accounts::count;i++){
        Accounts::items[i].window=nullptr;
        Accounts::items[i].needsRestart=false;
    }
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
                auto &a=Accounts::items[slot];
                if(f.wnd)a.window=f.wnd;
                if(slot>0&&missingIdentity(f.pid))a.needsRestart=true;
            }
        }
        VariantClear(&path);VariantClear(&cmd);VariantClear(&id);row->Release();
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
const wchar_t* spawnIsolated(int slot,const wchar_t *exe,HANDLE &child){
    child=nullptr;
    if(!paths(slot) || (slot>1&&!Accounts::folder(Accounts::base)) ||
        !Accounts::folder(root)||!Accounts::folder(home)||!Accounts::folder(data))
        return L"无法创建独立账号目录，请检查用户目录的访问权限和磁盘空间。";
    wchar_t cmd[4096];
    if(FAILED(StringCchPrintfW(cmd,4096,L"\"%s\" --user-data-dir=\"%s\"",exe,data)))return L"安装路径过长。";
    auto env=environment();if(!env)return L"无法创建独立的启动环境。";
    STARTUPINFOW si={};si.cb=sizeof(si);PROCESS_INFORMATION pi={};
    BOOL ok=CreateProcessW(exe,cmd,nullptr,nullptr,FALSE,CREATE_UNICODE_ENVIRONMENT,env,root,&si,&pi);
    HeapFree(GetProcessHeap(),0,env);
    if(!ok)return L"无法启动独立账号，请检查官方应用是否已更新。";
    CloseHandle(pi.hThread);
    child=pi.hProcess;
    return nullptr;
}
const wchar_t* launchIsolated(int slot){
    wchar_t alias[2048];
    if(!desktopAlias(alias,2048))
        return L"找不到 ChatGPT 的应用执行别名 chatgpt-desktop.exe。请检查 Windows 设置中的「应用执行别名」及官方应用安装状态。";
    HANDLE child=nullptr;
    auto error=spawnIsolated(slot,alias,child);
    if(error)return error;
    LONG status=identity(child);
    CloseHandle(child);
    if(status==APPMODEL_ERROR_NO_PACKAGE)
        return L"Windows 未授予应用包身份（15700）。请退出该独立实例，确认官方客户端和应用执行别名正常后再试。";
    if(status!=ERROR_SUCCESS)
        return L"未能验证新进程的 ChatGPT 应用包身份，请核对官方应用的安装状态。";
    return nullptr;
}
const wchar_t* launch(int slot){
    if(slot<0||slot>=Accounts::count||Accounts::items[slot].hidden)return L"账号入口不可用";
    if(!installed())return L"未找到兼容的 ChatGPT 桌面版。请先从 Microsoft Store 安装含 Codex 的官方应用，启动一次后重试。";
    if(slot==0){
        wchar_t explorer[1024];
        UINT n=GetWindowsDirectoryW(explorer,1024);
        if(!n||n>=1024 || FAILED(StringCchCatW(explorer,1024,L"\\explorer.exe")) ||
           (INT_PTR)ShellExecuteW(nullptr,L"open",explorer,appId,nullptr,SW_SHOWNORMAL)<=32)
            return L"无法打开默认账号，请检查 Windows 开始菜单里的 ChatGPT。";
        return nullptr;
    }
    return launchIsolated(slot);
}
}
