# nim_duilib 主页推广与获客方案

> 文档日期：2026-12-25  
> 关联仓库：
> - 主页：<https://rhett-lee.github.io/>（仓库 `rhett-lee/rhett-lee.github.io`）
> - 主项目：<https://github.com/rhett-lee/nim_duilib>
>
> 负责人标记：
> - `[AI]`：我可以直接完成，不需要你额外操作
> - `[你]`：需要你在 GitHub / 社区账号 / 本地环境中操作或决策
> - `[协作]`：我先产出初稿、素材或脚本，你确认后发布/上传

---

## 0. 进度更新（2026-12-25）

- ✅ **阶段 0 完成**：官网改动已通过 PR 合并到 `main` 并发布；线上 `/`、`/en/`、`/sitemap.xml`、`/robots.txt`、`/llms.txt`、`/assets/og-cover.png` 均返回 200。
- ✅ **SEO 基建完成**：canonical、hreflang（zh-CN / en / x-default）、OG + Twitter 卡片、JSON-LD、`robots.txt`、`sitemap.xml`、`/en/` 独立英文页（`tools/gen_en.py` 生成）、站点 `llms.txt`、1280×640 分享封面。
- ✅ **仓库与发布侧完成**：About（Website / Description / Topics / Social preview / Pin）已填写；README/README.en 首屏含官网入口、徽章与截图；Windows 体验包以 7z 固实压缩随 `v1.0.2026.1225` 发布（SDK 16.4 MB、示例包 33.1 MB）。
- ✅ **外链初稿完成**：awesome-cpp 条目与 PR 描述已产出，PR 已提交（等待维护者评审与 CI）。
- ⏭️ **已决定不做**：搜索引擎 sitemap 提交（无相关账号）、国内镜像、自定义域名、独立文档站。
- 🔎 **评估结论（2026-12-25）**：站点截图 WebP 化与首屏预加载**建议实施**——27 张 PNG 6.77 MB → 单档 1600px WebP q82 约 1.56 MB（-77%），首屏 1.19 MB → 0.15 MB（-87%）；与主仓库 `docs/Images` 的“不做”是两回事。
- ✅ **竞品对比区块完成并已上线（2026-12-25）**：官网新增 `#compare` 区块，对比 nim_duilib / Qt Widgets / Dear ImGui / Electron 的定位、界面描述、渲染、依赖体积、许可、典型场景与上手成本，中英双语、移动端表格内部滚动，导航新增「对比」入口；`develop` 合并到 `main` 后线上 `/` 与 `/en/` 均已包含该区块。
- ❌ **awesome-cpp 收录失败（2026-12-25）**：PR #1961 被维护者关闭且无评论；该仓库 `CONTRIBUTING.md` 明确“2024 年之后创建的仓库一律即时关闭并举报”，nim_duilib 仓库建于 2024-05，故不再向该列表提交，避免账号被标记。
- ✅ **FAQ 扩展与隐私说明完成（2026-12-25）**：FAQ 增至 11 条（新增 Qt/ImGui/Electron 区别、duilib 迁移、WebAssembly、高 DPI、包管理器现状），访问计数脚本改为加载失败静默兜底，页脚新增隐私说明（仅统计次数、无 Cookie 追踪）。
- ✅ **技术文章（2026-12-26）**：中英文初稿已产出，保存在 `docs/misc/articles/`（`nim-duilib-modernization.md` / `.en.md`）；中文版已发布到多个内容平台，**发布链接不在本仓库记录**；英文版因当前网络环境无法访问相关站点，暂不发布。
- ⏳ **仍待推进**：演示视频/GIF、包管理器 recipe、基线数据复盘。

---

## 1. 目标与现状

### 1.1 目标

让正在寻找 **C++ 跨平台桌面 UI 框架** 的新用户，在以下三个入口发现 `nim_duilib` 并进入主页/仓库：

1. **GitHub 站内**：搜索、Topics、Awesome 列表、Trending、Release
2. **搜索引擎与 AI 搜索**：Google / Bing / 百度 / ChatGPT / Perplexity 等
3. **技术社区与内容平台**：掘金、知乎、CSDN、V2EX、Reddit、Hacker News、B 站等

