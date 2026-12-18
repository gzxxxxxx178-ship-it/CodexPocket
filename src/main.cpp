#include "profiles.h"
#include <gdiplus.h>
#include <dwmapi.h>
#include <windowsx.h>
using namespace Gdiplus;
constexpr int W=394,H=348;
const wchar_t cls[]=L"CodexPocketWindow_11";
const wchar_t title[]=L"Codex 口袋";
HINSTANCE instance;
int dpi=96,hover=-1,pressed=-1,selected=-1;
bool known=false;
int px(int n){return MulDiv(n,dpi,96);}
void roundBox(Graphics &g,int x,int y,int width,int height,int r,DWORD fill,DWORD border){
    GraphicsPath path;
    path.AddArc(x,y,r*2,r*2,180,90);
    path.AddArc(x+width-r*2,y,r*2,r*2,270,90);
    path.AddArc(x+width-r*2,y+height-r*2,r*2,r*2,0,90);
    path.AddArc(x,y+height-r*2,r*2,r*2,90,90);
    path.CloseFigure();
    SolidBrush brush(fill);g.FillPath(&brush,&path);
    Pen pen(border,1);g.DrawPath(&pen,&path);
}
void label(Graphics &g,const wchar_t* s,int x,int y,int width,int height,int size,DWORD color,bool bold=false,bool center=false){
    FontFamily family(L"Microsoft YaHei UI");
    Font font(family.IsAvailable()?&family:FontFamily::GenericSansSerif(),(REAL)size,bold?FontStyleBold:FontStyleRegular,UnitPixel);
    StringFormat format;
    format.SetAlignment(center?StringAlignmentCenter:StringAlignmentNear);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetFormatFlags(StringFormatFlagsNoWrap);
    SolidBrush b(color);
    g.DrawString(s,-1,&font,RectF((REAL)x,(REAL)y,(REAL)width,(REAL)height),&format,&b);
}
void draw(Graphics &g){
    g.Clear(Color(0xfff7f9fc));
    g.ScaleTransform(dpi/96.f,dpi/96.f);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetInterpolationMode(InterpolationModeHighQualityBicubic);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    HICON ico=(HICON)LoadImageW(instance,MAKEINTRESOURCEW(1),IMAGE_ICON,64,64,LR_DEFAULTCOLOR);
    if(ico){Bitmap icon(ico);g.DrawImage(&icon,23,20,30,30);DestroyIcon(ico);}
    label(g,title,61,18,205,34,15,0xff192436,true);
    if(hover==2)roundBox(g,340,19,32,32,16,0xffe6eaf1,0xffe6eaf1);
    Pen line(Color(0xff627087),1.7f);line.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
    g.DrawLine(&line,351,30,361,40);g.DrawLine(&line,351,40,361,30);
    label(g,L"选择账号",21,64,215,37,24,0xff172135,true);
    for(int i=0;i<2;i++){
        int y=111+96*i;
        bool on=hover==i||selected==i;
        roundBox(g,23,y,348,86,17,pressed==i?0xffe7efff:0xffffffff,on?0xff628ce1:0xffdfe4ed);
        Bitmap img(instance,MAKEINTRESOURCEW(11+i));
        g.DrawImage(&img,39,y+15,56,56);
        label(g,i?L"副号":L"主号",109,y+16,128,26,18,0xff172135,true);
        bool open=Profiles::windows[i]!=nullptr;
        SolidBrush dot(open?0xff12a379:0xffa6b1c2);
        g.FillEllipse(&dot,111,y+55,7,7);
        label(g,open?L"窗口已打开":(known?L"点击打开":L"打开或切换窗口"),124,y+47,140,22,12,0xff5e697b);
        roundBox(g,299,y+32,23,23,5,0xffffffff,0xffdbe1eb);
        label(g,i?L"2":L"1",299,y+31,23,24,13,0xff647086,false,true);
        g.DrawLine(&line,344,y+38,349,y+43);g.DrawLine(&line,349,y+43,344,y+48);
    }
    label(g,L"按 1 或 2 快速选择，Esc 关闭",0,305,W,24,12,0xff647086,false,true);
}
int hit(POINT p){
    int x=MulDiv(p.x,96,dpi),y=MulDiv(p.y,96,dpi);
    if(x>=337&&x<=376&&y>=16&&y<=54)return 2;
    if(x>=23&&x<=371){
        if(y>=111&&y<197)return 0;
        if(y>=207&&y<293)return 1;
    }
    return -1;
}
int keyChoice(WPARAM k){
    if(k=='1'||k==VK_NUMPAD1)return 0;
    if(k=='2'||k==VK_NUMPAD2)return 1;
    if(k==VK_ESCAPE)return 2;
    return -1;
}
void choose(HWND w,int i){
    if(i<0)return;
    if(i!=2){
        SetCursor(LoadCursorW(nullptr,IDC_WAIT));
        known=Profiles::scan();
        if(!Profiles::focus(Profiles::windows[i])){
            auto error=Profiles::launch(i);
            if(error){
                SetCursor(LoadCursorW(nullptr,IDC_ARROW));
                MessageBoxW(w,error,title,MB_ICONINFORMATION|MB_OK);
                InvalidateRect(w,nullptr,FALSE);return;
            }
        }
    }
    DestroyWindow(w);
}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
    POINT p={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
    switch(msg){
    case WM_CREATE:{
        int corner=2;DwmSetWindowAttribute(w,33,&corner,sizeof(corner));
        return 0;}
    case WM_ACTIVATE:
        if(LOWORD(wp)!=WA_INACTIVE){known=Profiles::scan();InvalidateRect(w,nullptr,FALSE);}
        return 0;
    case WM_DPICHANGED:{
        dpi=LOWORD(wp);RECT r=*(RECT*)lp;
        SetWindowPos(w,nullptr,r.left,r.top,px(W),px(H),SWP_NOZORDER|SWP_NOACTIVATE);
        InvalidateRect(w,nullptr,FALSE);return 0;}
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps;auto dc=BeginPaint(w,&ps);
        HDC mem=CreateCompatibleDC(dc);
        auto buffer=CreateCompatibleBitmap(dc,px(W),px(H));
        auto old=SelectObject(mem,buffer);
        {Graphics g(mem);draw(g);}
        BitBlt(dc,0,0,px(W),px(H),mem,0,0,SRCCOPY);
        SelectObject(mem,old);DeleteObject(buffer);DeleteDC(mem);
        EndPaint(w,&ps);return 0;}
    case WM_MOUSEMOVE:{
        int next=hit(p);
        if(next!=hover){hover=next;selected=-1;InvalidateRect(w,nullptr,FALSE);}
        TRACKMOUSEEVENT t={sizeof(t),TME_LEAVE,w,0};TrackMouseEvent(&t);
        SetCursor(LoadCursorW(nullptr,hover<0?IDC_ARROW:IDC_HAND));return 0;}
    case WM_MOUSELEAVE:hover=-1;InvalidateRect(w,nullptr,FALSE);return 0;
    case WM_LBUTTONDOWN:
        pressed=hit(p);
        if(pressed>=0){SetCapture(w);InvalidateRect(w,nullptr,FALSE);}
        else if(p.y<px(60))SendMessageW(w,WM_NCLBUTTONDOWN,HTCAPTION,0);
        return 0;
    case WM_CAPTURECHANGED:pressed=-1;InvalidateRect(w,nullptr,FALSE);return 0;
    case WM_LBUTTONUP:{
        int prev=pressed;ReleaseCapture();
        if(prev>=0&&prev==hit(p))choose(w,prev);
        return 0;}
    case WM_KEYDOWN:
        if(lp&(1LL<<30))return 0;
        if(wp==VK_TAB||wp==VK_UP||wp==VK_DOWN){
            selected=selected<0?(wp==VK_UP?1:0):1-selected;hover=-1;
            InvalidateRect(w,nullptr,FALSE);return 0;
        }
        choose(w,(wp==VK_RETURN||wp==VK_SPACE)?selected:keyChoice(wp));return 0;
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
#ifndef CHECK
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR,int){
    instance=inst;
    auto lock=CreateMutexW(nullptr,FALSE,L"Local\\CodexPocket_9bb8f790");
    if(lock&&GetLastError()==ERROR_ALREADY_EXISTS){Profiles::focus(FindWindowW(cls,nullptr));CloseHandle(lock);return 0;}
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    dpi=GetDpiForSystem();
    CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    GdiplusStartupInput input;ULONG_PTR token;
    if(GdiplusStartup(&token,&input,nullptr)!=Ok||!Profiles::init()){
        MessageBoxW(nullptr,L"无法初始化 Windows 用户目录或图形组件。",title,MB_ICONERROR);return 1;
    }
    WNDCLASSW wc={};
    wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName=cls;
    wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    RegisterClassW(&wc);
    RECT area={};SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    HWND w=CreateWindowExW(WS_EX_APPWINDOW,cls,title,WS_POPUP|WS_SYSMENU|WS_MINIMIZEBOX,
        (area.right+area.left-px(W))/2,(area.bottom+area.top-px(H))/2,px(W),px(H),nullptr,nullptr,inst,nullptr);
    if(!w)return 1;
    ShowWindow(w,SW_SHOWNORMAL);UpdateWindow(w);
    MSG m;
    while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
    GdiplusShutdown(token);CoUninitialize();if(lock)CloseHandle(lock);return 0;
}
#endif
