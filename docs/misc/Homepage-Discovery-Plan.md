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

## 1. 目标与现状

### 1.1 目标

让正在寻找 **C++ 跨平台桌面 UI 框架** 的新用户，在以下三个入口发现 `nim_duilib` 并进入主页/仓库：

1. **GitHub 站内**：搜索、Topics、Awesome 列表、Trending、Release
2. **搜索引擎与 AI 搜索**：Google / Bing / 百度 / ChatGPT / Perplexity 等
3. **技术社区与内容平台**：掘金、知乎、CSDN、V2EX、Reddit、Hacker News、B 站等

### 1.2 当前基线（2026-12-25 通过 GitHub API 获取）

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

## 2. 分工总览

| 阶段 | 事项 | 负责人 | 产出/验收 |
| :--- | :--- | :--- | :--- |
| 阶段 0 | 完成合并提交并推送到 GitHub，确认 Pages 更新 | `[AI]`（需网络）或 `[你]` | `git push origin main` 成功，主页显示新版本 |
| 阶段 1 | GitHub 仓库设置（Website / Description / Topics / Social preview / Pin） | `[你]` | 仓库 About 区域完整，主页可从仓库直达 |
| 阶段 1 | 主页 SEO 基建（OG、Twitter、canonical、JSON-LD、robots、sitemap、`llms.txt`） | `[AI]` | ✅ 已完成（2026-12-25）：`index.html` 头部补齐 meta 与 JSON-LD，新增 `robots.txt`、`sitemap.xml`、`llms.txt` 与 `assets/og-cover.png`（1280×640） |
| 阶段 1 | `/en/` 独立英文页 + `hreflang` | `[AI]` | ✅ 已完成（2026-12-25）：`/en/index.html` 由 `tools/gen_en.py` 生成，`data-default-lang="en"` 固定英文首屏，语言按钮在 `/` 与 `/en/` 间跳转，双方 canonical + hreflang 互指 |
| 阶段 1 | README / README.en 首屏改造 | `[AI]` | 首屏有官网链接、GIF/截图、定位、快速开始、对比表 |
| 阶段 1 | 图片性能优化（WebP/AVIF、预加载） | `[AI]` | 截图体积明显下降，首屏加载更快 |
| 阶段 1 | 主页转化优化（下载体验按钮、对比区块） | `[AI]` 出代码，`[协作]` 提供下载包 | ✅ 下载入口已完成（2026-12-25：Hero 主按钮“下载体验包”→ Releases 最新版，Quick Start 副标题补充 Windows 体验包提示）；对比区块待办 |
| 阶段 1 | 搜索引擎提交（Google / Bing / 百度） | `[你]` | ⏭️ 已决定不做（2026-12-25：无相关账号）；`sitemap.xml` / `robots.txt` 已提供，依赖自然抓取 |
| 阶段 2 | Windows 免编译体验包 | `[协作]` | Releases 有可下载 zip，主页按钮可点击 |
| 阶段 2 | 演示视频 / GIF | `[协作]` | README 与主页 Hero 有动态演示 |
| 阶段 2 | 技术文章（中文 + 英文） | `[协作]` | 至少 2 篇文章发布并带官网/仓库链接 |
| 阶段 3 | Awesome 列表 PR | `[协作]` | 提交 PR 并被合并 |
| 阶段 3 | 包管理器收录（vcpkg / Conan / MSYS2 / Homebrew） | `[协作]` | 至少 1 个包索引可搜到 |
| 阶段 3 | 国内镜像与社区运营 | `[你]` | ⏭️ 国内镜像已决定不做（2026-12-25）；社群/公众号仍可选 |
| 持续 | 发布节奏、Discussions、good first issue、数据复盘 | `[协作]` | 每月一次复盘 |

---

## 3. 我可以直接完成的事项（`[AI]`）

以下事项不需要你提供账号或人工操作，我可以直接改代码/生成文件并验证。

### 3.1 P0：页面 SEO 与分享基础

