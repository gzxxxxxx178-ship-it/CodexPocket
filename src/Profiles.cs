using System;
using System.Diagnostics;
using System.IO;
using System.Management;
using System.Runtime.InteropServices;
using System.Text.RegularExpressions;

internal static class Profiles
{
    internal const string AppId = @"shell:AppsFolder\OpenAI.Codex_2p2nqsd0c76g0!App";
    internal static readonly string Root = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), ".codex-secondary");
    internal static readonly string Home = Path.Combine(Root, "CodexHome");
    internal static readonly string Data = Path.Combine(Root, "DesktopData");
    static readonly StringComparison Ignore = StringComparison.OrdinalIgnoreCase;

    internal static int Classify(string command)
    {
        if (String.IsNullOrWhiteSpace(command) || Regex.IsMatch(command,@"(?:^|\s)--type(?:=|\s)",RegexOptions.IgnoreCase)) return -1;
        if (command.IndexOf("--user-data-dir", Ignore) < 0) return 0;
        Match m = Regex.Match(command, @"(?:^|\s)""?--user-data-dir(?:=|\s+)""?([^""]+)""?(?:\s|$)", RegexOptions.IgnoreCase);
        if (m.Success && String.Equals(m.Groups[1].Value.TrimEnd('\\'), Data, Ignore)) return 1;
        return -1;
    }

    internal static IntPtr[] Windows()
    {
        IntPtr[] handles = new IntPtr[2];
        int session = Process.GetCurrentProcess().SessionId;
        using (var search = new ManagementObjectSearcher("SELECT ProcessId,CommandLine,ExecutablePath FROM Win32_Process WHERE Name='ChatGPT.exe' AND SessionId="+session))
        using (var result = search.Get())
        foreach(ManagementObject row in result)
        using (row) {
            string path = row["ExecutablePath"] as string;
            if (path == null || path.IndexOf(@"\OpenAI.Codex_",Ignore)<0 || !path.EndsWith(@"\app\ChatGPT.exe",Ignore)) continue;
            int i = Classify(row["CommandLine"] as string);
            if(i<0) continue;
            try {
                using(var p = Process.GetProcessById(Convert.ToInt32(row["ProcessId"]))) {
                    if (p.MainWindowHandle != IntPtr.Zero) handles[i]=p.MainWindowHandle;
                }
            } catch(ArgumentException) {} catch(InvalidOperationException) {}
        }
        return handles;
    }

    [DllImport("user32.dll")] static extern bool IsIconic(IntPtr hwnd);
    [DllImport("user32.dll")] static extern bool IsWindow(IntPtr hwnd);
    [DllImport("user32.dll")] static extern bool ShowWindowAsync(IntPtr hwnd,int cmd);
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr hwnd);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern bool FlashWindow(IntPtr hwnd, bool invert);

    internal static bool Focus(IntPtr hwnd)
    {
        if(!IsWindow(hwnd)) return false;
        if(IsIconic(hwnd)) ShowWindowAsync(hwnd,9);
        if(!SetForegroundWindow(hwnd) && GetForegroundWindow()!=hwnd) FlashWindow(hwnd,true);
        return true;
    }

    internal static string FindApp()
    {
        var info = new ProcessStartInfo(Path.Combine(Environment.SystemDirectory,@"WindowsPowerShell\v1.0\powershell.exe"),
            "-NoProfile -NonInteractive -Command \"[Console]::OutputEncoding=[Text.Encoding]::UTF8; (Get-AppxPackage -Name OpenAI.Codex | Select-Object -First 1).InstallLocation\"");
        info.CreateNoWindow=true; info.UseShellExecute=false;
        info.RedirectStandardOutput=true; info.StandardOutputEncoding=System.Text.Encoding.UTF8;
        using(var p=Process.Start(info)) {
            if(!p.WaitForExit(12000)) throw new TimeoutException("查找 ChatGPT 安装位置超时，请重试。");
            string dir = p.StandardOutput.ReadToEnd().Trim();
            if(p.ExitCode==0 && Path.IsPathRooted(dir)) {
                string file = Path.Combine(dir,@"app\ChatGPT.exe");
                if(File.Exists(file)) return file;
            }
        }
        throw new FileNotFoundException("未找到 ChatGPT 桌面版，请检查 Windows 应用安装状态。");
    }
    internal static ProcessStartInfo Plan(int i,string file)
    {
        if(i==0) return new ProcessStartInfo(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Windows),"explorer.exe"),AppId) {UseShellExecute=false};
        if(i!=1 || String.IsNullOrWhiteSpace(file)) throw new ArgumentException("无法识别此入口。");
        var info=new ProcessStartInfo(file,"--user-data-dir=\""+Data+"\"") {UseShellExecute=false,WorkingDirectory=Root};
        foreach(string key in new System.Collections.ArrayList(info.EnvironmentVariables.Keys))
            if(key.StartsWith("CODEX_",Ignore)||key.StartsWith("OPENAI_",Ignore)) info.EnvironmentVariables.Remove(key);
        info.EnvironmentVariables["CODEX_HOME"]=Home;
        info.EnvironmentVariables["CODEX_ELECTRON_USER_DATA_PATH"]=Data;
        return info;
    }
    internal static void Launch(int i)
    {
        string file = i==1 ? FindApp() : null;
        if(i==1) { Directory.CreateDirectory(Home); Directory.CreateDirectory(Data); }
        using(var p=Process.Start(Plan(i,file))) {
            if(p==null) throw new InvalidOperationException("无法启动，请重试。");
        }
    }
}
