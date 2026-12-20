# 设计

1.1 使用 Win32 消息循环与 GDI+ 绘制选择页。图标和两张风景图随 EXE 打包，绘制缓冲在重绘后释放。通过互斥量限制同一会话中的选择器实例。没有常驻服务和定时轮询。

窗口激活时，以及选择入口时，通过 WMI 查询当前 Windows 会话的 ChatGPT 桌面进程。按官方安装路径、进程类型和数据目录过滤，再定位可见窗口。已打开时恢复窗口并尝试切换前台。系统限制抢占焦点时会提示任务栏。

启动前用 Windows 应用包 API 定位 OpenAI.Codex。主号通过注册的应用入口启动。副号自 1.2.1 起改用官方桌面应用执行别名，显式构造子进程环境，仅给副号设置 CODEX_HOME、CODEX_ELECTRON_USER_DATA_PATH 和 --user-data-dir。创建副号目录失败时提示用户，禁止回退到主号。启动请求成功提交后立即退出，无法预判官方客户端后续登录状态。

## 1.2 多账号

Accounts 使用动态列表。未配置时只生成原主号和副号两个内存条目，不读取任何登录凭据。新增条目生成 GUID，改名及隐藏只更新显示字段。旧的两个保留标识和登录目录保持不变，新增账号分别使用 %USERPROFILE%\.codex-pocket\{GUID}\CodexHome 和 DesktopData。启动进程前按条目标识派生路径，不将名称用于路径或命令行。点击已打开的卡片时按 DesktopData 完整路径匹配窗口。

首次保存时生成 UTF-8 的 accounts.tsv。每行是唯一标识、隐藏标记和名称，字段用制表符分隔。保存使用同目录临时文件，刷盘成功后替换，写入失败则撤销内存变更。加载时校验标识、名称和重复项，无法读取或解析时拒绝覆盖。文件大小上限为 1 MiB。隐藏不清理登录数据。界面每页 4 项，按需绘制当前页。

## 1.2.1 应用包身份

旧版直接用 CreateProcessW 启动安装目录中的 ChatGPT.exe。在测试机上，独立账号进程的 GetPackageFamilyName 返回 [APPMODEL_ERROR_NO_PACKAGE 15700](https://learn.microsoft.com/en-us/windows/win32/debug/system-error-codes--12000-15999-)，主号通过系统入口启动时则返回 0。

新版通过 FOLDERID_LocalAppData 获取当前用户的 Microsoft/WindowsApps 目录，只解析 OpenAI.Codex_2p2nqsd0c76g0 包族目录中的 chatgpt-desktop.exe。打开重解析点检查 IO_REPARSE_TAG_APPEXECLINK。不给普通 EXE 或 PATH 搜索结果传入账号启动参数。别名不可用时直接报错。

进程创建后使用 [GetPackageFamilyName](https://learn.microsoft.com/en-us/windows/win32/api/appmodel/nf-appmodel-getpackagefamilyname) 与预期包族比较。窗口扫描也检查独立账号的旧进程，检测到 15700 时提示完全退出后重开，包括仍在后台的实例。needsRestart 只保存在运行时，不写入账号列表。