### 1.2 方案建立时的基线（2026-12-25 通过 GitHub API 获取）

> 下表是建立方案时的快照，用于对照；已完成/已放弃的项见第 0 节与第 2 节。

| 项目 | 当前值 |
| :--- | :--- |
| Stars / Forks | 347 / 95 |
| Discussions | 已开启 |
| 默认分支 | `main` |
| 仓库 Homepage 字段 | **空** |
| 仓库 Description | 中文，未包含 C++20 / FreeBSD / CEF / WebView2 等关键词 |
| 仓库 Topics | `c-plusplus`, `duilib`, `gui`, `linux`, `macos`, `qt`, `sdl3`, `ui`, `win32-cpp`, `win32gui`, `windows` |
| 官网是否出现在 README | **否**（README.md / README.en.md 均无官网链接） |
| 主页 SEO 基础 | 无 Open Graph / Twitter Card / canonical / JSON-LD / robots.txt / sitemap.xml |
| 主页中英文 | 同一 URL 前端切换（`data-lang`），英文独立 URL 缺失 |
| 主页截图体积 | `assets/` 约 6.9 MB（PNG） |

### 1.3 现状诊断

| # | 问题 | 影响 | 解决方向 | 负责人 |
| :-: | :--- | :--- | :--- | :--- |
| 1 | 仓库 `homepage` 为空，README 未链接官网 | GitHub 流量无法导到主页 | 填 Website 字段、README 首屏加官网入口 | `[你]` + `[AI]` |
| 2 | 仓库描述为纯中文，关键词不足；Topics 缺少 C++20 / Skia / 跨平台 / FreeBSD / XML / CEF 等 | GitHub 搜索与英文用户触达弱 | 重写 Description、补充 Topics | `[你]` |
| 3 | 主页无 OG / Twitter 卡片、无封面图 | 分享到微信、飞书、X、Reddit 时没有预览图，点击率低 | 增加 meta 与 1200×630 封面图 | `[AI]` |
| 4 | 无 canonical / robots.txt / sitemap.xml / JSON-LD | 搜索引擎收录慢、抓取结构不清晰 | 补齐站点 SEO 基础文件 | `[AI]` |
| 5 | 中英文同 URL 前端切换 | 搜索引擎主要收录中文默认页，英文长尾词覆盖弱 | 增加 `/en/` 独立页面 + `hreflang` | `[AI]` |
| 6 | 无免编译体验包、无演示视频/GIF | 新用户看到“装 VS + 编 Skia”容易流失 | 发布 Windows 体验包 + 15 秒演示视频 | `[协作]` |
| 7 | 页面截图 6.9 MB PNG | 移动端和弱网首屏偏慢，影响体验与搜索排名 | 转 WebP/AVIF、压缩、预加载首屏 | `[AI]` |
| 8 | 站外内容分发几乎空白 | 新用户来源单一，只靠 GitHub 自然流量 | 技术文章、Awesome 列表、包管理器、视频 | `[协作]` |

---

### 1.4 数据快照（2026-12-26 通过 GitHub API 获取）

| 指标 | 方案建立时（2026-12-25） | 当前（2026-12-26） | 说明 |
| :--- | :-: | :-: | :--- |
| Stars / Forks / Watchers | 347 / 95 / — | **347 / 95 / 9** | 24 小时内无变化，属正常 |
| 仓库 Homepage 字段 | 空 | **https://rhett-lee.github.io/** | 已完成 |
| Topics 数量 | 11 | **20** | 补充了 cpp20 / skia / freebsd / cef / webview2 / xml 等 |
| README 图片（首屏 4 张） | 1007 KB PNG | **78 KB WebP** | -92%，见 §2 阶段 1 |
| 官网首屏图片 | 1.19 MB PNG | **约 0.15 MB WebP** | -87%，`/` 与 `/en/` 均生效 |
| Release 资产下载量 | 0（尚未发布） | **5**（`v1.0.2026.1225`，5 个资产） | 发布 1 天，含 SDK 与示例包 |
| Discussions | 已开启 | 已开启（6 个分类 + 置顶欢迎帖） | 已完成 |
| 外链 PR | — | **3 个已提交**：awesome-cpp（被关闭）、0voice、awesome-sdl | 后两个等待评审 |

