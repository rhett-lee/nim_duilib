# Good First Issue 清单与文案

> 文档日期：2026-12-25（首批 Issue 已按本文创建；标签沿用仓库默认标签，未新增自定义标签）
> 用途：供维护者在 GitHub 批量创建入门任务。每条包含建议标题、正文、标签与验收标准，可直接复制到 Issue。
> 关联文档：[GitHub-Project-Discovery-Plan.md](GitHub-Project-Discovery-Plan.md)（4.2.3 节）。

## 使用说明

- 标题带 `[good first issue]` 前缀，正文保持"背景 → 要做什么 → 验收 → 参考文件"的结构，降低认领门槛。
- 平台验证类任务统一要求提供：平台与发行版版本、CPU 架构、编译器版本、构建命令、`python3 build/build.py doctor` 输出、运行了哪些示例。
- 文档类任务必须中英文成对（`X.md` / `X.en.md`），并在 PR 中勾选 [PR 模板](../../.github/pull_request_template.md) 的清单。
- 标签：首批 Issue 沿用仓库默认标签（如 `bug`、`enhancement`、`documentation`、`good first issue` 若已存在），**不新增自定义标签**；下文中的标签建议仅作分类参考，新建 Issue 时按现有默认标签选择即可。

## 一、平台验证类（`needs verification`）

### 1. 验证 macOS arm64 构建与示例运行

