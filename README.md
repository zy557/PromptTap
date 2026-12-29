# PromptTap

**一键呼出，回车复制。** Windows 本地提示词工具，支持分类、置顶和动态模板。

[下载 Windows x64 便携版](https://github.com/zy557/PromptTap/releases/latest/download/PromptTap-Windows-x64.zip) · Windows 10 / 11 · 免安装

解压运行 `PromptTap.exe`。按 **Ctrl + Alt + P** 呼出，输入关键词，用 **↑ ↓** 选择。搜 `lwrs` 可找到标题“论文润色”。默认键被占用时，以标题栏为准。

| 操作 | 快捷键 |
| --- | --- |
| 复制 / 粘贴到原窗口 | `Alt + Enter` / `Shift + Enter` |
| 新建 / 副本 / 保存 | `Ctrl + N` / `Ctrl + D` / `Ctrl + S` |
| 编辑标题 / 编辑正文 | `F2` / `Ctrl + E` |
| 筛选分类 / 设置分类 / 置顶 | `Ctrl + G` / `Ctrl + M` / `Ctrl + P` |
| 模板 / 文内查找 / 下一处 | `Ctrl + T` / `Ctrl + L` / `F3` |
| 收起 / 退出 | `Esc` / `Ctrl + Q` |

**试用模板**　复制一段论文摘要，按 `Ctrl + T` → **从科研示例新建** → **模拟审稿**，保存后按回车。填写会议和关注点，确认预览即可复制。填写值不会写回模板。

置顶优先，其余按最近保存或使用时间排列。每条提示词是 `prompts/` 里的 UTF-8 文本，兼容旧版。右下角箭头可切换回车行为，右上角 **…** 可创建按需启动快捷方式。

<details>
<summary>模板、长文与智能体写入</summary>

在模板菜单中启用变量或直接插入占位符。支持 `[[Input=领域|机器学习]]`、`{clipboard}` / `[[Clipboard]]`、`{date}`、`{time}`、`{datetime}` 和 `{cursor}`。同名输入项只填一次，最多 8 项。`Ctrl + Shift + C` 可复制未展开的正文。

- 搜索框用空格组合多个词，首字母匹配常见简体汉字。按 `Ctrl + F` 返回搜索。文内用 `Shift + F3` 反向查找。
- 在搜索框或列表按 `Shift + Enter` 尝试粘贴。目标需支持 Ctrl + V。光标定位通过向左移动实现，最多 256 步。不同编辑器对换行和表情的处理可能有差异。
- 智能体可直接新建 UTF-8 的 `.txt`，每个文件一条，正文上限 100 万个 UTF-16 单元。没有未保存的编辑时自动刷新。
- 可选首行格式为 `#!PT1<TAB>标记<TAB>分类<TAB>标题`。将 `<TAB>` 换成实际制表符。标记可用 `-`、`P`（置顶）、`T`（模板）或 `PT`。分类最多 32 字符，标题最多 80 字符。第二行起为正文。无标记的旧文件保持纯文本，标题和分类不进入剪贴板。

模板预览会显示引用的剪贴板文本。确认使用后，结果会替换剪贴板内容。文件以明文保存在本机，删除后移到 `trash/`。

</details>

<details>
<summary>从源码编译</summary>

安装 MinGW-w64 和 PowerShell 7，确保 `gcc`、`windres` 在 PATH 中。运行 `./src/build.ps1` 即可生成 `PromptTap.exe`。

便携包另附独立脚本 `PromptTapMini.cmd`，使用 Windows PowerShell 收藏和复制正文，共用同一词库。Mini 仅复制原文，不展开模板。

</details>