> 复盘节奏：每月初用同一组 API 取数补一行，观察 Stars / 下载量 / 外链收录的变化。

---

## 2. 分工总览

| 阶段 | 事项 | 负责人 | 产出/验收 |
| :--- | :--- | :--- | :--- |
| 阶段 0 | 完成合并提交并推送到 GitHub，确认 Pages 更新 | `[AI]`（需网络）或 `[你]` | ✅ 已完成（2026-12-25）：PR 合并到 `main` 后 Pages 自动发布，线上 `/`、`/en/`、`/sitemap.xml`、`/robots.txt` 均 200 |
| 阶段 1 | GitHub 仓库设置（Website / Description / Topics / Social preview / Pin） | `[你]` | 仓库 About 区域完整，主页可从仓库直达 |
| 阶段 1 | 主页 SEO 基建（OG、Twitter、canonical、JSON-LD、robots、sitemap、`llms.txt`） | `[AI]` | ✅ 已完成（2026-12-25）：`index.html` 头部补齐 meta 与 JSON-LD，新增 `robots.txt`、`sitemap.xml`、`llms.txt` 与 `assets/og-cover.png`（1280×640） |
| 阶段 1 | `/en/` 独立英文页 + `hreflang` | `[AI]` | ✅ 已完成（2026-12-25）：`/en/index.html` 由 `tools/gen_en.py` 生成，`data-default-lang="en"` 固定英文首屏，语言按钮在 `/` 与 `/en/` 间跳转，双方 canonical + hreflang 互指 |
| 阶段 1 | README / README.en 首屏改造 | `[AI]` | ✅ 已完成（2026-12-25）：首屏含官网入口与徽章、定位说明、截图与快速开始 |
| 阶段 1 | 图片性能优化（WebP/AVIF、预加载） | `[AI]` | ✅ 已完成（2026-12-25）：27 张 PNG 6.77 MB → 1600px WebP q82 共 1.56 MB（-77%），首屏 1.19 MB → 0.15 MB（-87%）；首图 preload + `fetchpriority="high"`，画廊图本就 `loading="lazy"` |
| 阶段 1 | 主页转化优化（下载体验按钮、对比区块） | `[AI]` 出代码，`[协作]` 提供下载包 | ✅ 已完成（2026-12-25）：下载入口 + `#compare` 竞品对比表（中英双语、移动端表格内滚动） |
| 阶段 1 | 搜索引擎提交（Google / Bing / 百度） | `[你]` | ⏭️ 已决定不做（2026-12-25：无相关账号）；`sitemap.xml` / `robots.txt` 已提供，依赖自然抓取 |
| 阶段 2 | Windows 免编译体验包 | `[协作]` | ✅ 已完成（2026-12-25）：`v1.0.2026.1225` 发布 SDK 与示例包（7z 固实压缩，33.1 MB），Hero 按钮指向 Releases |
| 阶段 2 | 演示视频 / GIF | `[协作]` | ⏳ 待办：README 与主页 Hero 暂无动态演示 |
| 阶段 2 | 技术文章（中文 + 英文） | `[协作]` | ✅ 已完成（2026-12-26）：初稿见 `docs/misc/articles/`；中文版已发布到多个内容平台（链接不在此记录），英文版暂不发布 |
| 阶段 3 | Awesome 列表 PR | `[协作]` | ⚠️ 已提交 2 个（2026-12-26）：`0voice/Awesome_c-cpp_Projects`「框架」分类、`RobLoach/awesome-sdl` 的 `GUI & UI Toolkits`；awesome-cpp 因 2024 年仓库门槛被关闭，不再提交 |
| 阶段 3 | 包管理器收录（vcpkg / Conan / MSYS2 / Homebrew） | `[协作]` | ⏳ 未启动：需长期维护 port，建议按精力再定 |
| 阶段 3 | 国内镜像与社区运营 | `[你]` | ⏭️ 国内镜像已决定不做（2026-12-25）；社群/公众号仍可选 |
| 阶段 3 | 独立文档站（MkDocs/VitePress） | — | ⏭️ 已决定不做（2026-12-25）：继续使用 GitHub Markdown 文档 |
| 持续 | 发布节奏、Discussions、good first issue、数据复盘 | `[协作]` | 🔄 基础已就绪（CI、Discussions 分类与置顶帖、首批 good first issue）；缺每月数据复盘 |

