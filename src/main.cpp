#include "profiles.h"
#include <gdiplus.h>
#include <dwmapi.h>
#include <windowsx.h>
using namespace Gdiplus;
int max(int a,int b){return a>b?a:b;}
int min(int a,int b){return a<b?a:b;}
constexpr int W=444,PageSize=4;
int H=324;
enum Actions { Close=40, Add, Toggle, Prev, Next, Commit, Cancel, Hide, Edit=10 };
bool archived=false;
int page=0,editing=-1;
HWND field=nullptr;
HFONT inputFont=nullptr;
const wchar_t* issue=nullptr;
int total(){return Accounts::total(archived);}
int pages(){return max(1,(total()+PageSize-1)/PageSize);}
int rows(){return min(PageSize,max(0,total()-page*PageSize));}
int slotAt(int row){return Accounts::at(page*PageSize+row,archived);}
int height(){return 156+84*max(2,rows());}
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
    format.SetTrimming(StringTrimmingEllipsisCharacter);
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
    if(hover==Close)roundBox(g,389,19,32,32,16,0xffe6eaf1,0xffe6eaf1);
    Pen line(Color(0xff627087),1.7f);line.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
    g.DrawLine(&line,400,30,410,40);g.DrawLine(&line,400,40,410,30);
    if(editing>=0){
        bool add=editing==Accounts::count;
        label(g,add?L"添加账号":L"编辑账号",21,64,240,37,24,0xff172135,true);
        label(g,add?L"给新账号起个名字，首次打开时在官方窗口登录。":L"修改名称不会更换登录账号，也不会移动数据。",22,109,403,24,13,0xff5e697b);
        roundBox(g,23,148,398,49,12,0xffffffff,0xff6384cc);
        label(g,issue?issue:L"仅保存在本机，最多 40 个字符",23,204,398,24,13,issue?0xffbf3b39:0xff718098);
        if(!add){
            label(g,L"隐藏入口",20,253,80,42,14,hover==Hide?0xff1847b4:0xff56647b,false,true);
            label(g,L"可在「已隐藏」中恢复",23,288,196,22,11,0xff718098);
        }
        roundBox(g,209,254,91,42,11,hover==Cancel?0xffe8edf5:0xffffffff,0xffd8dfeb);
        label(g,L"取消",209,254,91,42,14,0xff354560,false,true);
        roundBox(g,311,254,110,42,11,hover==Commit?0xff3655ac:0xff20385e,0xff20385e);
        label(g,add?L"添加":L"保存",311,254,110,42,14,0xffffffff,true,true);
        return;
    }
    label(g,archived?L"已隐藏":L"选择账号",21,62,172,37,24,0xff172135,true);
    if(!archived && Accounts::total(true)){
        wchar_t hidden[32]; StringCchPrintfW(hidden,32,L"已隐藏 %d",Accounts::total(true));
        label(g,hidden,210,64,92,34,13,hover==Toggle?0xff15449a:0xff526786,false,true);
    }
    roundBox(g,309,63,112,36,11,hover==(archived?Toggle:Add)?0xff3655ac:0xff20385e,0xff20385e);
    if(archived)label(g,L"返回列表",309,63,112,36,14,0xffffffff,true,true);
    else{
        Pen plus(Color(0xffffffff),1.7f);g.DrawLine(&plus,326,81,338,81);g.DrawLine(&plus,332,75,332,87);
        label(g,L"添加账号",343,63,69,36,14,0xffffffff,true,true);
    }
    if(!rows()){
        label(g,L"所有入口已隐藏",0,153,W,30,17,0xff526786,true,true);
        label(g,L"点击上方「已隐藏」即可恢复",0,187,W,26,13,0xff647086,false,true);
    }
    for(int i=0;i<rows();i++){
        int slot=slotAt(i),y=112+84*i;
        auto &a=Accounts::items[slot];
        bool on=hover==i||selected==i;
        roundBox(g,23,y,398,74,15,pressed==i?0xffe7efff:0xffffffff,on?0xff628ce1:0xffdfe4ed);
        if(slot<2){
            Bitmap img(instance,MAKEINTRESOURCEW(11+slot));g.DrawImage(&img,37,y+13,48,48);
        }else{
            DWORD bg[]={0xffffead4,0xffdce9ff,0xffffdeea,0xffd9f1e7,0xffeae3fe};
            DWORD fg[]={0xff9f511b,0xff305992,0xffa03660,0xff246555,0xff6445a1};
            int c=(slot-2)%5;
            roundBox(g,37,y+13,48,48,15,bg[c],bg[c]);
            wchar_t initial[3]={a.name[0],0,0};
            if(initial[0]>=0xd800&&initial[0]<=0xdbff)initial[1]=a.name[1];
            label(g,initial,37,y+13,48,48,21,fg[c],true,true);
        }
        label(g,a.name,97,y+10,216,28,17,0xff172135,true);
        SolidBrush dot(a.needsRestart?0xffd48523:a.window?0xff12a379:0xffa6b1c2);
        g.FillEllipse(&dot,100,y+48,7,7);
        label(g,archived?L"点击恢复入口":a.needsRestart?L"需重启以使用 Skydive":(a.window?L"窗口已打开":(known?L"点击打开":L"打开或切换窗口")),112,y+40,197,22,12,0xff5e697b);
        if(!archived){
            roundBox(g,317,y+25,23,23,5,0xffffffff,0xffdbe1eb);
            wchar_t shortcut[]={wchar_t(L'1'+i),0};
            label(g,shortcut,317,y+25,23,23,13,0xff647086,false,true);
        }
        if(hover==Edit+i)roundBox(g,353,y+20,56,34,9,0xffe9effa,0xffe9effa);
        label(g,archived?L"恢复":L"编辑",353,y+20,56,34,13,0xff395c99,false,true);
    }
    if(pages()==1){
        label(g,archived?L"恢复后仍使用原来的登录目录":L"数字键打开账号   ·   F2 编辑   ·   Esc 关闭",0,H-45,W,26,12,0xff647086,false,true);
    }else{
        wchar_t text[64];StringCchPrintfW(text,64,L"%d 个账号    ·    第 %d / %d 页",total(),page+1,pages());
        label(g,text,22,H-45,256,26,13,0xff627087);
        label(g,L"上一页",288,H-49,66,34,13,page?0xff395c99:0xffaab5c8,false,true);
        label(g,L"下一页",357,H-49,66,34,13,page+1<pages()?0xff395c99:0xffaab5c8,false,true);
    }
}
int hit(POINT p){
    int x=MulDiv(p.x,96,dpi),y=MulDiv(p.y,96,dpi);
    if(x>=385&&x<=425&&y>=16&&y<=54)return Close;
    if(editing>=0){
        if(y>=253&&y<=297){
            if(x>=311&&x<=421)return Commit;
            if(x>=209&&x<=300)return Cancel;
            if(x>=20&&x<=104&&editing<Accounts::count)return Hide;
        }
        return -1;
    }
    if(y>=61&&y<=101){
        if(x>=309&&x<=421)return archived?Toggle:Add;
        if(x>=210&&x<=302&&!archived&&Accounts::total(true))return Toggle;
    }
    if(x>=23&&x<=421&&y>=112){
        int i=(y-112)/84;
        if(i<rows()&&(y-112)%84<=74)return x>=346?Edit+i:i;
        if(y>=H-49&&y<=H-15){
            if(x>=288&&x<354&&page>0)return Prev;
            if(x>=357&&page+1<pages())return Next;
        }
    }
    return -1;
}
int keyChoice(WPARAM k){
    if(k==VK_ESCAPE)return archived?Toggle:Close;
    if(k==VK_RIGHT||k==VK_NEXT)return Next;
    if(k==VK_LEFT||k==VK_PRIOR)return Prev;
    if(k==VK_F2&&rows()&&!archived)return Edit+max(selected,0);
    if(k=='N'&&!archived)return Add;
    if(k>=VK_NUMPAD1&&k<=VK_NUMPAD9)k=k-VK_NUMPAD1+'1';
    return k>='1'&&k<'1'+rows()?(int)(k-'1'):-1;
}
void resizeList(HWND w){
    page=max(0,min(page,pages()-1));
    hover=pressed=selected=-1;
    H=editing>=0?324:height();
    RECT r;GetWindowRect(w,&r);
    MONITORINFO info={sizeof(info)};GetMonitorInfoW(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST),&info);
    int top=max(info.rcWork.top,min(r.top,info.rcWork.bottom-px(H)));
    SetWindowPos(w,nullptr,r.left,top,px(W),px(H),SWP_NOACTIVATE|SWP_NOZORDER);
    InvalidateRect(w,nullptr,FALSE);
}
void sizeField(){
    if(!field)return;
    MoveWindow(field,px(37),px(161),px(370),px(25),TRUE);
    HFONT f=CreateFontW(-px(17),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
    SendMessageW(field,WM_SETFONT,(WPARAM)f,TRUE);
    if(inputFont)DeleteObject(inputFont);
    inputFont=f;
}
void endEdit(HWND w){
    HWND old=field;field=nullptr;
    if(old)DestroyWindow(old);
    if(inputFont)DeleteObject(inputFont);
    inputFont=nullptr;editing=-1;issue=nullptr;
    resizeList(w);SetFocus(w);
}
void startEdit(HWND w,int index){
    editing=index;issue=nullptr;resizeList(w);
    field=CreateWindowExW(0,L"EDIT",index==Accounts::count?L"":Accounts::items[index].name,
        WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,0,0,0,0,w,(HMENU)500,instance,nullptr);
    if(!field){endEdit(w);return;}
    sizeField();SendMessageW(field,EM_SETLIMITTEXT,256,0);
    SendMessageW(field,EM_SETSEL,0,-1);SetFocus(field);
}
void choose(HWND w,int action){
    if(action<0)return;
    if(action==Close){DestroyWindow(w);return;}
    if(editing>=0){
        if(action==Cancel){endEdit(w);return;}
        if(action!=Commit&&action!=Hide)return;
        wchar_t name[257];GetWindowTextW(field,name,257);
        bool hide=action==Hide;
        if(hide&&editing>=Accounts::count)return;
        issue=Accounts::update(editing,hide?Accounts::items[editing].name:name,hide);
        if(issue){InvalidateRect(w,nullptr,FALSE);SetFocus(field);return;}
        int pos=hide?-1:Accounts::position(editing);
        if(!hide)page=pos/PageSize;
        endEdit(w);
        if(!hide)selected=pos%PageSize;
        return;
    }
    if(action==Add){startEdit(w,Accounts::count);return;}
    if(action==Toggle){archived=!archived;page=0;resizeList(w);return;}
    if(action==Prev||action==Next){
        page+=action==Prev?-1:1;resizeList(w);return;
    }
    bool edit=action>=Edit;
    int row=edit?action-Edit:action;
    if(row<0||row>=rows())return;
    int slot=slotAt(row);
    auto &a=Accounts::items[slot];
    if(archived){
        auto error=Accounts::update(slot,a.name,false);
        if(error){MessageBoxW(w,error,title,MB_ICONINFORMATION);return;}
        archived=false;
        int pos=Accounts::position(slot);page=pos/PageSize;
        resizeList(w);selected=pos%PageSize;return;
    }
    if(edit){startEdit(w,slot);return;}
    SetCursor(LoadCursorW(nullptr,IDC_WAIT));
    known=Profiles::scan();
    if(a.needsRestart){
        SetCursor(LoadCursorW(nullptr,IDC_ARROW));
        MessageBoxW(w,L"这个账号仍在使用旧的启动方式，Skydive 可能报错 15700。\n\n请先保存任务，再从该账号的应用菜单或系统托盘完全退出，然后用口袋重新打开。只关闭窗口可能仍会在后台运行。\n\n口袋不会强制结束进程。",title,MB_ICONINFORMATION|MB_OK);
        if(Profiles::focus(a.window))DestroyWindow(w);
        else InvalidateRect(w,nullptr,FALSE);
        return;
    }
    if(!Profiles::focus(a.window)){
        auto error=Profiles::launch(slot);
        if(error){
            SetCursor(LoadCursorW(nullptr,IDC_ARROW));
            MessageBoxW(w,error,title,MB_ICONINFORMATION|MB_OK);
            InvalidateRect(w,nullptr,FALSE);return;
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
        sizeField();InvalidateRect(w,nullptr,FALSE);return 0;}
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
    case WM_COMMAND:
        if(field&&(HWND)lp==field&&HIWORD(wp)==EN_CHANGE&&issue){
            issue=nullptr;InvalidateRect(w,nullptr,FALSE);
        }
        return 0;
    case WM_MOUSEWHEEL:
        if(editing<0 && pages()>1)choose(w,GET_WHEEL_DELTA_WPARAM(wp)>0?Prev:Next);
        return 0;
    case WM_KEYDOWN:
        if(lp&(1LL<<30))return 0;
        if(editing>=0){
            if(wp==VK_ESCAPE)choose(w,Cancel);
            else if(wp==VK_RETURN)choose(w,Commit);
            else SetFocus(field);
            return 0;
        }
        if(wp==VK_TAB||wp==VK_UP||wp==VK_DOWN){
            if(!rows())return 0;
            bool back=wp==VK_UP||(wp==VK_TAB&&GetKeyState(VK_SHIFT)<0);
            int idx=selected<0?(back?rows()-1:0):selected+(back?-1:1);
            if(idx<0&&page>0){choose(w,Prev);idx=rows()-1;}
            if(idx>=rows()&&page+1<pages()){choose(w,Next);idx=0;}
            selected=(idx+rows())%rows();hover=-1;
            InvalidateRect(w,nullptr,FALSE);return 0;
        }
        choose(w,(wp==VK_RETURN||wp==VK_SPACE)?selected:keyChoice(wp));return 0;
    case WM_DESTROY:if(inputFont)DeleteObject(inputFont);PostQuitMessage(0);return 0;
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
    if(!Accounts::load()){
        MessageBoxW(nullptr,L"无法读取账号列表，请检查用户目录下 .codex-pocket 中的 accounts.tsv。原文件已保留。",title,MB_ICONERROR);
        return 1;
    }
    H=height();
    WNDCLASSW wc={};
    wc.lpfnWndProc=proc;wc.hInstance=inst;wc.lpszClassName=cls;
    wc.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(1));wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    RegisterClassW(&wc);
    RECT area={};SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
    HWND w=CreateWindowExW(WS_EX_APPWINDOW,cls,title,WS_POPUP|WS_CLIPCHILDREN|WS_SYSMENU|WS_MINIMIZEBOX,
        (area.right+area.left-px(W))/2,(area.bottom+area.top-px(H))/2,px(W),px(H),nullptr,nullptr,inst,nullptr);
    if(!w)return 1;
    ShowWindow(w,SW_SHOWNORMAL);UpdateWindow(w);
    MSG m;
    while(GetMessageW(&m,nullptr,0,0)>0){
        if(field&&m.hwnd==field&&m.message==WM_KEYDOWN&&(m.wParam==VK_ESCAPE||m.wParam==VK_RETURN)){
            if(!(m.lParam&(1LL<<30)))choose(w,m.wParam==VK_ESCAPE?Cancel:Commit);
            continue;
        }
        TranslateMessage(&m);DispatchMessageW(&m);
    }
    GdiplusShutdown(token);CoUninitialize();if(lock)CloseHandle(lock);return 0;
}
#endif
