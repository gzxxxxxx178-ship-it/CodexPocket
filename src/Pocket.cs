using System;
using System.IO;
using System.Reflection;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Shapes;
using System.Windows.Input;
using System.Windows.Threading;
using System.Threading;
using System.Threading.Tasks;

internal sealed class Pocket
{
    internal Window View;
    internal Button[] Cards;
    internal TextBlock Hint;
    internal Func<IntPtr[]> Scan = Profiles.Windows;
    internal Func<IntPtr,bool> Focus = Profiles.Focus;
    internal Action<int> Start = Profiles.Launch;
    internal Action<string> Failure;
    internal bool Busy;
    readonly DispatcherTimer timer = new DispatcherTimer();
    bool checking;
    T Get<T>(string name) where T:class {return (T)View.FindName(name);}

    internal Pocket()
    {
        using(Stream stream=Assembly.GetExecutingAssembly().GetManifestResourceStream("Pocket.xaml"))
            View=(Window)XamlReader.Load(stream);
        Cards = new Button[]{Get<Button>("First"),Get<Button>("Second")};
        Hint=Get<TextBlock>("Hint");
        Failure=msg=>MessageBox.Show(View,msg,"Codex 口袋",MessageBoxButton.OK,MessageBoxImage.Information);
        Get<Button>("Exit").Click+=(s,e)=>View.Close();
        Get<Grid>("Header").MouseLeftButtonDown+=(s,e)=>{if(e.LeftButton==MouseButtonState.Pressed) View.DragMove();};
        Cards[0].Click+=(s,e)=>Choose(0);
        Cards[1].Click+=(s,e)=>Choose(1);
        View.PreviewKeyDown+=(s,e)=>{if(!e.IsRepeat && Keyboard.Modifiers==ModifierKeys.None) e.Handled=Shortcut(e.Key);};
        timer.Interval=TimeSpan.FromSeconds(3);
        timer.Tick+=(s,e)=>Refresh();
        View.Loaded+=(s,e)=>{Refresh();timer.Start();};
        View.Closed+=(s,e)=>timer.Stop();
    }
    internal bool Shortcut(Key key)
    {
        if(key==Key.Escape) View.Close();
        else if(key==Key.D1||key==Key.NumPad1) Choose(0);
        else if(key==Key.D2||key==Key.NumPad2) Choose(1);
        else return false;
        return true;
    }
    internal void Display(IntPtr[] windows)
    {
        for(int i=0;i<2;i++) {
            bool active=windows!=null && windows[i]!=IntPtr.Zero;
            Get<TextBlock>("Label"+i).Text=windows==null?"打开或切换窗口":(active?"窗口已打开":"点击打开");
            Get<Ellipse>("Dot"+i).Fill=new SolidColorBrush(active?Color.FromRgb(18,163,121):Color.FromRgb(166,177,194));
        }
    }
    async void Refresh()
    {
        if(checking||Busy)return;
        checking=true;
        try {Display(await Task.Run(Scan));}catch {Display(null);}
        finally { checking=false; }
    }
    internal async void Choose(int i)
    {
        if(Busy)return;
        Busy=true;
        Hint.Text=i==0?"正在打开主号…":"正在打开副号…";
        try {
            IntPtr[] windows=null;
            try {windows=await Task.Run(Scan);} catch {}
            if(!View.IsVisible)return;
            if(windows!=null && windows[i]!=IntPtr.Zero && Focus(windows[i])) {View.Close();return;}
            await Task.Run(()=>Start(i));
            if(!View.IsVisible)return;
            for(int n=0;n<30;n++) {
                await Task.Delay(400);
                if(!View.IsVisible)return;
                try {windows=await Task.Run(Scan);}catch {View.Close();return;}
                if(windows[i]!=IntPtr.Zero && Focus(windows[i])) { View.Close();return; }
            }
            throw new TimeoutException("还没检测到对应窗口，请查看任务栏或稍后重试。");
        }catch(Exception ex) {
            if(View.IsVisible) {Hint.Text="打开失败，可重新选择";Failure(ex.Message);}
        }finally{Busy=false;}
    }
    [STAThread] public static void Main()
    {
        try {
            using(var mutex=new Mutex(true,@"Local\CodexPocket_9bb8f790",out created)) {
                if(!created) {
                    var current=System.Diagnostics.Process.GetCurrentProcess();
                    foreach(var p in System.Diagnostics.Process.GetProcessesByName(current.ProcessName))
                    using(p) if(p.Id!=current.Id && p.SessionId==current.SessionId && Profiles.Focus(p.MainWindowHandle))return;
                    return;
                }
                var app=new Application();
                app.Run(new Pocket().View);
            }
        } catch(Exception ex){MessageBox.Show(ex.GetBaseException().Message,"Codex 口袋");}
    }
    static bool created;
}
