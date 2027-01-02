# nim_duilib - TRAE 使用指南

本文面向使用 **TRAE** 开发 nim_duilib 的场景，说明环境准备、专用 Skill 的用法、日常开发流程
与验证手段。内容以仓库源码为准；与 `CLAUDE.md`（Claude Code 用）和 `WORKBUDDY.md`（WorkBuddy 用）
信息同源，三份需保持一致。

## 1. 三分钟速览

| 事项 | 位置 / 命令 |
|------|-------------|
| 首次拉取源码后的依赖库预编译 | `python3 build/build.py deps` |
| TRAE 专用 Skill | `.trae\skills\nim-duilib\`（项目级） |
| CEF 版本升级 / 升级后自检 | `.trae\skills\nim-duilib-cef-upgrade\`（SKILL.md + `scripts/cef_bridge_probe.py`） |
| 新建窗口骨架 | Skill 的 `assets/templates/`：CMakeLists.txt + MyForm.h + MyForm.cpp + my_form.xml |
| 改文档后自检 | `python3 .trae/skills/nim-duilib/scripts/verify_docs.py --repo .` |
| 只验证 C++ 语法（不链接） | `cl.exe /Zs ...`（见第 6 节） |

---

## 2. 环境准备：首次获取源码后必须做一次 lib 预编译

新克隆的仓库里**没有**编译好的依赖库（Skia、zlib、libpng、cximage、libwebp 等），直接开工程会报
找不到库。**只需要在第一次（以及升级 Skia / 切换架构时）做一次**。

### 2.1 统一入口（`python3 build/build.py`）

```bash
python3 build/build.py                 # Release：准备依赖 + 编译库与示例
python3 build/build.py --config Debug  # Debug
python3 build/build.py deps            # 只准备 Skia/SDL3/CEF
python3 build/build.py doctor          # 环境自检
```

- 前置软件：`git`、Python 3.8+、CMake 3.25+、Ninja；Windows 另需 Visual Studio 2022+
  （Skia 使用 VS 自带 clang/ninja），Linux/macOS/FreeBSD 使用系统 LLVM。
- 编译器版本：主工程 gcc 10+ / clang 12+，编译 Skia 需 clang 12+ 或 gcc 11+；中科方德、
  统信 UOS 自带的编译器（以及方德自带的 CMake 3.18.4）不满足要求，需自行安装新版
  编译器与 CMake 3.25+。各平台完整环境安装命令与 `doctor` 检查范围见 [build/docs/environment.md](build/docs/environment.md)。
- `deps` 按 `cmake/third_party_versions.json` 锁定版本，自动下载/编译 Skia 与 CEF
  运行时；SDL3 在 Windows 默认关闭（`--sdl` 启用），其他平台自动构建。
- 构建目录为 `out/<arch>/<Config>`；库在 `lib/<arch>/<Config>`，示例在 `bin/`。
- 运行库默认 `/MT`；`--md` 切换 `/MD`。Windows 旧脚本入口已废弃。

### 2.2 Visual Studio 解决方案

先运行 `python3 build/build.py deps`，再打开 `build/examples.sln`（或 `duilib.sln`）。
解决方案使用 `build/build_temp` 与 `build/.vs`，与新入口的 `out/` 互不影响。

### 2.3 产物与目录

| 产物 | 路径 |
|------|------|
| lib 文件 | `<仓库根>/lib`（`lib/x64`、`lib/Release` 等） |
| bin / 资源 | `<仓库根>/bin`，资源在 `bin/resources/` |
| 编译临时目录（可清理） | `<仓库根>/build/build_temp`、`build/.vs` |
| Skia 源码与产物 | `<仓库根>/../skia`（**在仓库外**，与 nim_duilib 同级） |

> Skia 在仓库外且体积巨大，因此**全量链接构建通常不在日常开发中做**，
> 日常用第 6 节的 `/Zs` 语法检查或单示例 cmake 构建来替代。

---

## 3. TRAE 专用 Skill：`nim-duilib`

### 3.1 部署位置

| 级别 | 路径 | 生效范围 |
|------|------|----------|
| 项目级 | `<仓库根>\.trae\skills\nim-duilib\` | 仅本仓库 |
| 项目级（CEF 升级） | `<仓库根>\.trae\skills\nim-duilib-cef-upgrade\` | 仅本仓库，见 3.6 节 |

TRAE 项目级 Skill 不需要用户级副本，无需像 WorkBuddy 那样在项目级与用户级之间双向同步。
若需跨项目复用，可将 Skill 复制到用户级全局目录 `~/.trae-cn/skills/<skill 名>/`（CN 版）
或 `~/.trae/skills/<skill 名>/`（国际版），但项目级是首选——它随仓库走，团队成员拉取即生效。

### 3.2 目录结构

```
.trae/skills/nim-duilib/
├── SKILL.md                  # 入口：路由表 + 六条必守约束 + 权威源对照表
├── references/               # 按需加载，不要一次全读
│   ├── create-window.md      # 新建窗口（四件套 + 主线程）
│   ├── xml-layout.md         # XML 布局、容器选择、尺寸写法
│   ├── add-control.md        # 控件属性、动态增删数据
│   ├── event-handler.md      # 事件绑定（XML 内联 / C++ Attach）
│   ├── theme.md              # 主题、语义色、字体、global.xml Class
│   ├── resource-pack.md      # 资源打包：目录 / ZIP / 嵌入 EXE
│   ├── api-reference.md      # 约 600 行完整速查表（确实要查表时才读）
│   └── pitfalls.md           # 15 个已知坑及是否仍存在
├── assets/templates/         # 已核对可用的骨架：CMakeLists.txt / MyForm.h / MyForm.cpp / my_form.xml
└── scripts/verify_docs.py    # 文档与源码漂移校验
```

### 3.3 frontmatter 格式

TRAE 的 `SKILL.md` 头部使用 YAML frontmatter，与 WorkBuddy 略有不同：

```yaml
---
name: nim-duilib
description: nim_duilib C++ desktop UI framework guide. Use when creating windows, XML layouts, adding controls, binding events, theming, or packaging resources. Also for diagnosing render or style issues.
---
```

**TRAE frontmatter 规则**：
- `name` 必须与目录名一致（`nim-duilib`），kebab-case，2–64 字符。
- `description` 是路由器唯一看到的触发文本，一行纯 YAML 标量，**不引号**。
- `description` 中**不能出现 `: `（冒号+空格）**——会强制引号化；用 em dash 或 "including" 替代。
- `description` 中**不能出现 `<` 或 `>`**。
- 目标 < 200 字符；不需要 `agent_created` 等 WorkBuddy 专有字段。

### 3.4 触发与加载

TRAE 按语义自动触发：提到建窗口/改 XML/加控件/绑事件/主题配色/打包发布/窗口空白/样式失效等
即会加载 `SKILL.md`，再按任务类型**只读**对应的 `references/*.md`。
`api-reference.md` 最大，只在需要查表时才载入。

### 3.5 文档自检脚本

改完 Skill 文档或生成的新文档后跑一次，比对其中出现的 `DUI_CTR_*`、`kEvent*`、类名、字体 ID、
颜色名是否与源码一致：

```bash
python3 .trae/skills/nim-duilib/scripts/verify_docs.py --repo <仓库根>
python3 .trae/skills/nim-duilib/scripts/verify_docs.py --repo <仓库根> --extra <自己生成的文档.md>
```

脚本用 `Path(__file__).parent.parent` 自动定位 Skill 根目录，从任意位置调用均可。
确实需要引用源码中不存在的名字时（例如讲解"已废弃的旧名"），登记到脚本旁的豁免名单
`scripts/verify_allowlist.txt`，每行格式为 `<glob> :: 名字1 名字2 ...`，`glob` 留空表示对所有文件生效。

**不要把豁免写成文档里的 HTML 注释** —— 注释会破坏 markdown 正文结构。

### 3.6 第二个项目级 Skill：`nim-duilib-cef-upgrade`

CEF（libcef）依赖升级的专用手册，把 142 → 156 的实战步骤与坑固化下来，与 WorkBuddy 端同名
Skill 内容同源：

```
.trae/skills/nim-duilib-cef-upgrade/
├── SKILL.md                    # 架构地图、升级步骤、5 处本地补丁、验证清单、坑表、新版本预检
└── scripts/cef_bridge_probe.py # JS 桥端到端探针（DevTools 协议，无第三方依赖）
```

- **触发**：升级 CEF/libcef 版本、`deps` 运行时版本错配、wrapper 编译或链接失败、
  `CefRegisterExtension` 等 API 被移除。
- **同步**：`.trae/` 与 `.workbuddy/` 两份保持同源
  （`cp -r .trae/skills/nim-duilib-cef-upgrade/. .workbuddy/skills/nim-duilib-cef-upgrade/`）；
  Claude 端是扁平源 `.claude/skills/nim-duilib-cef-upgrade.md`，改完需重跑 `.claude/register.*` 部署。
- **验证**：升级后按 `SKILL.md` 第 9 节跑 `deps`、Release/Debug 构建、`build.py test`、`doctor`、
  `git diff --check`；JS 桥用探针 `inspect → invoke → 关闭模态框 → read` 实测，
  期望 `NimCefWebInstance` 为 `object`、`__nimCefNativeCall` 为 `function`，
  `read` 输出 `[false,{"message":"Success."}]`。

---

## 4. 日常开发流程

### 4.1 新建窗口：四件套 + 主线程

1. 从 `assets/templates/` 复制 `CMakeLists.txt`、`MyForm.h`、`MyForm.cpp`、`my_form.xml`；
   XML 放到 `bin/resources/themes/default/<skin_folder>/<skin_file>.xml`。
2. 批量替换：`MyForm` → 窗体类名，`my_skin` → 皮肤目录，`my_form.xml` → 布局文件名；
   `CMakeLists.txt` 里的 `project(<name>)` 改成工程目录名。
3. 补主线程与入口（`MainThread` 继承 `ui::FrameworkThread`，`TestApplication` + `main_windows.cpp`，
   可参考 `examples/hello_button/`）。
4. 把新示例加入构建：在 `cmake/duilib_root_options.cmake` 的示例列表中登记名称；
   `examples.sln` 需**手工**添加工程。

`CMakeLists.txt` **无需**再给 `DUILIB_SKIA_LIB_SUBPATH` 设默认值：该默认值已由
`duilib_common.cmake` 内部计算（Windows 为 `llvm.<CPU_ARCH>.<DUILIB_BUILD_TYPE>`，其他平台为空、
走 `${编译器}.${架构}.${构建类型}` 自动拼接），模板照抄即可。需要覆盖时用
`-DDUILIB_SKIA_LIB_SUBPATH=...` 传入（外部值优先）。

### 4.2 关键代码模式

```cpp
// 资源初始化：自动处理平台差异（macOS Bundle 定位 Resources/duilib/resources/），不要手工拼 "\\resources\\"
ui::FilePath resourcePath = ui::GlobalManager::GetResourceRootPath();
ui::GlobalManager::Instance().Startup(ui::LocalFilesResParam(resourcePath));

// 创建窗口（框架负责析构，用 new，不要 delete）
MainForm* window = new MainForm();
window->CreateWnd(nullptr, ui::WindowCreateParam(_T("WindowTitle"), true));
window->PostQuitMsgWhenClosed(true);
window->ShowWindow(ui::kSW_SHOW_NORMAL);

// 查找控件 + 绑定事件
ui::Button* btn = dynamic_cast<ui::Button*>(FindControl(_T("btn_name")));
btn->AttachClick([this](const ui::EventArgs& args) { return true; });
```

---

## 5. 六条必守约束

违反这些不会报错，只会静默出问题，排查成本极高。

1. **`class` 属性写在所有属性最前面**（写在后面整个 class 的样式被忽略；Debug 版会触发断言，常表现为 0xC0000005 崩溃，动态拼接的 XML 同样适用）。
2. **标题栏与按钮用新名**：容器 `window_title_bar`；按钮 `btn_window_min` / `btn_window_max` /
   `btn_window_restore` / `btn_window_close` / `btn_window_fullscreen`。旧名（`minbtn`、`closebtn` …）
   只是 fallback，新代码不要用（依据 `duilib/duilib_defs.h:145-152`）。
3. **颜色写语义色名，不写死色值**。真实色值在
   `bin/resources/themes/color_light/global.xml` 与 `color_dark/global.xml` 的 `<ThemeColor>`；
   `themes/default/global.xml` 只剩旧名→新名的 `<Alias>`。写死色值会让深色主题失效。
   **打包时必须带上 `themes/color_light/` 与 `themes/color_dark/`，否则整屏无色。**
4. **取事件发送者用 `args.GetSender()`**，不是 `args.pSender`（后者是 private，编译不过）；
   返回 `nullptr` 表示控件已销毁，应提前返回。
5. **`FrameworkThread::OnInit()` 返回 `bool`**（不是 void），末尾 `return true;`。
6. **资源初始化用 `ui::GlobalManager::GetResourceRootPath()`**（默认参数适配 macOS Bundle），不要手工拼路径分隔符。

其他编码规范：字符串用 `DString` + `_T("...")`；`FindControl` 后 `dynamic_cast`；
事件回调返回 `true` 表示已处理；XML 属性值内嵌引号用单引号 `'` 或花括号 `{}`。

---

## 6. 构建与验证

### 6.1 只编译不链接（推荐日常验证）

完整构建需要 duilib 库与 Skia。只想验证 API 用法时，用 MSVC 语法检查模式 `/Zs`
（不生成 obj、不链接，但做完整语义分析与模板实例化）：

```bash
export MSYS_NO_PATHCONV=1        # Git Bash 必加，否则 /I 被当成源文件（D9024）
VC="C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Tools/MSVC/<版本>"
SDK="C:/Program Files (x86)/Windows Kits/10/Include/<SDK版本>"
"$VC/bin/Hostx64/x64/cl.exe" -nologo -std:c++20 -utf-8 -EHsc -Zs -W3 \
    -DWIN32 -D_WINDOWS -DUNICODE -D_UNICODE \
    -I<仓库根> -I. -I"$VC/include" \
    -I"$SDK/um" -I"$SDK/shared" -I"$SDK/ucrt" -I"$SDK/winrt" \
    YourForm.cpp
```

`-utf-8` 不能省（源含中文注释否则 C4819）。退出码 0 即通过，`UiBind` 这类模板错误在这一步就会暴露。

### 6.2 单示例 cmake 构建

以 `examples/hello_button` 为例：

```bash
cmake -S examples/hello_button -B build/build_temp/hello_button -G "Visual Studio 17 2022" -A x64
cmake --build build/build_temp/hello_button --config Release
```

`-A Win32` 时 Skia 子目录自动取 `llvm.x86.release`；也可用 `-DDUILIB_SKIA_LIB_SUBPATH=...` 覆盖。
生成器名按本机安装的 VS 版本（VS 2022 为 `Visual Studio 17 2022`，VS 2026 为
`Visual Studio 18 2026`）。

### 6.3 Visual Studio

打开 `build\examples.sln`（含库 + 示例）或 `build\duilib.sln`（仅库），选 Debug|x64 / Release|x64。
不需要 CEF 时用 `*_no_cef.sln`。

---

## 7. 路径与文档索引

**常用路径**

| 用途 | 路径 |
|------|------|
| 主题资源根 | `bin/resources/themes/default/` |
| 全局样式 / Class / 字体 ID | `bin/resources/themes/default/global.xml` |
| 语义色真实取值 | `bin/resources/themes/color_light\|color_dark/global.xml` |
| 窗口 XML | `bin/resources/themes/default/<skin_folder>/<skin_file>.xml` |
| 公共图片 | `bin/resources/themes/default/public/` |
| 字体文件 | `bin/resources/fonts/` |
| 语言文件 | `bin/resources/lang/`（**不在** `themes/default/lang/`） |
| 示例源码 | `examples/<示例名>/`（注意大小写，如 `examples/RichEdit`） |

**仓库文档**：`docs/Summary.md`（索引）、`Getting-Started.md`（入门）、`Control.md`、`Box.md`、
`Global.md`、`Window.md`、`Theme.md`、`ThemeColor.md`、`Events.md`、`XmlEvents.md`、`XmlNode.md`、
`Examples.md`、`build/docs/build-reference.md`（构建参考手册）、`docs/CEF.md`（CEF 模块）。

**权威源（写不确定的名字前先查这里）**

| 要确认 | 权威源 |
|--------|--------|
| XML 节点名 | `duilib/duilib_defs.h` 的 `DUI_CTR_*` |
| 控件属性名 | 该控件 `.h/.cpp` 里 `strName == _T("...")` 分支（`Progress.cpp` 用的是 `srName`） |
| 事件枚举名 | `duilib/duilib_defs.h` 的 `enum EventType` |
| XML 内联事件 type 字符串 | `duilib/Core/EventArgs.cpp` 的 `InitEventStringMap` |
| C++ 类声明 | `grep -rn "class DUILIB_API <Name>" duilib/` |

---

## 8. 与 CLAUDE.md / WORKBUDDY.md 的关系

| 目录 | 使用者 | 形态 |
|------|--------|------|
| `CLAUDE.md` + `.claude/docs` + `.claude/skills/*.md`（含 `nim-duilib-cef-upgrade.md`） | Claude Code | 扁平 md，靠注册脚本部署 |
| `WORKBUDDY.md` + `.workbuddy/skills/nim-duilib/`、`nim-duilib-cef-upgrade/` | WorkBuddy | `SKILL.md` + `references/`，语义触发、三级加载 |
| `TRAE.md`（本文）+ `.trae/skills/nim-duilib/`、`nim-duilib-cef-upgrade/` | TRAE | `SKILL.md` + `references/`，语义触发、frontmatter 路由 |

三份描述的是同一套框架事实，**修一份就要同步另外两份**，否则会重新出现文档与代码不一致
（本项目历史上出现过 26 处）。`C++20`、`WindowImplBase` 位于 `duilib/Utils/WinImplBase.h`、
`OnInit()` 返回 `bool`、`pSender` 为 private 等都属于易错点，改动时重点复核。

三份 Skill 的 `references/` 与 `assets/templates/` 内容同源，仅 `SKILL.md` 的 frontmatter
因平台规则不同而各异：WorkBuddy 允许 `agent_created` 与含 `<>` 的长描述，TRAE 则禁止 `<>` 与
`: `（冒号空格）且 description 需 < 200 字符。