---

## 3. 我可以直接完成的事项（`[AI]`）

以下事项不需要你提供账号或人工操作，我可以直接改代码/生成文件并验证。

### 3.1 P0：页面 SEO 与分享基础

1. **Open Graph / Twitter Card（✅ 已完成）**
   - 在 `index.html` 的 `<head>` 增加：
     - `og:type`、`og:title`、`og:description`、`og:url`、`og:image`、`og:image:width/height`
     - `twitter:card=summary_large_image`、`twitter:title`、`twitter:description`、`twitter:image`
     - `canonical`
   - 生成 `assets/og-cover.png`（1200×630），使用现有截图 + 品牌标识 + 一句话定位。
   - 验收：用浏览器/抓取工具检查 meta 完整，分享预览图可访问。

2. **结构化数据与抓取文件（✅ 已完成）**
   - 增加 JSON-LD：`SoftwareSourceCode` / `SoftwareApplication`，包含名称、描述、许可证、仓库地址、官网地址、编程语言。
   - 新增 `robots.txt`（允许抓取，声明 sitemap 地址）。
   - 新增 `sitemap.xml`（包含 `/`、`/en/`）。
   - 新增 `llms.txt`（面向 AI 搜索/助手的项目摘要、文档索引、核心卖点）。

3. **独立英文页面（✅ 已完成）**
   - 新增 `/en/index.html`，默认 `data-lang="en"`，导航/切换按钮指向中文页。
   - 中英文页面互相加 `hreflang="zh-CN"` / `hreflang="en"` / `hreflang="x-default"`。
   - 验收：直接访问 `/en/` 显示英文；语言切换在两页间正常跳转；无重复内容惩罚风险（canonical 指向各自语言版本）。

4. **性能优化（⏳ 评估完成，建议实施）**
   - 实测：`assets/screenshots` 27 张 PNG 共 6.77 MB，首屏 hero 3 张 1.19 MB（`controls.png` 427 KB 非懒加载）
   - 方案与收益：单档 1600px WebP q82 → 全站 1.56 MB（-77%）、首屏 0.15 MB（-87%）；纯 WebP 不缩放 2.67 MB（-61%）；AVIF q60 原生分辨率 1.34 MB（-80%，编码慢、需回退）
   - 配套：首图 `<link rel="preload" as="image" fetchpriority="high">`、画廊图补 `width/height` 消除 CLS、lightbox 复用 `src` 需保持 1600px 以上清晰度
   - 备注：与主仓库 `docs/Images` 的 WebP 决策不同——那边不面向访客、已判定不做；站点图属首屏 LCP，收益显著

### 3.2 P0：README 与仓库文案

1. **README / README.en 首屏改造（✅ 已完成）**
   - 顶部增加：官网徽章/链接、License、C++20、平台、示例数量等 badges。
   - 首屏加入演示截图/GIF 占位（待素材后替换）。
   - 增加“3 行看懂 nim_duilib”定位说明。
   - 增加“与 duilib / Qt / ImGui 的定位对比”简表（客观描述，不贬低竞品）。
   - 快速开始保留 4 条命令，并链接到主页与文档。
   - 验收：README 首屏在 GitHub 上直接可看到官网入口、定位与截图。

2. **仓库 About 文案建议（✅ 已完成：你已填写 Website / Description / Topics / Social preview）**
   - 提供英文+中文双语 Description 文案（你复制到 GitHub 设置）。
   - 提供 Topics 建议清单（你勾选/粘贴）。