1. **Open Graph / Twitter Card**
   - 在 `index.html` 的 `<head>` 增加：
     - `og:type`、`og:title`、`og:description`、`og:url`、`og:image`、`og:image:width/height`
     - `twitter:card=summary_large_image`、`twitter:title`、`twitter:description`、`twitter:image`
     - `canonical`
   - 生成 `assets/og-cover.png`（1200×630），使用现有截图 + 品牌标识 + 一句话定位。
   - 验收：用浏览器/抓取工具检查 meta 完整，分享预览图可访问。

2. **结构化数据与抓取文件**
   - 增加 JSON-LD：`SoftwareSourceCode` / `SoftwareApplication`，包含名称、描述、许可证、仓库地址、官网地址、编程语言。
   - 新增 `robots.txt`（允许抓取，声明 sitemap 地址）。
   - 新增 `sitemap.xml`（包含 `/`、`/en/`）。
   - 新增 `llms.txt`（面向 AI 搜索/助手的项目摘要、文档索引、核心卖点）。

3. **独立英文页面**
   - 新增 `/en/index.html`，默认 `data-lang="en"`，导航/切换按钮指向中文页。
   - 中英文页面互相加 `hreflang="zh-CN"` / `hreflang="en"` / `hreflang="x-default"`。
   - 验收：直接访问 `/en/` 显示英文；语言切换在两页间正常跳转；无重复内容惩罚风险（canonical 指向各自语言版本）。

4. **性能优化**
   - 将 `assets/screenshots/*.png` 批量转 WebP（保留原图或按需保留 PNG），首屏图加 `preload`，非首屏图保持 `loading="lazy"`。
   - 验收：`assets/` 体积明显下降；Lighthouse/Edge 检查首屏加载正常、无破图。

### 3.2 P0：README 与仓库文案

1. **README / README.en 首屏改造**
   - 顶部增加：官网徽章/链接、License、C++20、平台、示例数量等 badges。
   - 首屏加入演示截图/GIF 占位（待素材后替换）。
   - 增加“3 行看懂 nim_duilib”定位说明。
   - 增加“与 duilib / Qt / ImGui 的定位对比”简表（客观描述，不贬低竞品）。
   - 快速开始保留 4 条命令，并链接到主页与文档。
   - 验收：README 首屏在 GitHub 上直接可看到官网入口、定位与截图。

2. **仓库 About 文案建议**
   - 提供英文+中文双语 Description 文案（你复制到 GitHub 设置）。
   - 提供 Topics 建议清单（你勾选/粘贴）。

3. **Release Notes 模板与 CHANGELOG 摘要**
   - 提供中英文 Release Notes 模板，便于你每次发版时直接填。

### 3.3 P1：主页转化与内容

1. **主页增加“下载体验”入口**
   - Hero 增加按钮，链接到 `https://github.com/rhett-lee/nim_duilib/releases/latest`（或你指定的固定 tag）。
   - 说明“无需编译，下载解压即可运行示例”（待体验包上线后启用）。

2. **增加“为什么选择 nim_duilib / 方案对比”区块**
   - 承接 “C++ UI framework”、“duilib vs Qt”、“跨平台桌面 UI” 等搜索意图。
   - 内容保持客观：适用场景、能力差异、迁移成本。

3. **FAQ 扩展与关键词覆盖**
   - 补充“和 Qt / ImGui / Electron 有什么区别”“是否支持 WebAssembly”“是否支持高 DPI”“如何迁移旧 duilib 项目”等问答。
   - 为页面图片补全中英文 `alt` 文本。

4. **访问统计与隐私说明（可选）**
   - 评估当前 CounterAPI 统计脚本：是否需要在页面显示计数、是否需要加载失败兜底、是否补充隐私说明。
   - 如需，可改为自托管统计或去掉第三方脚本，避免影响加载与隐私合规。

### 3.4 P1：文章与外部提交材料（初稿）

1. **技术文章初稿（中文 1 篇 + 英文 1 篇）**
   - 建议选题：
     - 《从 duilib 到 nim_duilib：一个 C++ 桌面 UI 框架的现代化改造》
     - 《XML + Skia：如何用 C++ 写一个跨平台聊天客户端界面》
     - 《Windows 7 也能用 Chromium：CEF 156 / 109 的兼容方案》
     - 《让 AI 读懂你的 UI 框架：nim_duilib 的 AI 技能实践》
   - 每篇包含：痛点、方案、截图/GIF、关键代码、官网与仓库链接。

