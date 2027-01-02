# nim_duilib 待处理事项与已知问题汇总

> 快照日期：2026-12-08
> 检索范围：`docs/` 下全部 Markdown（含 `docs/misc/`、`docs/misc/specs/`）以及根目录 README。
> 收录口径：只收录文档中**明确记录且仍有效**的待办、未修复问题、已知限制；发布检查清单、冒烟测试清单属于执行流程，未计入；已决策"不做"的项单独列在第五章，避免与真实待办混淆。
> 维护规则：事项完成后，请同步更新来源文档，并从本文档移除；本文档只做汇总，具体方案以来源文档为准。

---

## 一、待实现 / 计划中的功能

### 1.1 P3 架构（已明确不做，2026-12-08 决策）

以下两项已明确不做，后续不再跟进：

| 项 | 内容 | 来源 |
| :--- | :--- | :--- |
| F-1 | ~~ListCtrl DataTemplate 机制：列的显示形态目前由硬编码布尔位决定，新增形态需改 4 个文件，属架构级缺口（同时影响 TreeView 节点模板、Sparkline 内嵌等下游能力）~~ | [Development-Plan.md](Development-Plan.md)（F-1 节） |
| F-4 | ~~RichEdit 跨平台能力对齐：同一份 XML 在 Windows 有富文本，Linux/macOS 退化为纯文本；RichEdit2 缺表格、项目符号/编号列表、缩进、行距段距、对齐、上下标、字符样式、HTML/Markdown 导入导出；RichEdit_Windows 有 6 处"不支持文件拖放"~~ | [Development-Plan.md](Development-Plan.md)（F-4 节） |

### 1.2 P3 工程化（H-1、H-2、H-3、H-4、H-7 已完成；H-5、H-6、H-8、H-9、H-10 明确不做）

| 编号 | 事项 |
| :--- | :--- |
| H-1 | ~~`.clang-format` / `.clang-tidy` 落地（命名双轨制、属性别名无人拦截）~~ —— ✅ 已完成（2026-12-08）：新增 `.clang-format`、`.clang-tidy`、`build/check_attr_aliases.py`，CMake 提供 `DUILIB_ENABLE_CLANG_TIDY` 开关；存量代码按修改逐步整改 |
| H-2 | ~~图片解压炸弹防护（PNG/JPEG/APNG/WEBP/GIF/SVG/ICO 均无尺寸上限校验）~~ —— ✅ 已完成（2026-12-09）：新增 `ImageLoadLimits` 与 `GlobalManager` 配置接口，PNG/JPEG/GIF/WEBP/ICO/SVG/通用解码器均已接入前置校验，文件大小在解码工厂统一检查，新增 `tests/test_image_load_limit.cpp` 单元测试；详见 [Image解压炸弹防护方案.md](Image解压炸弹防护方案.md) |
| H-3 | ~~`docs/misc` 过时文档归档~~ —— ✅ 已完成（2026-12-08）：删除 1 份（GTK/Cairo 技术栈），为 `ListCtrl修改.md`、`ListCtrl修改2.md`、`nim_duilib 代码深度分析.md` 添加"过时文档"标注 |
| H-4 | ~~`.trae/` 与 `.workbuddy/` 两套 AI Skill 目录收敛（9 份中 5 份已分叉）~~ —— ✅ 已完成（2026-12-08）：以 `.trae/skills` 为唯一源，`.workbuddy` 全量镜像、`.claude` 技能重新生成，`verify_allowlist.txt` 已合并 |
| H-5 | ~~公共 PCH（600+ TU 全量重解析，Windows MSVC 编译时间偏长）~~ —— ❌ 明确不做（2026-12-08） |
| H-6 | ~~`ListCtrl-Performance.md` 行号漂移，改为函数名 + grep 锚点~~ —— ❌ 明确不做（2026-12-08） |
| H-7 | ~~`README.en.md` 有双语同步标记，中文版无对应标记~~ —— ✅ 已完成（2026-12-08 核实：中文版已有同步标记，日期均为 2026-12-06） |
| H-8 | ~~异常处理规范（19 处 throw 穿透 try；16 个 catch 中 14 个为 `catch(...)` 且无日志）~~ —— ❌ 明确不做（2026-12-08） |
| H-9 | ~~`LangManager` 多语言共存（当前只能激活一种语言，无语言列表、fallback、复数形式）~~ —— ❌ 明确不做（2026-12-08） |
| H-10 | ~~性能测试体系（无 Google Benchmark、无性能回归阈值）~~ —— ❌ 明确不做（2026-12-08） |

