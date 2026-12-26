# nim_duilib GitHub 项目曝光与改进方案

> 文档日期：2026-12-25  
> 对象项目：<https://github.com/rhett-lee/nim_duilib>  
> 关联文档：[主页推广与获客方案](Homepage-Discovery-Plan.md)（站点侧）
>
> 负责人标记：
> - `[AI]`：我可以直接完成（改文件、写脚本/文案、生成素材）
> - `[你]`：需要你在 GitHub / 平台账号 / 本地环境中操作或决策
> - `[协作]`：我先产出初稿或脚本，你确认/授权后发布或上传

### 进度更新（2026-12-25）

- ✅ **4.1.3 Release 已发布**：`v1.0.2026.1225`，资产为 Windows SDK 包（16.4 MB）与轻量体验包（33.1 MB），7z 固实压缩，附 `SHA256SUMS.txt` 与中英 `RELEASE-NOTES`；下一个版本起建议同步产物格式与文档口径。
- ✅ **4.1.2 README 首屏改造完成**：徽章行（Stars / Forks / License / C++20 / Platforms / Website / Releases / Discussions / CI）、首屏快速入口、30 秒了解、方案对比、社区与贡献区块；中英文同步。
- ✅ **4.1.1 仓库 About 已完成**：Website、Description、Topics、Social preview（`docs/Images/social-preview.png`）与 Pin 仓库均已由维护者在 GitHub 仓库设置中完成。
- ✅ **4.2.1 轻量 CI 已落地**：`.github/workflows/ci.yml` 在 ubuntu 与 windows 上运行构建/文档/打包脚本单测与 XML 属性别名检查（不编译 Skia/CEF），README 增加 CI 徽章；完整构建矩阵仍为后续项。
- ✅ **4.2.2 社区文件已补齐**：`CONTRIBUTING.md`/`.en.md`、`CODE_OF_CONDUCT.md`/`.en.md`、`SECURITY.md`/`.en.md`；Issue 模板补充版本、平台/架构、编译器、构建命令、`doctor` 输出、日志与最小复现；PR 模板改为中英检查清单；新增 `config.yml` 引导 Discussions / 文档索引 / 私密安全报告。
- ✅ **4.3 部分完成**：`llms.txt` 已提供，README 已突出 AI 辅助开发技能。
- ✅ **4.2.3 文案侧完成**：`docs/misc/Good-First-Issues.md` 提供 10 条入门任务文案（平台验证 / 文档 / 示例），可直接复制创建 Issue。
- ✅ **4.2.3 已完成**：Discussions 六个分类已建、欢迎帖已发布并置顶、首批 good first issue 已按 `docs/misc/Good-First-Issues.md` 创建；标签沿用仓库默认标签，不再新增自定义标签。
- ✅ **4.3 官网 SEO 基建完成并已上线（2026-12-25）**：`index.html` 补齐 canonical / hreflang / OG / Twitter / JSON-LD，新增 `/en/` 独立英文页（`tools/gen_en.py` 生成、`data-default-lang="en"`）、`robots.txt`、`sitemap.xml`、站点 `llms.txt` 与 `assets/og-cover.png`；PR 合并后线上验证 `/`、`/en/`、`/sitemap.xml`、`/robots.txt` 均返回 200。搜索平台 sitemap 提交决定不做（无账号）。
- ⏭️ **已决定不做（2026-12-25）**：国内镜像、自定义域名、单独维护公开 Roadmap、独立文档站（MkDocs/VitePress）——项目维持现状，计划通过 CHANGELOG、Issues、Milestones 表达，文档继续使用 GitHub Markdown。
- ✅ **4.4 技术文章完成（2026-12-26）**：中英文初稿见 `docs/misc/articles/`；中文版已发布到多个内容平台，**发布链接不在本仓库记录**；英文版暂不发布（相关站点在当前网络环境无法访问）。
- ⏳ **待推进**：4.4 生态分发（视频、包管理器）与 4.5 长期运营。
- ⏭️ **已评估不做**：4.3 的“文档图片 WebP 化 / 补 alt / 中英链接一致性”——实测 `docs/Images` 34 张 PNG 共 7.3 MB，无损 WebP 约 2.95 MB（-60%），但 `alt` 已 100% 覆盖、相对链接与中英成对已由 CI 的 `test_docs` 守护，且图片不进 SDK 包，收益不足以抵消 34 个二进制文件替换成本（2026-12-25 决策）。

---

## 1. 核心判断

`nim_duilib` 的技术底子和文档质量很强：C++20、Windows/Linux/macOS/FreeBSD 四平台、Skia 渲染、50+ 新增控件/容器、23 个示例、中英文成对文档、AI 辅助技能、持续活跃提交。

但“被更多新用户发现”取决于一条完整漏斗：

> **GitHub 站内曝光 → 仓库页第一眼转化 → 5 分钟内跑起来 → 愿意 Star / 提问 / 贡献 → 站外搜索与社区回流**

