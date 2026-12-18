#define CHECK
#include "main.cpp"
#include <stdio.h>

#define verify(expr) do{ if(!(expr)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr);return 1;} }while(0)
int main(){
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
    printf("Local discovery: package=%d scan=%d main=%d secondary=%d\n",found,known,!!Profiles::windows[0],!!Profiles::windows[1]);
    verify(keyChoice('1')==0 && keyChoice(VK_NUMPAD2)==1 && keyChoice(VK_ESCAPE)==2 && keyChoice('0')==-1);
    int scales[]={96,144,192};for(int d : scales){
        dpi=d;
        verify(hit({px(70),px(130)})==0 && hit({px(344),px(245)})==1 && hit({px(358),px(34)})==2);
        verify(hit({px(3),px(205)})==-1);
    }
    dpi=96;
    {
        Bitmap bitmap(W,H,PixelFormat32bppARGB);
        {Graphics g(&bitmap);draw(g);}
        CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
        verify(bitmap.Save(L"obj\\preview-native.png",&png,nullptr)==Ok);
    }
    GdiplusShutdown(token);CoUninitialize();
    puts("PASS profile isolation, classification, keyboard, 3 DPI levels, rendering");
    return 0;
}
