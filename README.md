# Codex 口袋

Windows 上的双账号桌面启动器。用主号和副号分别打开 ChatGPT 桌面版，或直接切回已打开的窗口。选择完成后启动器退出。

**[下载 Windows x64 便携版 · 1.1.0](https://github.com/gzxxxxxx178-ship-it/CodexPocket/releases/download/v1.1.0/CodexPocket-v1.1.0-win-x64.zip)**　·　[发布记录与 SHA-256](https://github.com/gzxxxxxx178-ship-it/CodexPocket/releases/latest)

![两个独立的账号入口](docs/preview.png)

## 开始使用

1. 先安装并启动一次官方 ChatGPT Windows 桌面版，需包含 Codex，软件包名为 OpenAI.Codex。
2. 下载上面的便携包，全部解压到固定文件夹，双击 `CodexPocket.exe`。可以右键为它创建桌面快捷方式。
3. 选择主号或副号，或按 **1**、**2**。主号沿用默认环境，副号首次打开时请在官方窗口登录另一个账号，注意核对浏览器选择的邮箱。按 **Esc** 退出选择页。

本工具独立开发，与 OpenAI 无隶属关系。便携包不含官方客户端或账号。实测 Windows 11 x64 与 OpenAI.Codex 26.1215.2850.0。应用更新可能改变启动参数或目录结构。如窗口未按预期分开，请先核对实际登录账号。

## 数据与资源

- 主号使用应用默认目录。副号数据保存在 `%USERPROFILE%\.codex-secondary`。本工具不读取登录凭据。只转发发布的 ZIP，切勿分享账号数据目录。
- “窗口已打开”只表示检测到窗口。两套环境仍使用同一 Windows 用户权限，能访问相同文件。避免同时编辑同一个项目。
- 在一台 Windows 11 电脑上，选择页打开 4 秒后的工作集中位数为 **20.61 MiB**，此前版本为 135.36 MiB。测量只包含启动器。详见[实测结果](docs/roadmap.md)。
- EXE 未签名。可用 PowerShell 的 `Get-FileHash` 核验 ZIP 与发布页提供的 SHA-256。请遵守系统安全提示。

[使用说明](docs/使用说明.txt) · [设计](design/architecture.md) · [本地构建和测试](docs/README.md)