目前最明显的短板不在技术，而在**仓库门面、下载分发和社区入口**：

- 仓库 About 的 Website 为空，Description 为纯中文且内容过时，Topics 缺少 C++20 / 跨平台 / Skia / FreeBSD / CEF 等关键词，且含容易误分类的 `qt`
- **GitHub Releases 为 0**，只有 5 个日期标签；README 却写着“发布包见 GitHub Releases”
- README 410 行，快速开始在第 128 行，首屏缺少官网、Release、CI、平台徽章、演示 GIF
- 没有 `.github/workflows`，没有 CI 徽章，社区健康度 57%，缺 `CONTRIBUTING` / `CODE_OF_CONDUCT` / `SECURITY`
- 首次构建门槛高（约 10 GB 磁盘、8 GB 内存、首次十几分钟到一小时、VS2022 + Windows 11 SDK + LLVM + Python + Git），却没有免编译体验包
- 官网与仓库没有互相导流：README 未链接 <https://rhett-lee.github.io/>

---

## 2. 现状审计（2026-12-25）

### 2.1 仓库基础数据

| 项目 | 当前值 |
| :--- | :--- |
| Stars / Forks / Watchers | 347 / 95 / 9 |
| Contributors | 10（主作者 4126 次提交，其余 9 人 2–93 次） |
| Open Issues | 0 |
| Discussions | 已开启 |
| 许可证 | MIT |
| 主语言 | C++ |
| 创建时间 / 最近推送 | 2024-05-06 / 2026-12-13 |
| 默认分支 | `main`（另有 `develop`、`develop-cpp17` 等） |
| Tags | 5 个：`2026-10-30(main)`、`2026-06-08(main)`、`2026-06-08(develop-cpp17)`、`2025-11-06`、`2024-06-05` |
| GitHub Releases | **0** |
| Community Health | **57%** |
| README | 410 行；`README.en.md` 412 行（标注同步于 2026-12-06） |
| 示例 / 文档图片 | 23 个示例；`docs/Images` 33 张图，约 7.2 MB |
| 官网 | <https://rhett-lee.github.io/>（仓库 About 未填写） |

### 2.2 问题清单与机会

| # | 维度 | 现状与证据 | 影响 | 优先级 |
| :-: | :--- | :--- | :--- | :-: |
| 1 | About / 关键词 | `homepage` 为空；Description 为纯中文旧描述（未提 C++20、FreeBSD、CEF、WebView2）；Topics 11 个，含 `qt`，缺 `cpp20`、`skia`、`cross-platform`、`freebsd`、`xml`、`cef`、`webview2`、`ui-framework`、`desktop`、`cmake` | GitHub 搜索与英文用户触达弱；官网流量无法从仓库进入 | P0 |
| 2 | Releases | Releases 为 0；README 第 11 行却指向 GitHub Releases；标签为日期格式且含 `(main)` | 新用户找不到下载包，信任感下降；无法统计下载量 | P0 |
| 3 | 首次体验门槛 | 源码构建依赖多、耗时长；没有预编译体验包 | 大量潜在用户在“编译 Skia”阶段流失 | P0 |
| 4 | README 首屏 | 410 行、无目录；快速开始在 128 行；首屏只有 1 个 MIT 徽章；仅 2 张静态截图；无官网/Release/CI/平台徽章；无演示 GIF | 第一眼信息密度高、行动入口弱，Star/下载转化低 | P0 |
| 5 | 仓库与官网互链 | README / README.en 均未出现 `rhett-lee.github.io`；仓库 About 的 Website 为空 | 两个入口各自为战 | P0 |
| 6 | 社交分享 | 官网缺少 OG/Twitter 卡片；仓库未设置自定义 Social preview（需确认） | 分享到社区/IM 时无预览图，点击率低 | P1 |
| 7 | CI 与质量信号 | 无 `.github/workflows`，无 CI 徽章；仓库已有 `build/testing/test_build.py` 和 clang-format/clang-tidy 相关改动可复用 | 缺少“持续构建通过”的信任信号，外部贡献回归风险高 | P1 |
| 8 | 社区健康度 | 57%；无 `CONTRIBUTING`、`CODE_OF_CONDUCT`、`SECURITY`；Issue 模板只有 3 个字段，缺版本/平台/构建命令/`doctor` 输出/日志；无 `config.yml` 引导 Discussions | 新贡献者不知道如何参与；Issue 质量低，维护成本高 | P1 |
| 9 | Discussions | 功能已开启，但 README 和 Issue 模板没有引导；未见置顶欢迎帖/分类说明 | 用户问题流向 Issue 或站外，社区沉淀少 | P1 |
| 10 | 文档形态 | 文档全面且中英文成对，但全部是 GitHub Markdown；无全文搜索、无独立文档站；`docs/Images` 7.2 MB PNG | 文档发现与阅读体验受限；移动端加载慢 | P1/P2 |
| 11 | 预编译与包管理 | 未检索到 vcpkg / Conan / MSYS2 / Homebrew 收录；无 Docker/Dev Container 构建环境 | 无法触达“搜包即用”的用户 | P1 |
| 12 | 版本与发布节奏 | Tag 非语义化（日期 + 分支）；无 Release Notes；`CHANGELOG.md` 很完整但未与 Release 关联 | 用户难以判断稳定版与升级路径 | P1 |
| 13 | 平台验证缺口 | README 明确列出 macOS arm64、Linux arm64、Ubuntu 外发行版未验证 | 既是风险，也是很好的社区贡献切入点 | P1 |
| 14 | AI 可发现性 | 已有 Claude / WorkBuddy / TRAE 三套 AI 技能，但 README 首屏未突出；站点/仓库无 `llms.txt` | 错失 AI 编程/搜索时代的差异化卖点 | P1 |
| 15 | 社交证明 | 347 stars / 95 forks / 10 contributors，但 README 无 Contributors、Showcase、Star 历史等展示 | 新用户缺少“有人在用/有人贡献”的佐证 | P2 |
| 16 | 站外内容 | 未系统化运营技术文章、视频、Awesome 列表、社区帖子 | 新用户来源单一，主要靠 GitHub 自然流量 | P1 |