3. **Release Notes 模板与 CHANGELOG 摘要（✅ 已完成：`build/release.py finalize` 自动生成中英 RELEASE-NOTES）**
   - 提供中英文 Release Notes 模板，便于你每次发版时直接填。

### 3.3 P1：主页转化与内容

1. **主页增加“下载体验”入口（✅ 已完成）**
   - Hero 增加按钮，链接到 `https://github.com/rhett-lee/nim_duilib/releases/latest`（或你指定的固定 tag）。
   - 说明“无需编译，下载解压即可运行示例”（待体验包上线后启用）。

2. **增加“为什么选择 nim_duilib / 方案对比”区块（✅ 已完成）**
   - 页面新增 `#compare` 区块：7 个维度对比 Qt Widgets / Dear ImGui / Electron，客观陈述不贬低竞品；原「平台能力对比」矩阵保留。
   - 承接 “C++ UI framework”、“duilib vs Qt”、“跨平台桌面 UI” 等搜索意图。
   - 内容保持客观：适用场景、能力差异、迁移成本。

3. **FAQ 扩展与关键词覆盖（✅ 已完成，2026-12-25）**：新增 5 条问答（与 Qt/ImGui/Electron 区别、从 duilib 迁移、WebAssembly、高 DPI 与多屏、包管理器现状），FAQ 共 11 条；22 张图片 `alt` 早已齐全。
   - 补充“和 Qt / ImGui / Electron 有什么区别”“是否支持 WebAssembly”“是否支持高 DPI”“如何迁移旧 duilib 项目”等问答。
   - 为页面图片补全中英文 `alt` 文本。

4. **访问统计与隐私说明（✅ 已完成，2026-12-25）**
   - 计数脚本改为 `typeof Counter` 判断 + `try/catch`，CDN 被拦截时静默跳过，不影响页面渲染与交互
   - 页脚新增隐私说明：仅统计访问次数、不采集个人信息、不使用 Cookie 追踪

### 3.4 P1：文章与外部提交材料（初稿）

1. **技术文章初稿（✅ 已完成，2026-12-26）**
   - 产出：`docs/misc/articles/nim-duilib-modernization.md` 与 `.en.md`（选题为下方第 1 条）；中文版已发布到多个内容平台，发布链接不在本仓库记录；英文版暂不发布。
   - 后续可继续采用的选题：
     - 《从 duilib 到 nim_duilib：一个 C++ 桌面 UI 框架的现代化改造》
     - 《XML + Skia：如何用 C++ 写一个跨平台聊天客户端界面》
     - 《Windows 7 也能用 Chromium：CEF 156 / 109 的兼容方案》
     - 《让 AI 读懂你的 UI 框架：nim_duilib 的 AI 技能实践》
   - 每篇包含：痛点、方案、截图/GIF、关键代码、官网与仓库链接。

2. **Awesome 列表提交文案（⚠️ awesome-cpp 已关闭，2026-12-25）**：条目与 PR 文案已产出并提交 PR #1961，但被关闭（该列表要求仓库创建于 2024 年之前）；后续如再尝试，须先确认目标列表自身的贡献规则与时效门槛。
   - 整理可提交的列表与对应条目文案（`awesome-cpp`、`awesome-gui`、`awesome-windows`、`awesome-cross-platform`、`awesome-sdl` 等）。
   - 提供符合各列表格式的 PR 描述草稿。

3. **包管理器 recipe 初稿**
   - 可先起草 `vcpkg` port（`portfile.cmake` / `vcpkg.json`）与 Conan recipe 初稿；实际构建验证与 PR 提交需要 `[协作]`。

### 3.5 数据与验收

- 基线数据：已在 §1.2 建立方案建立时的快照（stars 347 / forks 95、访问与收录待补），后续可每月补一次对比。
- 每次改动后检查：本地预览、页面无控制台错误、图片无破图、中英文/明暗主题/移动端布局正常。

---

## 4. 需要你来做的事项（`[你]`）

