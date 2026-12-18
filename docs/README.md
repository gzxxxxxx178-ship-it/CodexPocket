# 构建与测试

开发环境使用 Windows x64、PowerShell 7 及 Zig 0.14.1 官方 Windows x64 工具链。运行成品无需单独安装这些工具。

1. 在项目根目录执行 `.\build.ps1 -Zig 'C:\tools\zig\zig.exe'`，也可将 zig 放入 PATH 后直接运行 `.\build.ps1`。
2. 构建使用 Zig 自带的 C++ 前端和资源编译器，先运行 src/test.cpp，生成 obj/preview-native.png，然后生成 bin/CodexPocket.exe。测试会显示检测到的应用与窗口布尔值，不执行账号登录。
3. 运行 .\measure.ps1。默认独立启动三次，每次等界面就绪后再等待 4 秒，读工作集、专用字节和 CPU 时间，然后关闭该次测试启动的选择器。也可用 -File 指定此前版本。
4. 运行 .\package.ps1。从清单创建 ZIP，再解压到带中文和空格的新目录，验证哈希、启动、重复打开和关闭。dist 目录生成 ZIP 与校验文件。

验收前先关闭选择器，可保留官方应用窗口。编译器缓存、发布构建和测试输出均不进入仓库。