---

## 3. 改进策略

按漏斗拆成 5 条工作线：

1. **仓库门面**：About + README 首屏 + Social preview + 官网互链，提升“第一眼转化”
2. **可下载、可验证**：GitHub Releases + 免编译体验包 + CI 徽章 + 发布说明，降低尝试门槛
3. **搜索可见性**：GitHub Description/Topics/README 关键词 + 官网 SEO + 文档站 + 搜索引擎/AI 搜索
4. **社区与贡献**：CONTRIBUTING、模板、Discussions、good first issue、平台验证任务
5. **站外与生态**：技术文章、视频、Awesome 列表、包管理器、国内镜像与社区

---

## 4. 详细改进清单

### 4.1 P0：仓库门面与下载入口

#### 4.1.1 完善 GitHub About（`[你]`，可授权 `[AI]` 代做）

- **Website**：填写 `https://rhett-lee.github.io/`
- **Description**（建议替换为以下双语版本）：

  ```text
  Cross-platform C++20 desktop UI framework evolved from duilib — XML layouts, Skia rendering, 50+ controls, CEF/WebView2, SDL3, DPI-aware, i18n & theming. Windows / Linux / macOS / FreeBSD. 基于 duilib 的现代跨平台 C++ 桌面 UI 库。
  ```

- **Topics**（GitHub 最多 20 个，建议替换为）：

  ```text
  cpp20, c-plusplus, duilib, gui, ui, ui-framework, desktop, cross-platform, skia, xml, windows, linux, macos, freebsd, sdl3, cef, webview2, dpi-awareness, theming, cmake
  ```

  > 说明：当前 `qt` 容易让搜索结果误分类为 Qt 项目，建议移除（除非明确希望蹭 Qt 流量）；`win32-cpp` / `win32gui` 可按需保留，但需在 20 个上限内取舍。

- **Social preview**：上传 1280×640 封面图（`[AI]` 生成，含控件截图 + 项目名 + 四平台标识）
- **Pin 仓库**：在个人主页 Pin `nim_duilib`
- 验收：仓库右侧 About 区域完整；点击 Website 直达官网；GitHub 搜索结果中关键词覆盖 C++20 / duilib / cross-platform / Skia。

#### 4.1.2 README 首屏改造（`[AI]`）

目标：让新用户在前 30 秒知道“这是什么、能干什么、怎么最快跑起来、去哪里下载”。

建议结构调整（保留现有深度内容，只重排与补充）：

1. **顶部语言切换 + 徽章行**
   - 语言：简体中文 | English（更醒目）
   - 徽章：GitHub Stars、Forks、License MIT、C++20、Platforms（Windows/Linux/macOS/FreeBSD）、Latest Release、CI Status、Website、Docs
2. **一句话定位 + 30 秒了解**
   - 保留现有首段，但压缩为 3 行；补充“适合谁 / 不适合谁”
3. **行动入口（首屏可见）**
   - `下载体验包` → Releases
   - `5 分钟快速开始` → 快速开始锚点
   - `官网 / 文档` → 官网与 `docs/Summary.md`
   - `Discussions` / `Issues`
4. **演示素材**
   - 15 秒 GIF 或 2×2 截图网格（控件大全、聊天、主题、CEF），并保留 `controls.png` 大图
   - 图片加 `alt`，尽量改用 WebP 减小体积
5. **目录（TOC）**
   - 410 行的 README 必须有目录，避免新用户在构建细节中迷路
6. **快速开始前置**
   - 将“4 条命令”放到更靠前的位置；把长篇环境细节放到快速开始之后，或拆分到 `build/docs/` 并在此处链接
7. **“为什么选择 nim_duilib”与方案对比**
   - 增加与 duilib / NIM_Duilib_Framework / Qt / ImGui / Electron 的客观对比表（适用场景、优势、代价）
   - 现有“与上游差异”保留在文末，并在首屏给出锚点