以下事项涉及账号权限、仓库设置或人工决策，需要你操作（或明确授权我代为操作）。

### 4.1 GitHub 仓库设置（✅ 已完成，2026-12-25）

1. **About → Website**
   - 填入：`https://rhett-lee.github.io/`

2. **About → Description**（建议替换为）：
   ```text
   Cross-platform C++20 desktop UI framework (Windows/Linux/macOS/FreeBSD) — XML layouts, Skia rendering, 50+ controls, CEF/WebView2, SDL3. 基于 duilib 的现代跨平台桌面 UI 库。
   ```

3. **About → Topics**（建议补充）：
   ```text
   cpp20, cross-platform, skia, freebsd, xml, ui-framework, desktop, cef, webview2, cmake, duilib
   ```
   - 说明：当前包含 `qt`，如果只是为了对比可保留；若担心被误分类为 Qt 项目，可移除。

4. **Social preview**
   - 上传 `assets/og-cover.png`（我生成后提供路径）到 Settings → Social preview。
   - 若你愿意提供 GitHub Token（或已登录 `gh` CLI），我也可以代为设置。

5. **Pin 仓库**
   - 在个人主页 Pin `nim_duilib`，增加曝光。

### 4.2 发布 Windows 体验包（✅ 已完成，2026-12-25）

1. ~~确认要发布的形态~~：最终发布 SDK 包（16.4 MB）与轻量示例包（33.1 MB），均为 7z 固实压缩。
2. ~~本地构建并打包后，在 GitHub Releases 创建版本、上传 zip、填写 Release Notes。~~ → 已随 `v1.0.2026.1225` 发布（含 SHA256SUMS 与中英 RELEASE-NOTES）。
3. ~~如果希望我来执行：需要你确认包内容，并提供可推送的 GitHub Token 或已登录的 `gh` CLI。~~ → 已手工执行完成。

### 4.3 搜索引擎提交（⏭️ 已决定不做，2026-12-25）

> 维护者没有 Google Search Console / Bing Webmaster / 百度搜索资源平台的账号，此项不再推进。
> 站点已提供 `robots.txt` 与 `sitemap.xml`，并主动声明 canonical 与 hreflang，依赖搜索引擎自然抓取；
> 后续如需查看收录情况，可用 `site:rhett-lee.github.io` 在公开搜索结果中自查，无需账号。

1. ~~登录并验证站点所有权~~：
   - Google Search Console：<https://search.google.com/search-console>
   - Bing Webmaster Tools：<https://www.bing.com/webmasters>
   - 百度搜索资源平台：<https://ziyuan.baidu.com/>
2. ~~我可以在你提供验证码后，把验证文件或 `<meta>` 标签加入站点；提交 sitemap 与“请求编入索引”需要你在控制台点击。~~
3. ~~可选：在 Google Search Console 查看搜索词，反馈给我做页面关键词优化。~~

### 4.4 社区与内容发布

1. 注册/登录并发布文章（我提供初稿）：
   - 国内：掘金、知乎、CSDN、博客园、V2EX、开源中国、LinuxDo
   - 国外：Reddit `r/cpp`、Hacker News、Lobsters、X/Twitter、LinkedIn
2. 录制演示视频（我提供分镜和脚本）：
   - 15 秒：控件总览 + 主题切换 + 聊天界面
   - 5 分钟：从克隆到运行 `basic`，再到修改 XML 换肤
   - 发布到 B 站 / YouTube，并回填链接到 README 与主页。
3. 公众号/社群/QQ 群（可选）：发布项目进展与教程。

### 4.5 国内镜像与基础设施（⏭️ 已决定不做，2026-12-25）

> 维护者决定维持现状：不建国内镜像、不启用自定义域名，继续使用 `rhett-lee.github.io`。

1. ~~是否建立 Gitee / GitCode / CNB 镜像（GitHub 在国内访问不稳定）。~~
2. ~~是否使用自定义域名（可选；使用 `rhett-lee.github.io` 也可以）。~~
3. 是否接受第三方 CDN（当前访问统计使用 jsDelivr + CounterAPI），以及是否需要隐私说明。

