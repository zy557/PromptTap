# PromptTap

[简体中文](./README.md) · **English**

**A 99.5 KiB prompt launcher for Windows.** Press a hotkey, type a few letters and hit Enter to copy. Your prompts stay in local text files. No installation or account required.

[**Download for Windows x64**](https://github.com/zy557/PromptTap/releases/latest/download/PromptTap-Windows-x64.zip) · [All releases](https://github.com/zy557/PromptTap/releases) · Windows 10 / 11

| Executable | Private bytes in tray | Working set in tray | Offline templates |
| ---: | ---: | ---: | ---: |
| **99.5 KiB** | **2.46 MiB** | **15.80 MiB** | **24 in both languages** |

Measured on one PC with 100 prompts. Figures are medians of five launches of v1.3.0. [How we measured](#size-and-memory)

![PromptTap in English with a searchable list of prompts and an editable preview](./docs/en.png)

## Get started

1. Extract the ZIP to a writable folder and run `PromptTap.exe`. Press `Ctrl + N` to create a prompt and `Ctrl + S` to save it.
2. From another app, press `Ctrl + Alt + P`. Type a keyword such as `weekly`, choose a prompt with `↑` or `↓`, and press `Enter` to copy. Pinned prompts stay on top, followed by the most recently used or edited prompts.
3. To paste directly into the previous text field, press `Ctrl + Shift + Enter`.

**Switch languages.** Click **EN** or **中文** in the title bar. The interface and built-in templates switch immediately. PromptTap remembers your choice and leaves drafts and saved prompts in their original language.

**Make it yours.** Press `Ctrl + ,` or choose **… → Keyboard shortcuts** to customize 25 actions. The title bar shows your current hotkey. The screenshot uses a custom `Ctrl + Alt + K` shortcut.

## Try a template

Copy an abstract. Press `Ctrl + B`, find **Academic polish** and choose **Use template**. Save with `Ctrl + S`, then press `Enter`. Set the field and language, check the preview and copy the result. You can reuse the template with a different abstract next time.

<details>
<summary>Shortcuts, search and variables</summary>

| Action | Default shortcut |
| --- | --- |
| Search / filter by category / pin | `Ctrl + F` / `Ctrl + G` / `Ctrl + P` |
| Edit title / edit body / duplicate | `F2` / `Ctrl + E` / `Ctrl + D` |
| Set category / find in prompt | `Ctrl + M` / `Ctrl + L` |
| Browse templates / insert a variable | `Ctrl + B` / `Ctrl + T` |
| Copy only / copy unexpanded text | `Alt + Enter` / `Ctrl + Shift + C` |
| Insert a new line in the editor | `Enter` or `Shift + Enter` |
| Hide / quit | `Esc` / `Ctrl + Q` |

Combine keywords with spaces. Pinyin initials work for common simplified Chinese characters in titles. Use the arrow beside Copy to change what Enter does in the list. Direct paste requires an input that supports `Ctrl + V`.

Use `[[Input=Field|Machine learning]]`, `{clipboard}`, `[[Clipboard]]`, `{date}`, `{time}`, `{datetime}` or `{cursor}`. Each template accepts up to eight distinct fields. Repeated fields share one value. Cursor placement moves left up to 256 steps after pasting. Previews show any referenced clipboard text. Confirming replaces the clipboard with the result.

</details>

<details>
<summary>Upgrades, local storage and agent access</summary>

Quit the previous version and replace the program files. Keep `prompts/`, `trash/` and `prompttap.ini`. The optional `PromptTapMini.cmd` uses Windows PowerShell to save clipboard text and copy raw prompts. It reads the app’s language setting at launch.

Each prompt is a plain UTF-8 `.txt` file under `prompts/`. Deleted entries move to `trash/`. Agents can write files directly, up to one million UTF-16 code units per prompt. The library refreshes automatically when there are no unsaved edits.

For metadata, add an optional first line in the form `#!PT1<TAB>flags<TAB>category<TAB>title`, replacing each `<TAB>` with a tab character. Use `-`, `P` (pinned), `T` (template) or `PT`. Categories and titles allow up to 32 and 80 characters respectively. The body begins on line two. Only the body is copied.

</details>

## Size and memory

The native Win32 app runs from a **101,888-byte** executable. It needs no separate runtime or network connection. For occasional use, select **… → Create on-demand desktop shortcut**. Launch from that shortcut and the process exits when you hide the window. Windows manages the shortcut key.

| v1.3.0 state | Private bytes | Working set |
| --- | ---: | ---: |
| Library open | 2.51 MiB | 15.84 MiB |
| In the tray | 2.46 MiB | 15.80 MiB |

Private bytes measure committed memory exclusive to the process. The working set includes resident pages shared with other processes. These figures overlap. Actual use varies by machine and library.

<details>
<summary>Reproduce the measurements or build from source</summary>

The [benchmark](./tests/benchmark.py) ran five fresh launches on Windows 11 x64 (build 26300) with 100 UTF-8 files of 1 KiB each. It sampled the main process using psutil’s `private` and `rss` fields 1.5 seconds after opening and 1.5 seconds after minimizing to the tray. Each column reports the median. [Raw measurements](./docs/benchmark.json)

With MinGW-w64 and PowerShell 7 installed, put `gcc` and `windres` on PATH. Run `./src/build.ps1`. To reproduce the benchmark, install Python, psutil, pywin32 and Pillow, and make sure `Ctrl + Alt + K` is free.

```powershell
python tests/benchmark.py
```

</details>

## References and acknowledgments

Thanks to the maintainers and contributors below. The gallery includes six original examples and 18 adaptations of the tasks listed here. All 24 are available in English and Chinese.

| Project | Source material | Templates | Upstream license |
| --- | --- | ---: | --- |
| [f/prompts.chat](https://github.com/f/prompts.chat) | [Roles and tasks](https://github.com/f/prompts.chat/blob/64bdd6e5c32ed6ebf7b0b21eb71b42a7308f49b9/prompts.csv) | 12 | [CC0 1.0](https://github.com/f/prompts.chat/blob/64bdd6e5c32ed6ebf7b0b21eb71b42a7308f49b9/LICENSE) |
| [xuhangc/ChatGPT-Academic-Prompt](https://github.com/xuhangc/ChatGPT-Academic-Prompt) | [Academic Writing](https://github.com/xuhangc/ChatGPT-Academic-Prompt/blob/938c7b27d36d990a0c22e2751c7ca0c8d88352d3/README.md#academic-writing) | 3 | [MIT](https://github.com/xuhangc/ChatGPT-Academic-Prompt/blob/938c7b27d36d990a0c22e2751c7ca0c8d88352d3/LICENSE) |
| [danielmiessler/Fabric](https://github.com/danielmiessler/Fabric) | [Analysis and extraction patterns](https://github.com/danielmiessler/Fabric/tree/4f51c7e8f8b838cb6eb5f9f1db9ce6e82d5f0113/data/patterns) | 3 | [MIT](https://github.com/danielmiessler/Fabric/blob/4f51c7e8f8b838cb6eb5f9f1db9ce6e82d5f0113/LICENSE) |

<details>
<summary>Sources and contributors for the 18 adapted templates</summary>

| PromptTap template | Source task | Source and contributors |
| --- | --- | --- |
| Debate a claim | Debater | prompts.chat · devisasari |
| Writing feedback | AI Writing Tutor | prompts.chat · devisasari |
| Reply to reviewers | Journal Reviewer | prompts.chat · devisasari |
| Question assumptions | Socrat | prompts.chat · devisasari |
| Choose a statistical test | Statistician | prompts.chat · tanersekmen |
| Design a research figure | Scientific Data Visualizer | prompts.chat · devisasari |
| Code review | Code Reviewer | prompts.chat · rajudandigam |
| Git commit message | Commit Message Generator | prompts.chat · mehmetalicayhan |
| Paper titles | Title Generator for written pieces | prompts.chat · rockbenben |
| Proofread before submission | Proofreader | prompts.chat · virtualitems |
| Data quality audit | Data Scientist | prompts.chat · shvuuuu |
| Meeting minutes | Note-Taking Assistant | prompts.chat · eltociear |
| PyTorch to LaTeX | PyTorch to pseudocode | ChatGPT-Academic-Prompt · Nick Chen |
| Write up results | Editing results while preserving LaTeX | ChatGPT-Academic-Prompt · Nick Chen |
| Improve abstract flow | Abstract structure and flow | ChatGPT-Academic-Prompt · Nick Chen |
| Assess a paper's methods | [analyze_paper](https://github.com/danielmiessler/Fabric/blob/4f51c7e8f8b838cb6eb5f9f1db9ce6e82d5f0113/data/patterns/analyze_paper/system.md) | Fabric · Daniel Miessler and contributors |
| Check claims and evidence | [analyze_claims](https://github.com/danielmiessler/Fabric/blob/4f51c7e8f8b838cb6eb5f9f1db9ce6e82d5f0113/data/patterns/analyze_claims/system.md) | Fabric · Daniel Miessler and contributors |
| Reading into action | [extract_wisdom](https://github.com/danielmiessler/Fabric/blob/4f51c7e8f8b838cb6eb5f9f1db9ce6e82d5f0113/data/patterns/extract_wisdom/system.md) | Fabric · Daniel Miessler and contributors |

</details>

Thanks to [Snipt](https://github.com/GuiGarciaDev/snipt) for the keyboard and cursor placement ideas, and to [Lintalist](https://github.com/lintalist/lintalist) for the input fields and clipboard workflow. See [third-party notices](./THIRD_PARTY_NOTICES.md) for upstream copyright and license terms.