**背景**：README 明确 macOS arm64 没有完整验证记录，文档不把它写成"已支持"。
**要做**：在 macOS arm64 上按 README 完成 SDK 构建，运行 `basic`、`controls`、`chat` 三个示例，记录结果。
**验收**：Issue 或 PR 中给出环境信息、`doctor` 输出、构建命令与三个示例的运行截图；如发现缺陷，附最小复现。
**参考**：[README 平台验证状态](../../README.md#平台验证状态)、[build/testing/docs/arm64-test-plan.md](../../build/testing/docs/arm64-test-plan.md)

### 2. 验证 Linux arm64 构建与示例运行

**背景**：同上，Linux arm64 无验证记录。
**要做**：在 arm64 Linux（真机或容器）上构建并运行示例，记录依赖安装命令与遇到的问题。
**验收**：给出环境信息、依赖安装命令、构建日志结尾（`[OK] 编译完成`）与示例截图。
**参考**：[README 平台验证状态](../../README.md#平台验证状态)

### 3. 补一份 Ubuntu 之外发行版的验证报告

**背景**：README 只声明 Ubuntu 验证过，Fedora / Debian / Arch / openSUSE 等没有记录。
**要做**：在你使用的发行版上构建并运行示例，记录系统包安装方式差异。
**验收**：给出系统包清单与构建/运行结果；若文档有误，提 PR 修正 `docs/` 中对应章节。
**参考**：[build/docs/linux-dependencies.md](../../build/docs/linux-dependencies.md)

### 4. Windows 7 + CEF 109 组合验证

**背景**：文档说明 Windows 7 需要 CEF 109 版本，但缺少近期验证记录。
**要做**：在 Windows 7 上用 `--cef-version 109` 构建 CEF 示例并运行。
**验收**：给出构建参数、`cef` 与 `CefBrowser` 示例运行结果；记录任何渲染或加载异常。
**参考**：[docs/CEF.md](../../docs/CEF.md)

## 二、文档类（`documentation`）

### 5. 为控件文档补充 XML 属性示例

**背景**：部分控件章节只有属性表，缺少可直接粘贴的最小 XML 片段。
**要做**：挑 3–5 个控件（如 `ListCtrl`、`TreeView`、`RichEdit`），补齐"最小可运行 XML + 效果说明"。
**验收**：片段可放入示例工程运行；中英文同步；链接有效（`python3 build/build.py test` 通过）。
**参考**：[docs/Control.md](../../docs/Control.md)

### 6. 修正文档中的失效链接与过时描述

**背景**：文档数量多，个别链接与描述随代码演进而失效。
**要做**：随机抽查 `docs/` 下 10 篇文档，修正失效相对链接、过时函数名与截图。
**验收**：`python3 build/build.py test` 通过；PR 中列出修正清单。
**参考**：[docs/Summary.md](../../docs/Summary.md)

### 7. 补充常见问题（构建与依赖）

**背景**：首次构建失败集中在 Skia 编译、CEF 下载与磁盘空间三类问题。
**要做**：在 README 的"常见问题"中补充 3 条排障：Skia 编译失败、CEF 下载超时、磁盘空间不足的具体判断方法与处理步骤。
**验收**：中英文同步；命令可复制执行；链接有效。
**参考**：[README 常见问题](../../README.md#常见问题)

### 8. 为文档图片补充 `alt` 文本

**背景**：`docs/Images` 下图片多数没有 `alt`，影响可访问性与图片搜索。
**要做**：为 `README.md` / `README.en.md` 与 `docs/Control*.md` 中的图片补 `alt`（中文文档中文描述，英文文档英文描述）。
**验收**：不改变布局与图片路径；中英文成对；`python3 build/build.py test` 通过。
**参考**：[docs/Images](../../docs/Images)

## 三、示例与代码类

### 9. 给 `basic` 示例增加主题切换按钮

**背景**：`basic` 是最小示例，用来演示主题与 XML 布局最直观。
**要做**：在 `basic` 中增加一个按钮，点击后切换 `themes/default` 与另一套主题，并保证窗口布局不塌陷。
**验收**：Windows 与至少一个 Unix 平台可运行；XML 与代码风格与现有示例一致；不引入新依赖。
**参考**：`examples/basic`、[docs/Theme.md](../../docs/Theme.md)

### 10. 为示例程序补充启动失败的提示信息

**背景**：示例启动失败时（资源缺失、DLL 未复制）提示信息不够直观。
**要做**：在示例公共初始化处补充资源目录与运行期依赖缺失的提示，说明如何修复。
**验收**：删除 `bin/resources` 后启动能看到明确提示；不影响正常运行路径。
**参考**：`examples/`、[docs/Release-Deployment.md](../../docs/Release-Deployment.md)

## 四、待维护者创建

创建 Issue 后建议同时：

- 在 [Discussions](https://github.com/rhett-lee/nim_duilib/discussions) 发一条欢迎帖，说明"如何认领入门任务"
- 为本清单建立 Project（看板）列：`待认领` / `进行中` / `待评审` / `已完成`
- 认领后由维护者添加 `in progress` 标签，避免重复劳动

## 五、Discussions 分类与置顶欢迎帖

### 5.1 建议分类（Settings → General → Discussions 或 Discussions 页面左侧 "Categories"）

| 分类 | 格式 | 用途 |
| :--- | :--- | :--- |
| Announcements | Announcement | 版本发布、计划变更（建议只允许维护者发帖） |
| General | Open-ended | 综合讨论、选型与经验交流 |
| Q&A | Question | 用法提问（提问者可标记最佳答案） |
| Ideas | Open-ended | 功能想法（明确后再转 Issue） |
| Show and tell | Open-ended | 用 nim_duilib 做的项目、截图、案例 |
| Platform verification | Open-ended | 各平台构建与运行验证报告 |

### 5.2 置顶欢迎帖文案（Announcements，中英同帖）

```markdown
# 欢迎来到 nim_duilib Discussions / Welcome to nim_duilib Discussions

nim_duilib 是一个基于 duilib 演进的现代跨平台 C++20 桌面 UI 框架：XML 布局 + Skia 渲染，50+ 新增控件与容器，支持 Windows / Linux / macOS / FreeBSD。

## 快速入口 / Quick links

- 下载体验包（Windows 7z，免编译直接运行示例）：https://github.com/rhett-lee/nim_duilib/releases
- 5 分钟快速开始：https://github.com/rhett-lee/nim_duilib/blob/main/README.md#快速开始
- 官网：https://rhett-lee.github.io/
- 文档索引：https://github.com/rhett-lee/nim_duilib/blob/main/docs/Summary.md
- 贡献指南：https://github.com/rhett-lee/nim_duilib/blob/main/CONTRIBUTING.md

## 提问与反馈怎么选 / Where to post

- **用法提问、选型建议、经验分享** → Q&A / General
- **可复现的缺陷** → Issues（模板会要求版本、平台、构建命令与日志）
- **明确的功能需求** → Ideas 讨论清楚后再转 Issue
- **安全漏洞** → 按 SECURITY.md 私密报告，**不要公开发帖**

## 新手可以做什么 / Good first issues

不需要读完整套代码就能参与：

- 在未验证平台（macOS arm64、Linux arm64、Ubuntu 之外发行版）跑一次构建并提交报告
- 修正文档错别字、失效链接、补充截图 `alt`
- 给示例程序做小改进（如 basic 增加主题切换）

入门任务清单见仓库 `docs/misc/Good-First-Issues.md`，对应 Issue 带 `good first issue` 标签。

## 提交问题时请附上 / Please include

平台与版本、架构、编译器版本、构建命令、`python3 build/build.py doctor` 输出、报错日志或截图。信息越完整，问题解决越快。

祝使用愉快，也欢迎分享你的作品到 Show and tell。
```

### 5.3 标签（保持默认，不新增自定义标签）

首批 Issue 直接使用仓库默认标签，下表仅记录映射关系，便于后续按默认标签筛选：

| 用途 | 使用的默认标签 |
| :--- | :--- |
| 入门任务、平台验证、待验证 | `good first issue`（若默认不含此标签，则用 `help wanted` 或 `question`） |
| 文档类任务 | `documentation` |
| 缺陷类入门任务 | `bug` |
| 功能类入门任务 | `enhancement` |
| 已被认领 | 不新增标签，用 Issue 的 Assignee 表示 |