### 4.6 包管理器与外部 PR

1. 向 `microsoft/vcpkg`、Conan Center、MSYS2、Homebrew tap 等提交 PR（⏳ 未启动）：
   - 需要你的 GitHub 账号、CI 交互与维护者沟通；
   - 我可以先产出 recipe 与 PR 描述初稿。
2. Awesome 列表 PR（✅ 已完成提交，2026-12-25）：`awesome-cpp` 已在 GUI 段新增一行，分支 `add-nim-duilib` 已推送并创建 PR，等待评审。

### 4.7 推送与发布确认（✅ 已完成）

- 官网改动通过 PR #1（下载入口）与 PR #3（SEO 与 `/en/`）合并到 `main`，Pages 已自动发布。
- 分支保护提示：`main` 曾配置必需检查 `github-pages`，导致 PR 提示 `Missing successful active github-pages deployment`；解除该必需检查后即可正常合并。
- `develop` 为官网的日常分支，改动流程：本地提交 → 推送 `develop` → 提 PR 到 `main` → 合并发布。

---

## 5. 需要你授权后我可以做的事（`[协作]`）

| 事项 | 需要你提供 | 我可以完成的部分 |
| :--- | :--- | :--- |
| ~~修改 GitHub 仓库 About~~ | — | ✅ 已完成（2026-12-25） |
| ~~创建 Release 并上传体验包~~ | — | ✅ 已完成（2026-12-25：两个 7z 包 + SHA256SUMS + 中英说明） |
| ~~提交 Awesome 列表 PR~~ | — | ✅ 已完成（2026-12-25：awesome-cpp PR 等待评审） |
| 提交包管理器 recipe PR | Token 或你确认 PR 文案 | 产出 vcpkg/Conan recipe 初稿并按需提交 |
| 发布技术文章 | 各平台登录态（或你手动发布） | 完成初稿、配图、排版、链接检查 |
| 录制演示视频 | 你本机录屏或授权桌面操作 | 提供分镜脚本、录制步骤、字幕文案 |
| 搜索引擎验证 | 平台账号 + 验证码 | 添加验证文件/meta，检查 sitemap |
| ~~配置国内镜像/自定义域名~~ | — | 已决定不做（2026-12-25） | — |

> 安全提示：Token 请使用最小权限（Fine-grained PAT，仅限目标仓库）并设置有效期；不需要把密码或长期 Token 写入仓库。

---

## 6. 建议执行顺序

### 阶段 0：恢复发布（当前）

- [x] `[你]` 或 `[AI]`（网络恢复后）推送 `main`：`git push origin main` —— 已完成（2026-12-25：改走 `develop → PR → main`）
- [x] 确认 GitHub Pages 构建成功，访问 <https://rhett-lee.github.io/> 看到新主页 —— 已完成：线上 `/`、`/en/`、`/sitemap.xml`、`/robots.txt` 均 200
- [x] 确认访问统计脚本正常加载（CounterAPI）—— 已完成：页面正常计次；并补充了 CDN 失败时的静默兜底与页脚隐私说明

### 阶段 1：仓库与页面基建

- [x] `[你]` 完成 GitHub About 设置（Website / Description / Topics / Social preview / Pin）（2026-12-25）
- [x] `[AI]` 增加 OG/Twitter/canonical/JSON-LD、`robots.txt`、`sitemap.xml`、`llms.txt`（2026-12-25）
- [x] `[AI]` 增加 `/en/` 独立英文页与 `hreflang`（2026-12-25：`tools/gen_en.py` 生成，切换在 `/` 与 `/en/` 间跳转）
- [ ] `[AI]` 图片转 WebP/AVIF 与首屏预加载（与主仓库图片优化同为“已评估不做”，若后续关注首屏性能再单独评估）
- [x] `[AI]` 改造 README / README.en 首屏（2026-12-25）
- [x] ~~`[你]` 在 Google / Bing / 百度提交 sitemap~~ —— 已决定不做（2026-12-25：无相关账号）
- [ ] 记录基线数据（stars、访问量、收录数）