来源：[Development-Plan.md](Development-Plan.md)（H 组与"未完成项速览"）。

### 1.3 应用层 / 长期项

- 可视化布局 / 主题编辑器：未启动，远期战略项 —— [Control-Roadmap.md](Control-Roadmap.md)（第 24 项）。
- ~~平台适配矩阵文档与 HotKey、macOS、FreeBSD 实测已完成（2026-12-08，不再跟进）~~ —— [Control-Roadmap.md](Control-Roadmap.md)（第 26 项）。

### 1.4 专项 / 规格文档验收项（已完成验收，2026-12-08）

以下验收项均已完成，无需继续跟进：

- ~~AddressBar：T9（可选，补充 XML 属性表）、T11（人工回归：焦点/Esc/Tab/大小写候选/主题/语言/DPI/拖放）~~ —— [specs/AddressBar-review/tasks.md](specs/AddressBar-review/tasks.md)。
- ~~Carousel（B7）：T10.2 运行时截图核对（交互与主题映射的人工视觉核对）~~ —— [specs/B7-Carousel/tasks.md](specs/B7-Carousel/tasks.md)。
- ~~Breadcrumb（D-11.1）：T8.2 按 checklist 完成手工测试~~ —— [specs/D-11.1-Breadcrumb/tasks.md](specs/D-11.1-Breadcrumb/tasks.md)。

---

## 二、已知缺陷 / 未修复问题

### 2.1 Linux / X11 历史遗留（已处理，2026-12-08 确认不再复现）

以下 3 条为历史记录，**目前已确认不再复现，无需继续跟进**：

1. ~~自定义（半透明 + 阴影）标题栏：双击标题栏无法最大化 / 还原（Windows 正常）；~~
2. ~~调整窗口大小时黑屏（消息过多、绘制不及时，多数发行版存在）；~~
3. ~~窗口最大化还原后位置不正确（原因待定位）。~~

来源：[跨平台开发相关事项.md](跨平台开发相关事项.md)（"已知问题"一节，该节记录已过时，后续按本文档结论处理）。

### 2.2 特定发行版 / 桌面环境问题（已处理，2026-12-08 确认）

以下问题均已处理，无需继续跟进：

| 环境 | 问题 |
| :--- | :--- |
| DDE（Deepin X11）、OpenSUSE KDE（X11） | ~~不支持透明窗口，窗口阴影显示为黑色，实际只能使用系统标题栏~~ |
| 中科方德 X11 | ~~有偶发崩溃，与窗口有关（如 `move_control`）~~ |
| 开放麒麟 Wayland（实际走 X11） | ~~子窗口弹出时父窗口失焦，影响 Combo、鼠标拖动控件等~~ |
| UOS X11 | ~~属性页控件中"选择文件/目录"的系统框无法弹出~~ |
| Debian / Fedora Wayland | ~~ListCtrl 系统标题栏只有关闭按钮，无最小化/最大化按钮~~ |

来源：[跨平台开发相关事项.md](跨平台开发相关事项.md)（Linux 平台适配与测试表，表中备注为历史测试记录）。

### 2.3 框架健壮性

- A2：缺统一的重入守卫约定（已评估，**暂不引入**，作为记录项保留）；A1 / A3 已完成 —— [Project-Audit.md](Project-Audit.md)（1.2 / 1.4 节）。

### 2.4 其他记录在案的问题

- SDL 版 `FileDialog` 多选返回值存在上游 Bug —— [Project-Audit.md](Project-Audit.md)（3.1 节）。
- GL 基准测试文档中注释与实现不一致（帧数 150 vs 200、"对称第二组"未实现），低优先级 —— [GL渲染后端性能评测与优化报告.md](GL渲染后端性能评测与优化报告.md)。

---

## 三、已知限制 / 不支持的能力

