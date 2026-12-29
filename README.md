# PromptTap

**简体中文** · [English](./README.en.md)

**99.5 KiB 的 Windows 提示词工具。** 按下快捷键，搜两个字，回车复制。常用的提示词保存在本机，解压就能用。

[**下载 Windows x64 便携版**](https://github.com/zy557/PromptTap/releases/latest/download/PromptTap-Windows-x64.zip) · [历史版本](https://github.com/zy557/PromptTap/releases) · Windows 10 / 11

| 主程序 | 托盘私有内存 | 托盘工作集 | 离线模板 |
| ---: | ---: | ---: | ---: |
| **99.5 KiB** | **2.46 MiB** | **15.80 MiB** | **24 个，中英双语** |

v1.3.0 本机实测，词库含 100 条提示词，取 5 次启动的中位数。[查看测量方法](#体积与内存)

![PromptTap 中文界面，左侧搜索提示词，右侧查看和编辑正文](./docs/zh.png)

## 第一次用

1. 解压到可写文件夹，运行 `PromptTap.exe`。按 `Ctrl + N` 新建，写好后按 `Ctrl + S` 保存。
2. 在任意应用按 `Ctrl + Alt + P` 呼出词库。搜「周报」或标题的拼音首字母 `zb`，用 `↑` `↓` 选择，按 `Enter` 复制。
3. 想直接粘贴到原输入框，按 `Ctrl + Shift + Enter`。用过的提示词会排到前面，置顶条目始终优先。

**切换语言**　点右上角 **EN** 或 **中文**。界面和内置模板立即切换，个人词库和草稿保持原文。下次打开会记住选择。

**自定义按键**　按 `Ctrl + ,` 或点 **… → 快捷键设置** 修改 25 项操作。标题栏显示当前唤起键，截图中的 `Ctrl + Alt + K` 是自定义示例。

## 试试动态模板

复制一段论文摘要，按 `Ctrl + B` 搜「学术润色」。选 **用此模板新建**，按 `Ctrl + S` 保存，再按 `Enter`。输入领域和目标语言，检查预览后复制。原模板会保留，方便下次换一段摘要继续用。

<details>
<summary>常用快捷键、搜索和变量</summary>

| 操作 | 默认快捷键 |
| --- | --- |
| 搜索 / 筛选分类 / 置顶 | `Ctrl + F` / `Ctrl + G` / `Ctrl + P` |
| 编辑标题 / 编辑正文 / 创建副本 | `F2` / `Ctrl + E` / `Ctrl + D` |
| 设置分类 / 文内查找 | `Ctrl + M` / `Ctrl + L` |
| 浏览模板 / 插入变量 | `Ctrl + B` / `Ctrl + T` |
| 仅复制 / 复制模板原文 | `Alt + Enter` / `Ctrl + Shift + C` |
| 正文换行 | `Enter` 或 `Shift + Enter` |
| 收起 / 退出 | `Esc` / `Ctrl + Q` |

搜索可用空格组合关键词。右下角箭头可更改列表的回车操作。自动粘贴要求原窗口支持 `Ctrl + V`。

模板支持 `[[Input=领域|机器学习]]`、`{clipboard}`、`[[Clipboard]]`、`{date}`、`{time}`、`{datetime}` 和 `{cursor}`。最多 8 个不同输入项，同名只填一次。粘贴后光标最多向左移动 256 步。预览会显示引用的剪贴板文本，确认后结果会替换剪贴板内容。

</details>

<details>
<summary>升级、本地文件与智能体写入</summary>

退出旧版，替换程序文件，保留 `prompts/`、`trash/` 和 `prompttap.ini`。附带的 `PromptTapMini.cmd` 使用 Windows PowerShell 收藏和复制原文，下次打开时跟随主程序语言设置。

每条提示词是 `prompts/` 下的一个 UTF-8 明文 `.txt` 文件，删除后移到 `trash/`。智能体可直接写文件，每条正文最多 100 万个 UTF-16 单元。没有未保存的编辑时，程序会自动刷新。

可选首行格式为 `#!PT1<TAB>标记<TAB>分类<TAB>标题`，请用实际制表符替换 `<TAB>`。标记可选 `-`、`P`（置顶）、`T`（模板）或 `PT`。分类和标题分别最多 32 和 80 个字符。第二行起为正文，复制时不带元数据。普通文本不需要首行。

</details>

## 体积与内存

主程序是一个 **101,888 字节** 的原生 Win32 可执行文件。无需安装额外运行环境，管理提示词无需账号或网络。想在用完后退出进程，可通过 **… → 创建按需启动桌面快捷方式** 启用按需模式。启动键由 Windows 快捷方式管理。

| v1.3.0 运行状态 | 私有内存（Private Bytes） | 工作集（Working Set） |
| --- | ---: | ---: |
| 打开词库 | 2.51 MiB | 15.84 MiB |
| 收到托盘 | 2.46 MiB | 15.80 MiB |

私有内存表示进程独占的已提交内存。工作集表示当前驻留在物理内存的页面，包含共享页面。两个指标不能相加。实际占用会随系统和词库变化。

<details>
<summary>测量方法与源码编译</summary>

在 Windows 11 x64（Build 26300）使用 [测试脚本](./tests/benchmark.py) 启动 5 个独立轮次。每轮读取 100 个各 1 KiB 的 UTF-8 文件，打开和收起各等待 1.5 秒，用 psutil 读取主进程的 `private` 和 `rss`。各列取中位数。[查看原始数据](./docs/benchmark.json)

安装 MinGW-w64 和 PowerShell 7，将 `gcc` 和 `windres` 加入 PATH，运行 `./src/build.ps1`。复测需安装 Python、psutil、pywin32 和 Pillow，并为测试程序留出 `Ctrl + Alt + K`。

```powershell
python tests/benchmark.py
```

</details>

## 参考与致谢

感谢以下项目的维护者和贡献者。24 个模板中，6 个为原有示例，18 个参考下列任务重新编写。每个模板都有中英文版本。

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