8. **社区与贡献**
   - Contributors 展示（可用 GitHub 自动生成的 contributors 区块或静态列表）
   - 链接到 `CONTRIBUTING`、`CODE_OF_CONDUCT`、`SECURITY`、Discussions、感谢名单
   - 增加“平台验证招募”小节，引导用户认领未验证平台
9. **AI 辅助开发**
   - 在首屏或“进阶用法”前增加 3 行简介：内置 Claude / WorkBuddy / TRAE 三套同源技能，说明这是差异化卖点
10. **保持 `README.en.md` 同步**
    - 同步日期更新；增加一个检查脚本/CI，检测中英文文档链接与章节是否漂移

验收：
- 首屏可见官网、Releases、文档、Discussions 入口
- 有目录、有演示 GIF、有徽章
- 中英文内容与链接保持一致

#### 4.1.3 创建 GitHub Releases（`[协作]`）

现状：有 5 个 tag，但 0 个 Release；README 指向 Releases 却无内容。

建议：

1. **先回填现有标签的 Release**（或至少为最新稳定版本创建 Release）
   - 使用 `CHANGELOG.md` 对应版本段落作为 Release Notes（中英文可选）
   - 标注已知限制（如 macOS arm64 未验证、Windows 7 需 CEF 109 等）
2. **规范后续版本**
   - Tag 与 `duilib/duilib_version.h` 的版本号对齐（如 `v1.0.2026.1210`），或保持日期格式但统一不带 `(main)` 后缀
   - 在 README、官网、CHANGELOG 顶部互相链接
3. **上传可下载产物**
   - Windows 轻量体验包（不含 CEF，体积小，覆盖控件/布局/主题/聊天/RichEdit 等示例）
   - Windows 完整体验包（含 CEF 运行时，可选）
   - SDK 包（`build.py pack` 产物，供 CMake 接入）
   - 每个包附 SHA256、运行环境说明、`LICENSES/` 与 `THIRD-PARTY-NOTICES`
4. **后续自动化（P2）**
   - 通过 GitHub Actions 在 tag 触发构建并上传资产；前期先手动发布

验收：Releases 页面有版本、说明和可下载 zip；README 与官网“下载体验”按钮可点击。

### 4.2 P1：CI、社区健康度与贡献入口

#### 4.2.1 增加 GitHub Actions（`[AI]` 写配置，`[你]` 确认启用）

建议分两层，避免 Skia/CEF 全量编译拖垮 CI：

1. **轻量检查（每次 push / PR）**
   - 运行仓库已有的 `build/testing/test_build.py`（构建脚本与 i18n 单测）
   - Markdown 链接检查、中英文文档成对检查、README.en 同步检查
   - 复用已有的 clang-format / clang-tidy / 属性别名检查（若仓库已有对应脚本）
   - 成功后把 CI 徽章加到 README
2. **构建矩阵（手动 / 定时 / tag 触发）**
   - Windows（MSVC + `--no-cef`）、Linux、macOS，必要时用 vmactions 加 FreeBSD
   - 缓存 `deps-root`（Skia/SDL3/CEF），控制超时与并发
   - 完整 CEF 构建可只在 nightly / release 时运行

验收：PR 页面出现检查状态；README 徽章显示 passing；不显著增加维护成本。

#### 4.2.2 补齐社区文件（`[AI]` 起草）

- `CONTRIBUTING.md` + `CONTRIBUTING.en.md`
  - 开发环境、分支约定（PR 指向 `develop`）、代码风格、提交信息规范
  - 测试命令 `python3 build/build.py test`、至少一个平台 Release 构建通过
  - 文档要求：中英文成对（`.md` / `.en.md`）
  - Issue / Discussions 使用边界
- `CODE_OF_CONDUCT.md`（Contributor Covenant 2.1，中英文）
- `SECURITY.md`：支持版本、私下报告方式（GitHub 私密漏洞报告或邮箱）、不要公开贴利用细节
- `.github/ISSUE_TEMPLATE/config.yml`：引导到 Discussions、文档、官网；可关闭空白 Issue
- 改进 Issue 模板：
  - Bug：版本号（`duilib/duilib_version.h`）、平台/架构/编译器、构建命令与参数、`python3 build/build.py doctor` 输出、复现步骤、期望/实际、日志/截图、最小复现
  - Feature：使用场景、期望 API/XML 形态、备选方案、影响平台
- 改进 PR 模板：中英文、关联 Issue、测试与平台验证、文档同步、CHANGELOG 更新、勾选清单
- 建议标签：`good first issue`、`help wanted`、`platform: windows/linux/macos/freebsd`、`area: build/docs/controls/cef`、`needs verification`

验收：Community Health 明显提升；新 Issue 自动带上环境信息；PR 有明确检查清单。

#### 4.2.3 Discussions 与 Good First Issues（✅ 文案与仓库设置均已完成，2026-12-25）