### 阶段 2：降低首次体验门槛

- [ ] `[协作]` 制作 Windows 体验包并发布到 GitHub Releases
- [x] `[AI]` 主页 Hero 增加“下载体验”按钮（2026-12-25）
- [ ] `[AI]` 增加“为什么选择 nim_duilib / 方案对比”区块
- [ ] `[协作]` 录制 15 秒演示 GIF/视频并放入 README 与主页
- [x] `[协作]` 发布第一篇中文技术文章（2026-12-26：已发布到多个内容平台，链接不在本仓库记录）

### 阶段 3：站外分发与持续运营

- [x] ~~`[协作]` 发布英文文章（Reddit / Hacker News / Lobsters / dev.to）~~ —— 暂不发布（2026-12-26：相关站点在当前网络环境无法访问）
- [ ] `[协作]` 提交 Awesome 列表 PR
- [ ] `[协作]` 提交 vcpkg / Conan / MSYS2 等包管理器 PR
- [x] ~~`[你]` 建立国内镜像（可选）~~ —— 已决定不做（2026-12-25）；社群/公众号仍可选
- [ ] `[协作]` 建立发布节奏、Discussions 置顶、good first issue
- [ ] 每月复盘一次来源数据并调整关键词与内容

---

## 7. 验收指标（建议，最终目标由你确认）

| 指标 | 当前基线 | 建议观察目标 | 数据来源 |
| :--- | :--- | :--- | :--- |
| GitHub Stars | 347 | 持续增长，重点看来源质量 | GitHub 仓库页 |
| Forks | 95 | 持续增长 | GitHub 仓库页 |
| 主页访问量 | 待统计 | 每月环比增长 | CounterAPI / Search Console / 自建统计 |
| 搜索引擎收录页数 | 待查询 | 中英文页面均被收录 | 公开 `site:` 查询（无需账号） |
| 搜索词曝光 | 待查询 | 覆盖 “C++ UI framework”“duilib”“跨平台桌面 UI”等 | 公开搜索结果 / 第三方工具（无 Search Console 账号） |
| Release 下载量 | 0（暂无体验包） | 体验包上线后统计 | GitHub Releases |
| 外链/文章阅读量 | 0 | 至少 2 篇有效文章 | 各内容平台 |
| Awesome / 包管理器收录 | 0 | 至少 1 个列表或包索引 | 对应仓库/索引 |

> 说明：以上为运营观察指标，不构成效果承诺；建议先补齐基线，再按月度看趋势。

---

## 8. 风险与注意事项

1. **社区规则**：避免刷 Star、刷点击、频繁跨版块发广告；文章以技术内容为主，链接自然放置。
2. **隐私与第三方依赖**：CounterAPI 与 jsDelivr 属于第三方脚本，需评估国内可达性与隐私说明；如不可接受，可改为自托管或移除。
3. **SEO 重复内容**：中英文独立页需正确设置 `canonical` 与 `hreflang`，避免被判定重复内容。
4. **素材与商标**：演示截图与 GIF 中使用到的字体、图标、第三方页面需确认可分发；对比表避免贬低竞品。
5. **发布节奏**：Release 说明保持中英文一致；版本号与 `CHANGELOG.md` 对齐。
6. **网络与部署**：GitHub 推送/Pages 构建偶发超时；推送失败时先 `git fetch` 确认远端状态，不强制推送。

---

## 9. 当前待办（最小行动清单）

- [ ] `[你]` 在 GitHub 仓库 About 填 Website、更新 Description 与 Topics、上传 Social preview、Pin 仓库
- [ ] `[AI]` 在获得确认后，开始实现阶段 1 的页面 SEO / `/en/` / 图片优化 / README 改造
- [ ] `[你]` 确认 Windows 体验包形态（轻量包 / 完整包）
- [ ] `[你]` 或 `[AI]` 推送本地合并提交 `4e0bdb3` 到 `origin/main`
- [ ] `[你]` 提供搜索引擎验证方式，或确认由你自行提交 sitemap
