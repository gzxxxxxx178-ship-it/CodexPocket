using System;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Threading;
using System.IO;
using System.Threading;
using System.Diagnostics;

class Check
{
    static void Test(bool ok,string name) {if(!ok)throw new Exception(name);Console.WriteLine("PASS "+name);}
    static byte[] Png(FrameworkElement v,int w,int h)
    {
        v.Measure(new Size(w,h));v.Arrange(new Rect(0,0,w,h));v.UpdateLayout();
        var bmp=new RenderTargetBitmap(w,h,96,96,PixelFormats.Pbgra32);
        bmp.Render(v);
        var enc=new PngBitmapEncoder();enc.Frames.Add(BitmapFrame.Create(bmp));
        using(var ms=new MemoryStream()){enc.Save(ms);return ms.ToArray();}
    }
    static void Icon(Pocket p) {
        var logo=(Viewbox)((StackPanel)((Grid)p.View.FindName("Header")).Children[0]).Children[0];
        var sizes=new int[]{16,24,32,48,64,128,256};
        using(var writer=new BinaryWriter(File.Create("obj/pocket.ico"))) {
            writer.Write((short)0);writer.Write((short)1);writer.Write((short)sizes.Length);
            int pos=6+16*sizes.Length;
            foreach(int sz in sizes) {
                logo.Width=logo.Height=sz;
                var bytes=Png(logo,sz,sz);
                writer.Write((byte)sz);writer.Write((byte)sz);writer.Write((short)0);
                writer.Write((short)1);writer.Write((short)32);writer.Write(bytes.Length);writer.Write(pos);
                long prev=writer.BaseStream.Position;
                writer.BaseStream.Position=pos;writer.Write(bytes);pos+=bytes.Length;writer.BaseStream.Position=prev;
            }
        }
    }
    static void Pump(Pocket p) {
        var t=Stopwatch.StartNew();
        while(p.Busy && t.ElapsedMilliseconds<3500) {
            Dispatcher.CurrentDispatcher.Invoke(DispatcherPriority.Background,new Action(()=>{}));
            Thread.Sleep(5);
        }
        Test(!p.Busy,"action completed");
    }
    static void Click(Pocket p,int i){p.Cards[i].RaiseEvent(new RoutedEventArgs(Button.ClickEvent));}
    [STAThread] static int Main() {
        try {
            var app=new Application{ShutdownMode=ShutdownMode.OnExplicitShutdown};
            SynchronizationContext.SetSynchronizationContext(new DispatcherSynchronizationContext(Dispatcher.CurrentDispatcher));var model=new Pocket();
            Icon(new Pocket());
            var windows=Profiles.Windows();
            Console.WriteLine("Live windows: main="+windows[0]+", secondary="+windows[1]);
            model.Display(windows);
            var body=(FrameworkElement)model.View.Content;
            File.WriteAllBytes("obj/preview.png",Png(body,426,380));
            Test(Profiles.Classify("ChatGPT.exe")==0 && Profiles.Classify(null)<0,"default profile");
            Test(Profiles.Classify("app --user-data-dir=Other")<0 && Profiles.Classify("app --type=renderer")<0,"reject unrelated windows");
            string file=Profiles.FindApp();
            var plan=Profiles.Plan(1,file);
            Test(Profiles.Classify("app "+plan.Arguments)==1 && plan.EnvironmentVariables["CODEX_HOME"]==Profiles.Home && plan.EnvironmentVariables["CODEX_ELECTRON_USER_DATA_PATH"]==Profiles.Data,"installed app + secondary profile");
            Test(Profiles.Plan(0,null).Arguments==Profiles.AppId,"registered primary");
            for(int i=0;i<4;i++) {
                var p=new Pocket();
                int started=-1,focused=-1;
                bool fail=i==1;
                string err=null;
                IntPtr[] mock={i==2 ? IntPtr.Zero : new IntPtr(10), i==3 ? new IntPtr(11) : IntPtr.Zero};
                p.Scan=()=>mock;
                p.Focus=h=>{focused=h.ToInt32();return true;};
                p.Start=k=>{if(fail)throw new IOException("test");started=k;mock[k]=new IntPtr(10+k);};
                p.Failure=s=>err=s;
                p.View.Opacity=0;p.View.ShowActivated=false;p.View.ShowInTaskbar=false;p.View.Show();
                if(fail){Click(p,1);Pump(p);Test(err=="test" && p.View.IsVisible,"failed launch permits retry");fail=false;}
                if(i==0||i==3)Click(p,i%2);else p.Shortcut(i==1 ? Key.D2 : Key.D1);
                Pump(p);
                Test(!p.View.IsVisible && focused==10+(i%2) && started==(i==0||i==3?-1:(i%2)),"selection "+i);
            }
            var esc=new Pocket();esc.Scan=()=>new IntPtr[2];esc.View.ShowInTaskbar=false;esc.View.ShowActivated=false;esc.View.Opacity=0;esc.View.Show();Test(esc.Shortcut(Key.Escape) && !esc.View.IsVisible,"escape");
            return 0;
        }catch(Exception e){Console.Error.WriteLine(e.GetType().FullName);Console.Error.WriteLine(e.Message);Console.Error.WriteLine(e.StackTrace);return 1;}
    }
}