- ✅ 设置 Discussions 分类：Announcements、General、Q&A、Show and tell、Ideas、Platform verification
- ✅ 发布并置顶欢迎帖：项目定位、官网/文档/Release 链接、提问规范、如何贡献（文案见 `docs/misc/Good-First-Issues.md` 第 5.2 节）
- ✅ 在 README 和 Issue 模板中引导"问题去 Discussions，缺陷去 Issues"（`config.yml` 已生效）
- ✅ 创建一批真实、可认领的入门任务（首批 Issue 已按清单创建，标签沿用仓库默认标签，未新增自定义标签）：
  - 验证 macOS arm64 / Linux arm64 / Ubuntu 外发行版
  - 补充英文文档翻译或截图更新
  - 示例程序小改进、文档错别字、链接修复
  - 为未验证平台补充测试报告模板
- ⏭️ ~~维护一份公开 Roadmap（可用 Projects 或 `docs/Roadmap.md`）~~（2026-12-25 决定不做：计划通过 CHANGELOG、Issues 与 Milestones 体现，避免维护第二份路线图）

### 4.3 P1：搜索可见性与文档体验

1. **仓库关键词与 README 关键词**
   - Description、Topics、README 首段、docs 标题中统一覆盖：C++20、duilib、cross-platform、desktop UI、Skia、XML、CEF、WebView2、FreeBSD、DPI-aware、i18n、theming
2. **官网 SEO（与主页方案配合）（✅ 已完成，2026-12-25）**
   - ✅ OG/Twitter、canonical、JSON-LD、`robots.txt`、`sitemap.xml`（含 hreflang 互指）、`/en/` 独立页、`llms.txt`、分享封面 `assets/og-cover.png`（1280×640）
   - ✅ 官网与仓库双向链接：README → 官网；官网 → 仓库、Releases、Discussions、Docs
   - ⏭️ 搜索平台提交 sitemap（Google / Bing / 百度）已决定不做（2026-12-25：无相关账号；`sitemap.xml` 与 `robots.txt` 已就绪，站内链接足够让爬虫自然发现）
3. **文档站（已决定不做，2026-12-25）**
   - ~~用 MkDocs Material / VitePress 将 `docs/` 发布为可搜索文档站（可挂在官网 `/docs/` 或独立子域）~~：维护成本与双份内容同步风险高于收益，继续使用 GitHub 上的 Markdown 文档
   - 保留 GitHub Markdown 为源文件，构建时生成；加 `hreflang` 与 sitemap
   - 文档站上线后，Google 搜索长尾词（控件属性、XML 写法、CEF 配置）会比 GitHub blob 页面更易排名
4. **搜索引擎与 AI 搜索**
   - ~~Google Search Console、Bing Webmaster、百度搜索资源平台提交 sitemap~~（2026-12-25 决定不做：无相关账号；站点已提供 `sitemap.xml` / `robots.txt`）
   - 仓库根目录或站点增加 `llms.txt`，汇总项目定位、文档索引、核心卖点
   - 在 README 突出 AI 技能（Claude / WorkBuddy / TRAE），方便 AI 工具引用
5. **文档图片优化（已评估，不做，2026-12-25）**
   - ~~`docs/Images` 7.2 MB PNG → WebP~~：实测无损 WebP 约 2.95 MB（-60%），但图片不随 SDK 分发、官网使用独立素材，收益仅限仓库体积与文档加载
   - ~~给图片补 `alt`~~：README 与 `docs/*.md` 的 18 处图片引用已 100% 带 `alt`
   - 中英链接一致性已由 CI 的 `test_docs`（相对链接 + 中英成对）持续守护

### 4.4 P1/P2：生态分发

| 渠道 | 动作 | 负责人 | 说明 |
| :--- | :--- | :--- | :--- |
| Awesome 列表 | 向 `awesome-cpp`、`awesome-gui`、`awesome-windows`、`awesome-cross-platform` 等提 PR | `[协作]` | 我准备条目文案与 PR 描述；你提交或授权 Token |
| 包管理器 | vcpkg port、Conan recipe、MSYS2 PKGBUILD、Homebrew tap（按平台优先级） | `[协作]` | 先做 vcpkg/Conan：初稿已放在 `packaging/vcpkg/`、`packaging/conan/`；**vcpkg 已于 2026-12-26 在真实环境实测**（`x64-windows-static` 安装 + 消费端运行通过；`x64-windows-static-md` 与 `sdl3` 为已知限制），提交主仓库前仍需 Skia 自动构建等改造（见 `docs/misc/Package-Manager-Recipes.md`） |
| 容器/开发环境 | 提供 Linux Dockerfile / Dev Container | `[AI]` 起草，`[协作]` 验证 | 降低 Linux 首次构建门槛 |
| 技术文章 | 5 个选题：现代化改造、XML+Skia 聊天界面、Win7 CEF 156/109、AI 技能实践、跨平台构建系统 | `[协作]` | ✅ 已完成（2026-12-26）：首篇中英文初稿见 `docs/misc/articles/`；中文版已发布到多个内容平台（链接不在此记录），英文版暂不发布 |
| 视频 | 15 秒演示 GIF + 5 分钟上手视频 | `[协作]` | 我提供分镜与脚本；你录制并发布 B 站/YouTube |
| Awesome 列表 | 精选列表的条目 PR | `[协作]` | ⚠️ 已提交 2 个（2026-12-26）：`0voice/Awesome_c-cpp_Projects`、`RobLoach/awesome-sdl`，等待评审；awesome-cpp 因“2024 年后创建的仓库一律关闭”永久不可用 |
| 国内镜像 | Gitee / GitCode / CNB 同步 + 社区账号 | `[你]` | ⏭️ 已决定不做（2026-12-25） |
| 相关项目互链 | 在 duilib / NIM_Duilib_Framework 等相关生态中合理引用（遵守各项目规则） | `[协作]` | 先沟通再提 PR，避免被视为广告 |
| Showcase | 收集使用 nim_duilib 的产品/项目，放 README 与官网 | `[协作]` | 需要你或社区提供案例 |