| 类别 | 限制 | 来源 |
| :--- | :--- | :--- |
| 渲染后端 | 非 Windows 无 OpenGL/GPU 渲染后端（"暂不支持，待调研"），只能 CPU 光栅 | [Project-Audit.md](Project-Audit.md)（3.2 节）、[跨平台开发相关事项.md](跨平台开发相关事项.md) |
| 系统能力 | 单实例、点击穿透、不规则窗口 / 圆角裁剪、DllManager、DiskUtils 仅 Windows 实现 | [Project-Audit.md](Project-Audit.md)（3.2 节） |
| 平台能力 | 控件级拖拽源（`RichEditDragSource`）在非 Windows 不支持（2026-12-08 明确，后续不再跟进） | [Project-Audit.md](Project-Audit.md)（3.2 / 3.5 节） |
| DPI | 文档标注"非 Windows 平台暂不支持缩放感知"（与 Wayland DPI 已完成存在出入，需核实更新） | [跨平台开发相关事项.md](跨平台开发相关事项.md) |
| 实测覆盖 | ~~macOS / FreeBSD 无实测记录~~：实测已完成（2026-12-08） | [Project-Audit.md](Project-Audit.md)（3.4 节） |
| 控件 | CheckBox 的 `selected_*` 暂不支持非激活态版本 | [窗口激活与非激活状态支持方案.md](窗口激活与非激活状态支持方案.md) |
| 窗口属性 | 部分属性不支持动态切换，见"环境限制与未覆盖项""动态切换的限制" | [Window属性解析与Resolve规则.md](Window属性解析与Resolve规则.md) |

---

## 四、待核实 / 文档过期项

1. ~~Project-Audit 称"非 Windows 无任何 Web 内容方案（CEF/WebView2）"~~ —— 已于 2026-12-08 回写：Windows 支持 CEF 与 WebView2 两种方案，Linux / macOS 支持 CEF，FreeBSD 无方案（CEF 不支持 FreeBSD，后续不再跟进）—— [Project-Audit.md](Project-Audit.md)（3.2 节）。
2. ~~CMake 改进计划中 CM-3 / CM-15 的 macOS 实机验证待补~~ —— 已完成实机验证（2026-12-08）—— [CMake-Improvement-Plan.md](CMake-Improvement-Plan.md)。
3. ~~控件级拖拽源在非 Windows 的实现状态仍待核实~~ —— 已明确：非 Windows 不支持，后续不再跟进（2026-12-08）。
4. ~~`docs/misc` 下多份过时文档需归档或加过时标注（对应 H-3）~~ —— 已完成（2026-12-08）：删除 1 份，其余 3 份已在文首添加过时标注。

---

## 五、已明确"不做"（决策关闭，避免误当待办）

- 能力类：无障碍（F-2 / Roadmap 第 18 项）、RTL 布局（F-3）、应用内更新（C7）、文件关联 / URL Scheme / 深链（C8）、开机自启 + 托盘菜单 API、安装器 / 签名 / 公证剩余项（C9）。
- 工程类：CI 构建（C1）、单元 / 回归测试（C2）。
- 控件类：FontDialog / PrintDialog / PrintPreview（B6）、富内容 Tooltip 改造（B8，改由 Popover 覆盖）、打印 / 导出通道（B10）。
- ListCtrl 专项：多级表头、单元格合并、内嵌树、行分组折叠、行 / 表头筛选、汇总行 / 页脚行、自定义单元格渲染器、行拖拽换序（L3 / L4 / A2 的 C4~C7）。
- Development-Plan 中已关闭项：A-3、B-1（含 B-1.1 ~ B-1.3）、B-2、B-4、C-4、D-2、D-4、D-8、E-6①、E-8、E-9、E-11②④、F-1、F-2.1 ~ F-2.3、F-3、F-4。

来源：[Development-Plan.md](Development-Plan.md)（"未完成项速览"）、[Project-Audit.md](Project-Audit.md)（第五章）、[Control-Roadmap.md](Control-Roadmap.md)（第三章）、[ListCtrl-Roadmap.md](ListCtrl-Roadmap.md)（第二、四章）。

---

## 六、小结

- 需要推进：无工程化事项（H-1、H-2、H-3、H-4、H-7 已完成） + 1 项远期编辑器；F-1、F-4 以及 H-5、H-6、H-8、H-9、H-10 已明确不做（2026-12-08）。
- 未修复缺陷：Linux/X11 的 3 条历史遗留问题与各发行版环境问题均已确认处理完毕，不再复现；剩余为 SDL 文件对话框上游 Bug 等待核实。
- 已清空：控件规划 1–18 项、ListCtrl 专项、打包跟进项（P3-1 ~ P3-6）均已在来源文档标记完成。
- 待补验证：若干文档过期描述需要回写；macOS / FreeBSD / HotKey 实测已于 2026-12-08 完成；控件级拖拽源在非 Windows 不支持（2026-12-08 明确）。
