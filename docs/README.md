# 构建与测试

开发环境使用 Windows x64、PowerShell 7 及 Zig 0.14.1 官方 Windows x64 工具链。运行成品无需单独安装这些工具。

1. 在项目根目录执行 `.\build.ps1 -Zig 'C:\tools\zig\zig.exe'`，也可将 zig 放入 PATH 后直接运行 `.\build.ps1`。
2. 构建使用 Zig 自带的 C++ 前端和资源编译器，先运行 src/test.cpp，生成 obj/preview-native.png，然后生成 bin/CodexPocket.exe。测试会显示检测到的应用与窗口布尔值，不执行账号登录。
3. 运行 .\measure.ps1。默认独立启动三次，每次等界面就绪后再等待 4 秒，读工作集、专用字节和 CPU 时间，然后关闭该次测试启动的选择器。也可用 -File 指定此前版本。
4. 运行 .\package.ps1。从清单创建 ZIP，再解压到带中文和空格的新目录，验证哈希、启动、重复打开和关闭。dist 目录生成 ZIP 与校验文件。

验收前先关闭选择器，可保留官方应用窗口。编译器缓存、发布构建和测试输出均不进入仓库。

1.2 在 obj 下使用带随机标识的独立测试目录，运行原生编辑控件、分页、名称校验和账号列表持久化测试。测试程序作为替代客户端子进程检查独立启动目录和环境变量，不打开真实登录页。obj/multi.png 使用合成名称，可用于文档。真实个人账号目录与测试输出不参与打包。

1.2.1 增加执行别名检查。普通 EXE 不应通过应用别名验证。独立测试进程没有应用包身份，预期返回 15700。测试不会尝试修改别名、登录或结束用户进程。

实机回归时使用空白的临时用户目录，通过 Profiles::launch 启动独立入口。确认窗口匹配独立 DesktopData、状态文件出现在对应 CodexHome 中，GetPackageFamilyName 返回 0 并匹配预期包族，GetApplicationUserModelId 返回 OpenAI.Codex_2p2nqsd0c76g0!App。账号内的 Skydive 操作需要已登录的用户进行验证。
