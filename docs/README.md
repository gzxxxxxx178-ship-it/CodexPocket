# 维护
在项目目录用 Windows PowerShell 或 PowerShell 7 运行 .\build.ps1。构建前先关闭口袋选择页，ChatGPT 可保持打开。脚本使用系统 .NET Framework 4.x 的 C# 编译器及 WPF，无需下载依赖。
脚本先编译并运行 obj\Check.exe。测试会查询本机 ChatGPT 软件包以及本会话的进程，实际启动和切换操作使用模拟函数，生成预览 obj\preview.png 和图标。任一检查失败即停止。通过后生成 bin\CodexPocket.exe。桌面快捷方式指向此文件，移动程序后需重新创建快捷方式。
