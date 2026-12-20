#define CHECK
#include "main.cpp"
#include <stdio.h>

#define verify(expr) do{ if(!(expr)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr);return 1;} }while(0)
bool snapshot(const wchar_t* name){
    Bitmap bmp(W,H,PixelFormat32bppARGB);
    {Graphics g(&bmp);draw(g);}
    CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    return bmp.Save(name,&png,nullptr)==Ok;
}
void click(HWND app,int x,int y){
    SendMessageW(app,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
    SendMessageW(app,WM_LBUTTONUP,0,MAKELPARAM(x,y));
}
int main(int argc,char**){
    // A second copy of the test binary stands in for the desktop app.
    if(argc>1){
        wchar_t cwd[1024],home[1024],data[1024],expected[1100];
        verify(GetCurrentDirectoryW(1024,cwd));
        verify(GetEnvironmentVariableW(L"CODEX_HOME",home,1024));
        verify(GetEnvironmentVariableW(L"CODEX_ELECTRON_USER_DATA_PATH",data,1024));
        StringCchPrintfW(expected,1100,L"%s\\CodexHome",cwd);
        verify(!wcscmp(home,expected));
        StringCchPrintfW(expected,1100,L"%s\\DesktopData",cwd);
        verify(!wcscmp(data,expected));
        int n=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&n);
        StringCchPrintfW(expected,1100,L"--user-data-dir=%s",data);
        verify(argv&&n==2&&!wcscmp(argv[1],expected));
        LocalFree(argv);
        return 0;
    }
    instance=GetModuleHandleW(nullptr);
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    GdiplusStartupInput in;ULONG_PTR token;
    verify(GdiplusStartup(&token,&in,nullptr)==Ok);
    verify(Profiles::configure(L"C:\\Users\\Test 甲"));
    verify(!wcscmp(Profiles::home,L"C:\\Users\\Test 甲\\.codex-secondary\\CodexHome"));
    verify(Profiles::classify(L"\"C:\\Program Files\\ChatGPT.exe\"")==0);
    verify(Profiles::classify(L"ChatGPT.exe --type=renderer")==-1);
    verify(Profiles::classify(L"ChatGPT.exe --user-data-dir=\"C:\\Users\\Test 甲\\.codex-secondary\\DesktopData\"")==1);
    verify(Profiles::classify(L"ChatGPT.exe --user-data-dir=D:\\Other")==-1);
    verify(Profiles::classify(nullptr)==-1);
    SetEnvironmentVariableW(L"CODEX_TEST_ONLY",L"1");
    SetEnvironmentVariableW(L"OPENAI_TEST_ONLY",L"1");
    auto block=Profiles::environment();
    verify(block);
    int matches=0;
    for(auto p=block;*p;p+=wcslen(p)+1){
        verify(_wcsnicmp(p,L"OPENAI_",7));
        if(!_wcsnicmp(p,L"CODEX_",6)){
            if(!wcscmp(p,L"CODEX_HOME=C:\\Users\\Test 甲\\.codex-secondary\\CodexHome"))++matches;
            else if(!wcscmp(p,L"CODEX_ELECTRON_USER_DATA_PATH=C:\\Users\\Test 甲\\.codex-secondary\\DesktopData"))++matches;
            else verify(false);
        }
    }
    HeapFree(GetProcessHeap(),0,block);verify(matches==2);
    verify(Profiles::init());
    bool found=Profiles::installed();known=Profiles::scan();
    printf("Local discovery: package=%d scan=%d main=%d secondary=%d\n",found,known,!!Accounts::items[0].window,!!Accounts::items[1].window);
    verify(keyChoice('1')==0 && keyChoice(VK_NUMPAD2)==1 && keyChoice(VK_ESCAPE)==Close && keyChoice('0')==-1);
    int scales[]={96,144,192};for(int d : scales){
        dpi=d;
        verify(hit({px(70),px(130)})==0 && hit({px(344),px(245)})==1 && hit({px(403),px(34)})==Close);
        verify(hit({px(3),px(205)})==-1);
    }
    dpi=96;
    verify(snapshot(L"obj\\preview-native.png"));
    wchar_t temp[1024],guid[39];GUID g;
    verify(CoCreateGuid(&g)==S_OK && StringFromGUID2(g,guid,39));
    verify(GetFullPathNameW(L"obj",1024,temp,nullptr)>0);
    verify(SUCCEEDED(StringCchCatW(temp,1024,L"\\隔离 Test ")));
    verify(SUCCEEDED(StringCchCatW(temp,1024,guid)));
    verify(CreateDirectoryW(temp,nullptr));
    verify(Profiles::configure(temp)&&Accounts::load()&&Accounts::count==2);
    wchar_t legacy[1024];StringCchCopyW(legacy,1024,Profiles::home);
    WNDCLASSW wc={};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName=cls;
    verify(RegisterClassW(&wc));
    HWND app=CreateWindowExW(0,cls,title,WS_POPUP|WS_CLIPCHILDREN,0,0,W,H,nullptr,nullptr,instance,nullptr);
    verify(app);
    click(app,361,78);
    verify(editing==2 && field);
    SetWindowTextW(field,L"　 ");click(app,340,267);
    verify(issue && Accounts::count==2);
    SetWindowTextW(field,L"主号");click(app,340,267);
    verify(issue && Accounts::count==2);
    SetWindowTextW(field,L"未保存");click(app,236,267);
    verify(editing==-1 && Accounts::count==2);
    click(app,370,143);
    verify(editing==0);
    SetWindowTextW(field,L"  个人  ");click(app,341,266);
    verify(!wcscmp(Accounts::items[0].name,L"个人"));
    click(app,380,224);verify(editing==1);
    SetWindowTextW(field,L"团队项目");click(app,341,266);
    verify(Profiles::paths(1) && !wcscmp(legacy,Profiles::home));
    click(app,360,80);SetWindowTextW(field,L"项目 / A");click(app,345,270);
    verify(Accounts::count==3&&Profiles::paths(2));
    wchar_t persistent[1024],cmd[2048];
    StringCchCopyW(persistent,1024,Profiles::data);
    StringCchPrintfW(cmd,2048,L"ChatGPT.exe --user-data-dir=\"%s\"",persistent);
    verify(Profiles::classify(cmd)==2);
    click(app,374,303);verify(editing==2);
    SetWindowTextW(field,L"开发测试");click(app,340,270);
    verify(Profiles::configure(temp)&&Accounts::load()&&Accounts::count==3);
    verify(!wcscmp(Accounts::items[2].name,L"开发测试") && Profiles::classify(cmd)==2);
    verify(Profiles::paths(2)&&!wcscmp(persistent,Profiles::data));
    verify(Accounts::update(3,L"开发测试",false)!=nullptr);
    click(app,360,80);SetWindowTextW(field,L"学习");click(app,345,270);
    verify(Accounts::count==4 && H==492);
    known=true;selected=hover=-1;
    verify(snapshot(L"obj\\multi.png"));
    for(int i=4;i<18;i++){
        wchar_t name[64];StringCchPrintfW(name,64,L"测试账号 %d",i+1);
        click(app,360,80);verify(editing==i&&field);
        SetWindowTextW(field,name);click(app,354,273);
        verify(page==i/PageSize && slotAt(selected)==i);
        verify(Profiles::paths(i) && _wcsicmp(Profiles::data,persistent));
        StringCchPrintfW(cmd,2048,L"ChatGPT.exe --user-data-dir=\"%s\"",Profiles::data);
        verify(Profiles::classify(cmd)==i);
    }
    verify(pages()==5&&rows()==2&&Accounts::count==18);
    click(app,321,H-30);verify(page==3&&rows()==4&&slotAt(3)==15);
    click(app,390,H-30);verify(page==4&&slotAt(1)==17);
    click(app,380,227);verify(editing==17);
    click(app,60,276);verify(Accounts::total(true)==1&&total()==17&&rows()==1);
    verify(Profiles::configure(temp)&&Accounts::load()&&Accounts::items[17].hidden);
    click(app,263,79);verify(archived&&slotAt(0)==17);
    click(app,382,151);verify(!archived&&Accounts::total(true)==0&&slotAt(selected)==17);
    verify(Profiles::classify(cmd)==17);
    verify(Accounts::update(18,L"12345678901234567890123456789012345678901",false));
    verify(Accounts::update(18,L"换行\n测试",false));
    HANDLE f=CreateFileW(Accounts::list,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    verify(f!=INVALID_HANDLE_VALUE);
    verify(Accounts::update(17,L"不可写",false)!=nullptr);
    CloseHandle(f);
    verify(!wcscmp(Accounts::items[17].name,L"测试账号 18"));
    verify(Profiles::configure(temp)&&Accounts::load()&&Accounts::count==18);
    wchar_t damaged[]=L"default\t0\t个人\nsecondary\t0\t团队项目\n..\\test\t0\t不可信路径\n";
    verify(!Accounts::parse(damaged));
    verify(Profiles::configure(temp)&&Accounts::load());
    verify(Accounts::count==18&&Profiles::classify(cmd)==17);
    wchar_t testExe[2048],alias[2048];
    verify(GetModuleFileNameW(nullptr,testExe,2048));
    verify(!Profiles::isAppAlias(testExe));
    verify(!Profiles::desktopAlias(alias,2));
    verify(Profiles::identity(GetCurrentProcess())==APPMODEL_ERROR_NO_PACKAGE);
    verify(Profiles::missingIdentity(GetCurrentProcessId()));
    printf("Desktop execution alias available: %d\n",Profiles::desktopAlias(alias,2048));
    verify(!Accounts::items[1].needsRestart);
    int indices[]={1,2,17};
    for(int index:indices){
        HANDLE child=nullptr;DWORD exitCode=1;
        verify(!Profiles::spawnIsolated(index,testExe,child)&&child);
        verify(WaitForSingleObject(child,5000)==WAIT_OBJECT_0);
        verify(GetExitCodeProcess(child,&exitCode)&&exitCode==0);
        CloseHandle(child);
    }
    click(app,375,153);
    verify(editing==16);
    click(app,58,274);
    verify(Accounts::items[16].hidden);
    for(int i=0;i<Accounts::count;i++)verify(!Accounts::update(i,Accounts::items[i].name,true));
    page=0;resizeList(app);
    verify(total()==0&&keyChoice('1')==-1);
    click(app,248,70);verify(archived&&total()==18);
    click(app,383,150);verify(!archived&&total()==1&&slotAt(0)==0);
    DestroyWindow(app);
    GdiplusShutdown(token);CoUninitialize();
    puts("PASS 18 accounts, 5 pages, edit controls, persistence, error rollback, restore, names, routing, 3 DPI levels");
    return 0;
}