**Awesome 列表调研结论（2026-12-26，逐一核对了各仓库规则与活跃度）**

- ✅ **`0voice/Awesome_c-cpp_Projects`（约 1.5k stars，2025-08 活跃）**：有“图形界面”分类（已收录 Qt、WTL、AUI、Boden、CEGUI、Elements），条目格式 `| [名称](链接) | 中文简介 |`，无 CONTRIBUTING 限制；中文受众匹配 —— **建议优先提交**。
- ✅ **`RobLoach/awesome-sdl`（47 stars，2026-12 活跃）**：有 `GUI & UI Toolkits` 分类，CONTRIBUTING 要求表格 `| [library](link) | Description | [MIT][MIT] |`、描述不加句号、需满足“被社区使用 / 活跃维护 / 至少有文档”，无年份门槛 —— **建议提交**，描述需点明 SDL3 后端。
- ⚠️ `uhub/awesome-cpp`（约 1.2k stars，活跃）：README 是上千条无分类的扁平列表（已含 `duilib/duilib`），无 CONTRIBUTING，追加一行价值与审核路径都不明确 —— 优先级最低。
- ❌ `jobbole/awesome-cpp-cn`（约 11k stars）：2023-12 后停更、12 个 open issue，且为 awesome-cpp 的中文翻译，不建议提交。
- ❌ `xwal/awesome-cef`（5 stars）：2015 年后停更，不建议提交。
- 🔎 `HelloGitHub`：中文读者量大，但属编辑挑选制（需自荐），成功率取决于项目故事性，列为后续可选项。
- ⛔ `fffaraz/awesome-cpp`：`CONTRIBUTING` 规定“2024 年之后创建的仓库一律关闭并举报”，本项目永久不符合，不再提交。

### 4.5 P2：长期运营

- 固定发布节奏（例如每个稳定版本都发 GitHub Release + Release Notes + 官网更新）
- 每月整理一次 Contributors / 感谢名单；在 Release Notes 中致谢
- 维护 Roadmap 与 Milestones；让外部用户看到下一步计划
- 可选：`CITATION.cff`（便于学术引用与发现）、OpenSSF Scorecard 徽章、Star History 图表
- ⏭️ ~~可选：自定义域名、文档站搜索、版本化文档~~（2026-12-25 决定不做自定义域名，继续使用 `rhett-lee.github.io`）

---

## 5. 分工清单

### 5.1 我可以直接完成（`[AI]`）

- [x] 改造 `README.md` / `README.en.md` 首屏：徽章、目录、官网/Release/Docs/Discussions 入口、演示素材位、方案对比、Contributors、AI 技能简介（2026-12-25 完成；演示素材目前是静态截图，GIF 待阶段 2 补充）
- [x] 新增 `CONTRIBUTING.md` / `CONTRIBUTING.en.md`、`CODE_OF_CONDUCT.md` / `.en.md`、`SECURITY.md` / `.en.md`（2026-12-25）
- [x] 完善 `.github/ISSUE_TEMPLATE/*`、`pull_request_template.md`、`config.yml`（2026-12-25）
- [x] 编写 `.github/workflows/*.yml` 初版（轻量检查；可选构建矩阵）（2026-12-25：`ci.yml` 覆盖 ubuntu + windows 的脚本单测与属性别名检查，构建矩阵待评估）
- [x] 生成 1280×640 Social preview / OG 封面图（2026-12-25：`docs/Images/social-preview.png`）
- [x] 起草 Release Notes 模板、版本发布清单、回填现有 tag 的说明（2026-12-25：`docs/misc/GitHub-Release-Guide.md` 与 `build/release.py finalize` 已产出中英 `RELEASE-NOTES`）
- [x] 起草 `llms.txt`、README AI 技能区块（2026-12-25）
- [x] 整理 good first issue 清单与 Issue 文案（2026-12-25：`docs/misc/Good-First-Issues.md` 含 10 条可直接创建的文案，创建动作见 4.2.3 `[协作]`）
- [x] 起草技术文章（中文 + 英文）、Awesome 条目文案、vcpkg/Conan recipe 初稿（2026-12-26：文章初稿见 `docs/misc/articles/`；Awesome 条目已提交 2 个 PR；recipe 初稿见 `packaging/vcpkg/`、`packaging/conan/`，说明与差距见 `docs/misc/Package-Manager-Recipes.md`）
- [x] ~~文档图片转 WebP、补 `alt`、检查中英文链接一致性~~ —— 已评估不做（2026-12-25）：alt 已全覆盖、链接由 CI 守护、WebP 收益有限
- [x] 配合官网方案实现 SEO、`/en/`、`robots.txt`、`sitemap.xml`（2026-12-25：另含 `llms.txt`、JSON-LD 与 OG 封面）

