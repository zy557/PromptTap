# PromptTap

**一键呼出，回车复制。** Windows 本地提示词工具，主程序仅 39 KiB。

[下载 Windows x64 便携版](https://github.com/zy557/PromptTap/releases/latest/download/PromptTap-Windows-x64.zip) · Windows 10 / 11 · 免安装

解压后运行 `PromptTap.exe`。按 **Ctrl + Alt + P** 呼出，输入关键词，按 **↑ ↓** 选择，**Enter** 复制并收起。回到输入框按 **Ctrl + V** 粘贴。

| 操作 | 快捷键 |
| --- | --- |
| 新建 / 保存 | `Ctrl + N` / `Ctrl + S` |
| 保存并复制 | `Ctrl + Enter` |
| 收起 / 退出 | `Esc` / `Ctrl + Q` |

- **最近用过的排在最前。** 新建、保存和复制都会更新顺序。
- **文件保存在本机。** 每条提示词是 `prompts/` 下的一个 UTF-8 文本文件。智能体也能直接写入 `.txt`，窗口会自动刷新。
- **快捷键可改。** 点击右上角 **…** 更换组合键，或创建按需启动快捷方式，收起即退出。

<details>
<summary>从源码编译</summary>

安装 MinGW-w64 和 PowerShell 7，确保 `gcc`、`windres` 在 PATH 中。运行 `./src/build.ps1` 即可生成 `PromptTap.exe`。

便携包另附独立脚本 `PromptTapMini.cmd`，使用 Windows PowerShell 的列表窗口收藏和复制提示词，共用同一词库。

</details>