2. **Awesome 列表提交文案**
   - 整理可提交的列表与对应条目文案（`awesome-cpp`、`awesome-gui`、`awesome-windows`、`awesome-cross-platform`、`awesome-sdl` 等）。
   - 提供符合各列表格式的 PR 描述草稿。

3. **包管理器 recipe 初稿**
   - 可先起草 `vcpkg` port（`portfile.cmake` / `vcpkg.json`）与 Conan recipe 初稿；实际构建验证与 PR 提交需要 `[协作]`。

### 3.5 数据与验收

- 整理一份基线数据表（stars、forks、访问量、搜索收录、下载量）。
- 每次改动后检查：本地预览、页面无控制台错误、图片无破图、中英文/明暗主题/移动端布局正常。

---

## 4. 需要你来做的事项（`[你]`）

以下事项涉及账号权限、仓库设置或人工决策，需要你操作（或明确授权我代为操作）。

### 4.1 GitHub 仓库设置（优先级最高，几分钟可完成）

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

### 4.2 发布 Windows 体验包

1. 确认要发布的形态（需要你决策）：
   - **轻量包**：不含 CEF（体积小，启动快，覆盖控件/布局/主题/聊天/RichEdit 等大部分示例）
   - **完整包**：含 CEF 运行时（体积大，能体验 CEF/浏览器示例）
   - 建议：轻量包为主，完整包可选。
2. 本地构建并打包后，在 GitHub Releases 创建版本、上传 zip、填写 Release Notes。
3. 如果希望我来执行：需要你确认包内容，并提供可推送的 GitHub Token 或已登录的 `gh` CLI。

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

1. 向 `microsoft/vcpkg`、Conan Center、MSYS2、Homebrew tap 等提交 PR：
   - 需要你的 GitHub 账号、CI 交互与维护者沟通；
   - 我可以先产出 recipe 与 PR 描述初稿。
2. Awesome 列表 PR：需要你的账号提交（或授权我使用 Token 提交）。

### 4.7 推送与发布确认

- 当前本地 `main` 已包含新主页 + 合并提交 `4e0bdb3`，但之前推送因 GitHub 连接不稳定未完成。
- 需要你在网络稳定时执行：
  ```bash
  cd /e/develop/rhett-lee.github.io
  git push origin main
  ```
- 或确认网络恢复后由我重试推送。

---

## 5. 需要你授权后我可以做的事（`[协作]`）

| 事项 | 需要你提供 | 我可以完成的部分 |
| :--- | :--- | :--- |
| 修改 GitHub 仓库 About（Website/Description/Topics/Social preview） | GitHub Token（repo 权限）或 `gh` CLI 已登录 | 直接调用 API 设置并验证 |
| 创建 Release 并上传体验包 | Token + 确认包形态 | 构建/整理 zip、创建 Release、上传资产 |
| 提交 Awesome 列表 / 包管理器 PR | Token 或你确认 PR 文案 | 生成改动、提交 PR、跟进 CI 报错 |
| 发布技术文章 | 各平台登录态（或你手动发布） | 完成初稿、配图、排版、链接检查 |
| 录制演示视频 | 你本机录屏或授权桌面操作 | 提供分镜脚本、录制步骤、字幕文案 |
| 搜索引擎验证 | 平台账号 + 验证码 | 添加验证文件/meta，检查 sitemap |
| ~~配置国内镜像/自定义域名~~ | — | 已决定不做（2026-12-25） | — |

> 安全提示：Token 请使用最小权限（Fine-grained PAT，仅限目标仓库）并设置有效期；不需要把密码或长期 Token 写入仓库。

---

## 6. 建议执行顺序

### 阶段 0：恢复发布（当前）

- [ ] `[你]` 或 `[AI]`（网络恢复后）推送 `main`：`git push origin main`
- [ ] 确认 GitHub Pages 构建成功，访问 <https://rhett-lee.github.io/> 看到新主页
- [ ] 确认访问统计脚本正常加载（CounterAPI）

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
- [ ] `[协作]` 发布第一篇中文技术文章

### 阶段 3：站外分发与持续运营

- [ ] `[协作]` 发布英文文章（Reddit / Hacker News / Lobsters / dev.to）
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