### 5.2 需要你来做（`[你]`）

- [x] 在 GitHub 仓库 About 填写 Website、更新 Description、补充 Topics、上传 Social preview、Pin 仓库（2026-12-25 已完成）
- [x] 在 GitHub 创建 Release 并上传体验包/SDK 包（或提供最小权限 Token 让我代做）（2026-12-25：`v1.0.2026.1225` 已发布）
- [x] 确认体验包形态（轻量包 / 完整包 / 是否同时提供 SDK 包）（2026-12-25：SDK 包 + 轻量体验包，7z 固实压缩）
- [x] 在仓库 Settings 中确认 Actions 已启用、设置标签、创建 Discussions 分类与置顶帖（2026-12-25：分类与置顶帖已完成；标签沿用默认，未新增）
- [x] 发布技术文章、录制视频、在社区发帖（或提供登录态/授权）（2026-12-26：中文技术文章已发布到多个内容平台，链接不在本仓库记录；视频与社区发帖仍未开始）
- [x] ~~登录 Google Search Console / Bing / 百度站长提交 sitemap~~ —— 已决定不做（2026-12-25：无相关账号）
- [ ] 提交 Awesome / 包管理器 PR（或提供 Token）
- [x] ~~决定是否建立国内镜像、自定义域名、Roadmap 公开程度~~ —— 已决定均不做（2026-12-25）：不建国内镜像、不启用自定义域名、不单独维护公开 Roadmap
- [ ] 网络稳定时推送本地提交（当前本地还有规划文档与合并提交待推送）

### 5.3 授权后我可以代为完成（`[协作]`）

| 事项 | 需要你提供 | 我可以完成 |
| :--- | :--- | :--- |
| 设置仓库 About / Social preview | Fine-grained PAT（仅目标仓库）或已登录 `gh` CLI | 调 API 设置并验证 |
| 创建 Release / 上传资产 | Token + 确认包内容 | 整理产物、创建 Release、校验下载链接 |
| 提交 Awesome / 包管理器 PR | Token 或你确认文案 | 生成 PR、跟进 CI 报错 |
| 启用/调试 GitHub Actions | 仓库 Actions 权限 | 提交 workflow、修复检查失败 |
| 发布文章/视频 | 平台登录态或你手动发布 | 初稿、配图、排版、链接检查 |
| 搜索引擎验证 | 平台账号 + 验证码 | 添加验证文件/meta、检查 sitemap |

---

## 6. 建议执行顺序

### 阶段 0：先补齐“能下载、能跳转”

- [x] `[你]` 完成仓库 About（Website / Description / Topics / Social preview / Pin）（2026-12-25）
- [x] `[AI]` 生成 Social preview 封面图，并提交 README 首屏改造（含官网、Releases、Docs 入口）（2026-12-25）
- [x] `[协作]` 创建第一个 GitHub Release（可先回填最新 tag），上传 Windows 轻量体验包（2026-12-25：`v1.0.2026.1225`，含 SDK 包与体验包）
- [x] `[AI]` 官网增加“下载体验”入口，确认与仓库双向链接（2026-12-25：Hero 主按钮“下载体验包”→ Releases 最新版，Quick Start 副标题补充 Windows 体验包下载提示；官网原有的仓库 / Releases / Discuss 入口与 README 官网徽章构成双向链接）

### 阶段 1：补齐信任与贡献入口

- [x] `[AI]` 新增 CONTRIBUTING / CODE_OF_CONDUCT / SECURITY / Issue 模板 / PR 模板（2026-12-25）
- [x] `[AI]` 新增轻量 CI workflow 与徽章（先跑脚本单测、链接检查、文档同步检查）（2026-12-25：`ci.yml` + README 徽章）
- [x] `[协作]` 设置 Discussions 分类、置顶欢迎帖、创建首批 good first issue（2026-12-25）
- [x] ~~`[你]` 提交 Google / Bing / 百度 sitemap（配合官网 SEO 上线）~~ —— 已决定不做（2026-12-25：无相关账号）
- [x] ~~`[AI]` 文档图片 WebP 化、README.en 同步检查~~ —— 已评估不做（2026-12-25）；README 中英同步检查后续并入 4.3 的可选项

