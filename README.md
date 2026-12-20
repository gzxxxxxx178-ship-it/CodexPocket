# Codex 口袋

在 Windows 上为多个 ChatGPT / Codex 账号创建独立的桌面入口。账号名称自己取，点击即可打开或切换窗口。选择完成后启动器退出。

**[下载 Windows x64 便携版 · 1.2.1](https://github.com/gzxxxxxx178-ship-it/CodexPocket/releases/download/v1.2.1/CodexPocket-v1.2.1-win-x64.zip)**　·　[版本记录与 SHA-256](https://github.com/gzxxxxxx178-ship-it/CodexPocket/releases/latest)

![示例账号列表](docs/preview.png)

## 开始使用

1. 先安装并启动一次含 Codex 的官方 ChatGPT Windows 桌面版（软件包 OpenAI.Codex）。下载上方 ZIP，全部解压，双击 `CodexPocket.exe`。
2. 点 **＋ 添加账号**，输入例如“工作”的名称并保存。点新卡片，在官方窗口登录相应账号。添加入口不会自动注册新账号。
3. 用 **编辑** 改名或隐藏入口。点 **已隐藏 → 恢复** 可找回原有入口。改名和隐藏都不会更换登录目录。
4. 每页最多显示四个账号。用滚轮或左右键翻页，按 **1–4** 打开当前页对应的账号，按 **N** 添加，按 **F2** 编辑选中项。Esc 取消或退出。

## 升级与 Skydive 修复

v1.2.1 修复了独立账号启动时缺少 Windows 应用包身份的问题。旧实例调用 Skydive 时可能出现“该进程没有程序包标识符”（15700）。

1. 保存独立账号中正在运行的任务，完全退出该账号的 ChatGPT 实例。只点关闭按钮有时会让它留在托盘。
2. 将新版选择器放回原位置，重新打开该账号。橙色“需重启以使用 Skydive”说明旧实例仍在运行。选择器不会强制结束它。
3. 若找不到 `chatgpt-desktop.exe`，检查官方应用安装状态和 Windows 设置中的“应用执行别名”。不要直接运行安装目录里的 ChatGPT.exe 来代替这个入口。

### 账号目录

升级不会迁移账号数据。主号沿用官方默认环境，副号继续使用 `%USERPROFILE%\.codex-secondary`。这两个入口也可以改名。

新增账号使用 `%USERPROFILE%\.codex-pocket` 下的独立编号目录，列表保存在其中的 `accounts.tsv`。该文件包含本机显示名称、编号和隐藏状态。请保留列表和对应目录。只分享发布的 ZIP，切勿分享本机账号目录。

## 适用范围

- 第三方启动器，与 OpenAI 无隶属关系。仅提供本地入口，不包含客户端或账号。Windows 11 x64 已实测。官方客户端版本变化可能影响多开，请核实实际登录身份。
- “窗口已打开”只表示检测到窗口。多个账号使用相同 Windows 用户权限，可访问相同文件。避免同时修改同一项目。隐藏不会注销账号。
- 1.2.0 版本在本机打开选择页 4 秒后的工作集中位数为 **19.98 MiB**，不包括官方应用。详见[测试记录](docs/roadmap.md)。
- EXE 未签名。可用 PowerShell 的 `Get-FileHash` 将 ZIP 哈希与发布页 SHA-256 比对。请遵守系统安全提示。

[使用说明](docs/使用说明.txt) · [设计](design/architecture.md) · [本地构建与测试](docs/README.md)
