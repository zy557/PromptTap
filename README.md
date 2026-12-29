# PromptTap

**一键呼出，回车复制。** 轻量的 Windows 提示词工具，支持自定义快捷键和 24 个离线模板。

[下载 Windows x64 便携版](https://github.com/zy557/PromptTap/releases/latest/download/PromptTap-Windows-x64.zip) · [历史版本](https://github.com/zy557/PromptTap/releases) · Windows 10 / 11 · 免安装

解压后运行 `PromptTap.exe`。按 `Ctrl + Alt + P` 呼出，输入关键词，用 `↑` `↓` 选择，按 `Enter` 复制。置顶优先，其余按最近保存或使用时间排列。

## 快捷键

按 `Ctrl + ,` 或点右上角 **… → 快捷键设置**。选中操作，按 `Tab` 或点击右侧按键框，按下新组合并保存。支持清除、冲突提示和恢复默认设置。

| 操作 | 默认快捷键 |
| --- | --- |
| 打开模板库 / 插入变量 | `Ctrl + B` / `Ctrl + T` |
| 仅复制 / 粘贴到原窗口 | `Alt + Enter` / `Ctrl + Shift + Enter` |
| 正文换行 | `Enter` 或 `Shift + Enter` |
| 新建 / 副本 / 保存 | `Ctrl + N` / `Ctrl + D` / `Ctrl + S` |
| 编辑标题 / 编辑正文 | `F2` / `Ctrl + E` |
| 搜索 / 文内查找 | `Ctrl + F` / `Ctrl + L` |
| 筛选分类 / 设置分类 / 置顶 | `Ctrl + G` / `Ctrl + M` / `Ctrl + P` |
| 收起 / 退出 | `Esc` / `Ctrl + Q` |

> [!TIP]
> 从 v1.1 升级后，`Shift + Enter` 保留给换行。右下角箭头可切换搜索框和列表的回车行为。常驻唤起键以标题栏显示为准。

## 试用模板

1. 复制一段审稿意见和修改记录，按 `Ctrl + B` 搜索「逐条回复」。
2. 查看正文和来源，选 **用此模板新建**，按 `Ctrl + S` 加入个人词库。
3. 按 `Enter`，填写回复语言。确认预览后，复制展开的提示词。填写值不会写回模板。

<details>
<summary>搜索、模板变量与长文本</summary>

- 空格分隔多个关键词。搜 `lwrs` 可找到标题「论文润色」。模板库还支持按分类和来源查找，例如 `Fabric`。
- 在模板菜单中启用变量，支持 `[[Input=领域|机器学习]]`、`{clipboard}` / `[[Clipboard]]`、`{date}`、`{time}`、`{datetime}` 和 `{cursor}`。同名输入项只填一次，最多 8 项。`Ctrl + Shift + C` 复制原文。
- 正文内用 `F3` / `Shift + F3` 查找下一处或上一处。自动粘贴要求原输入框支持 `Ctrl + V`。光标定位最多向左移动 256 步，不同编辑器处理换行和表情的方式可能有差异。
- 模板预览会显示引用的剪贴板文本。确认使用后，结果会替换剪贴板内容。

</details>

<details>
<summary>升级、本地存储与智能体写入</summary>

退出旧版，替换程序文件，保留 `prompts/` 和 `prompttap.ini`。设置保存在程序旁的 INI 文件里。右上角 **…** 可创建按需启动的桌面快捷方式，此模式的启动键在 Windows 快捷方式属性中修改。

每条提示词是 `prompts/` 中的一个 UTF-8 纯文本文件，删除后移到 `trash/`。智能体可直接新建 `.txt`，正文最多 100 万个 UTF-16 单元。没有未保存的编辑时自动刷新。

可选首行格式为 `#!PT1<TAB>标记<TAB>分类<TAB>标题`。将 `<TAB>` 换成实际制表符。标记可用 `-`、`P`（置顶）、`T`（模板）或 `PT`。分类最多 32 字符，标题最多 80 字符。第二行起为正文。无标记的旧文件保持纯文本，标题和分类不进入剪贴板。

</details>

<details>
<summary>从源码编译</summary>

安装 MinGW-w64 和 PowerShell 7，确保 `gcc`、`windres` 在 PATH 中。运行 `./src/build.ps1` 即可生成 `PromptTap.exe`。

便携包另附独立脚本 `PromptTapMini.cmd`，使用 Windows PowerShell 收藏和复制正文，共用同一词库。自定义快捷键和模板库由主程序提供。

</details>

## 参考与致谢

感谢以下项目的维护者和贡献者。PromptTap 保留原有 6 个示例，参考以下任务和方法重新编写了 18 个中文模板，加入输入项和剪贴板变量。

| 来源 | 参考内容 | 模板数 | 上游许可 |
| --- | --- | ---: | --- |
| [f/prompts.chat](https://github.com/f/prompts.chat) | [角色与任务数据](https://github.com/f/prompts.chat/blob/64bdd6e5c32ed6ebf7b0b21eb71b42a7308f49b9/prompts.csv) | 12 | [CC0 1.0](https://github.com/f/prompts.chat/blob/64bdd6e5c32ed6ebf7b0b21eb71b42a7308f49b9/LICENSE) |
| [xuhangc/ChatGPT-Academic-Prompt](https://github.com/xuhangc/ChatGPT-Academic-Prompt) | [Academic Writing](https://github.com/xuhangc/ChatGPT-Academic-Prompt/blob/938c7b27d36d990a0c22e2751c7ca0c8d88352d3/README.md#academic-writing) | 3 | [MIT](https://github.com/xuhangc/ChatGPT-Academic-Prompt/blob/938c7b27d36d990a0c22e2751c7ca0c8d88352d3/LICENSE) |
| [danielmiessler/Fabric](https://github.com/danielmiessler/Fabric) | [论文分析、论断核对与阅读提炼](https://github.com/danielmiessler/Fabric/tree/4f51c7e8f8b838cb6eb5f9f1db9ce6e82d5f0113/data/patterns) | 3 | [MIT](https://github.com/danielmiessler/Fabric/blob/4f51c7e8f8b838cb6eb5f9f1db9ce6e82d5f0113/LICENSE) |

<details>
<summary>查看 18 个模板的出处与贡献者</summary>

| PromptTap 模板 | 参考任务 | 来源与贡献者 |
| --- | --- | --- |
| 研究观点辩论 | Debater | prompts.chat · devisasari |
| 逐段写作反馈 | AI Writing Tutor | prompts.chat · devisasari |
| 审稿意见逐条回复 | Journal Reviewer | prompts.chat · devisasari |
| 追问研究假设 | Socrat | prompts.chat · devisasari |
| 统计检验选型 | Statistician | prompts.chat · tanersekmen |
| 科研图表设计 | Scientific Data Visualizer | prompts.chat · devisasari |
| 代码审查 | Code Reviewer | prompts.chat · rajudandigam |
| 生成 Git 提交说明 | Commit Message Generator | prompts.chat · mehmetalicayhan |
| 论文标题备选 | Title Generator for written pieces | prompts.chat · rockbenben |
| 投稿前校对 | Proofreader | prompts.chat · virtualitems |
| 数据质量排查 | Data Scientist | prompts.chat · shvuuuu |
| 组会纪要 | Note-Taking Assistant | prompts.chat · eltociear |
| PyTorch 转 LaTeX 伪代码 | PyTorch 代码转算法描述 | ChatGPT-Academic-Prompt · Nick Chen |
| 改写实验结果段 | 实验段落润色与 LaTeX 保留 | ChatGPT-Academic-Prompt · Nick Chen |
| 摘要逻辑补全 | 摘要衔接和逻辑检查 | ChatGPT-Academic-Prompt · Nick Chen |
| 论文方法与可信度 | [analyze_paper](https://github.com/danielmiessler/Fabric/blob/4f51c7e8f8b838cb6eb5f9f1db9ce6e82d5f0113/data/patterns/analyze_paper/system.md) | Fabric · Daniel Miessler 及贡献者 |
| 论断与证据核对 | [analyze_claims](https://github.com/danielmiessler/Fabric/blob/4f51c7e8f8b838cb6eb5f9f1db9ce6e82d5f0113/data/patterns/analyze_claims/system.md) | Fabric · Daniel Miessler 及贡献者 |
| 阅读启发与行动 | [extract_wisdom](https://github.com/danielmiessler/Fabric/blob/4f51c7e8f8b838cb6eb5f9f1db9ce6e82d5f0113/data/patterns/extract_wisdom/system.md) | Fabric · Daniel Miessler 及贡献者 |

</details>

键盘操作和光标定位参考了 [Snipt](https://github.com/GuiGarciaDev/snipt)，输入项和剪贴板变量的设计参考了 [Lintalist](https://github.com/lintalist/lintalist)。感谢两款工具的开发者。上游许可及版权声明见 [THIRD_PARTY_NOTICES.md](./THIRD_PARTY_NOTICES.md)。