### 阶段 2：扩大曝光

- [x] `[协作]` 发布 2 篇技术文章（中文 + 英文）并附官网/Release 链接（2026-12-26：中文已发布到多个内容平台，链接不在本仓库记录；英文版暂不发布）
- [ ] `[协作]` 提交 2–3 个 Awesome 列表 PR
- [ ] `[协作]` 发布 15 秒演示 GIF 与 5 分钟上手视频
- [ ] `[协作]` 评估并提交 vcpkg / Conan 等包管理器收录
- [x] ~~`[AI]` 起草文档站配置（MkDocs/VitePress），`[你]` 确认部署方式~~ —— 已决定不做（2026-12-25）：继续以 GitHub Markdown 文档为准，不引入第二套文档站

### 阶段 3：持续运营与复盘

- [ ] `[协作]` 固定发布节奏，Release Notes 与 CHANGELOG 对齐
- [ ] `[协作]` 每月复盘 GitHub Traffic、Search Console、Release 下载量
- [ ] `[协作]` 维护 Showcase、Contributors 致谢（公开 Roadmap 已决定不做）
- [x] ~~`[你]` 按需推进国内镜像与社群~~ —— 国内镜像已决定不做（2026-12-25），社群账号按需自定

---

## 7. 验收指标

| 指标 | 当前基线 | 观察目标（建议，由你确认） | 数据来源 |
| :--- | :--- | :--- | :--- |
| GitHub Stars | 347 | 持续增长，关注来源质量 | 仓库页 |
| Forks | 95 | 持续增长 | 仓库页 |
| 仓库访问 / 克隆 / 来源站点 | 待查 | 建立基线并按月对比 | GitHub Insights → Traffic |
| GitHub Releases 数 / 下载量 | 0 / 0 | 至少 1 个稳定 Release；体验包有持续下载 | Releases 页面 |
| Community Health | 57% | 提升到 80%+ | GitHub Community Profile |
| 搜索收录与曝光 | 待查 | 中英文页面均收录；核心词有曝光 | Search Console / Bing / 百度 |
| Discussions 活跃度 | 待观察 | 有 Q&A / Show and tell 沉淀 | Discussions |
| 外部贡献 | 10 contributors | 新增平台验证/文档/示例贡献者 | Contributors 列表 |
| Awesome / 包管理器收录 | 0 | 至少 1 个列表或包索引 | 对应仓库/索引 |
| 官网访问量 | 待统计 | 按月环比增长 | 站点统计 / Search Console |

---

## 8. 风险与注意事项

1. **CI 成本**：Skia/CEF 构建耗时长、占用大；轻量检查放 PR，全量构建放手动/定时/tag，并做好缓存。
2. **发布合规**：体验包/SDK 包必须带 `LICENSES/`、`THIRD-PARTY-NOTICES` 与 CEF 许可说明；Windows 7 使用 CEF 109，避免对不支持组合做过度承诺。
3. **平台验证表述**：README 已明确“没有验证记录不写成支持”；新增发布说明与宣传文案需保持同样口径（如 macOS arm64 仍为未验证）。
4. **中英文同步**：README、文档、Issue 模板、Release Notes 均需成对维护；用 CI 检查链接与章节漂移。
5. **版本与 Tag**：不要重写已有 tag；新增 Release 时保持与 `duilib/duilib_version.h` 一致；避免 `(main)` 这类带括号的标签继续扩散。
6. **社区规则**：技术文章以内容为主、链接自然放置；不要刷 Star、刷下载、跨版块重复发广告；向相关项目提 PR 前先沟通。
7. **隐私与第三方脚本**：官网访问统计（CounterAPI/jsDelivr）与发布包内的第三方组件需评估隐私与许可；Token 使用最小权限并设有效期。
8. **推送与部署**：GitHub 推送偶发超时；先 `git fetch` 确认远端状态，不强制推送；本地规划文档尚未提交，提交前先确认是否要纳入仓库。

---

## 9. 最小行动清单（建议先做这 5 件）

- [x] `[你]` 填仓库 Website、更新 Description 与 Topics、上传 Social preview、Pin 仓库（2026-12-25）
- [x] `[AI]` 改造 README / README.en 首屏，并生成 Social preview 封面图（2026-12-25）
- [x] `[协作]` 创建第一个 GitHub Release，上传 Windows 轻量体验包（2026-12-25：`v1.0.2026.1225`）
- [x] `[AI]` 补齐 CONTRIBUTING、Issue/PR 模板、轻量 CI 与徽章（2026-12-25）
- [x] `[协作]` 发布第一篇技术文章 + 提交第一个 Awesome 列表 PR（2026-12-26：中文文章已发布到多个内容平台，链接不在本仓库记录；Awesome 已提交 2 个 PR，等待评审）
