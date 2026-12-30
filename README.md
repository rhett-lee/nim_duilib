简体中文 | [English](README.en.md)

> 英文版 `README.en.md` 同步于 2026-12-25。

# nim_duilib

[![Stars](https://img.shields.io/github/stars/rhett-lee/nim_duilib?style=flat-square&color=blue)](https://github.com/rhett-lee/nim_duilib/stargazers)
[![Forks](https://img.shields.io/github/forks/rhett-lee/nim_duilib?style=flat-square&color=blue)](https://github.com/rhett-lee/nim_duilib/network/members)
[![License](https://img.shields.io/badge/license-MIT-green?style=flat-square)](LICENSE)
[![CI](https://github.com/rhett-lee/nim_duilib/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/rhett-lee/nim_duilib/actions/workflows/ci.yml)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square)](https://isocpp.org/)
[![Platforms](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS%20%7C%20FreeBSD-lightgrey?style=flat-square)](#平台验证状态)
[![Website](https://img.shields.io/badge/website-rhett--lee.github.io-3898EC?style=flat-square)](https://rhett-lee.github.io/)
[![Releases](https://img.shields.io/badge/download-releases-success?style=flat-square)](https://github.com/rhett-lee/nim_duilib/releases)
[![Discussions](https://img.shields.io/badge/discussions-join-blueviolet?style=flat-square)](https://github.com/rhett-lee/nim_duilib/discussions)

**快速入口**：[下载体验包](https://github.com/rhett-lee/nim_duilib/releases) ｜ [5 分钟快速开始](#快速开始) ｜ [官网](https://rhett-lee.github.io/) ｜ [文档导航](docs/README.md) ｜ [文档索引](docs/Summary.md) ｜ [Discussions](https://github.com/rhett-lee/nim_duilib/discussions) ｜ [Issues](https://github.com/rhett-lee/nim_duilib/issues)

[nim_duilib](https://github.com/rhett-lee/nim_duilib) 是基于 **C++20** 的跨平台桌面 UI 库，源于经典 duilib（经 NIM_Duilib_Framework 演进）：用 XML 描述界面结构与样式，用 C++ 编写业务逻辑，渲染由 Skia 完成。
同一套界面代码可以构建到 Windows、Linux、macOS 与 FreeBSD，适合既需要原生窗口能力（托盘、网页控件、系统通知、DPI 感知）、又不想为每个平台重写一套界面的桌面客户端。

- 语言标准：常规开发使用 `main`（默认分支，C++20）；`develop` 为 C++20 开发分支，`develop-cpp17` 为 C++17（仅用于 Windows VS2017/VS2019）
- 支持平台：Windows 7/10/11（x86/x64/arm64；Windows 7 使用 CEF 109）、Linux x64、macOS x64/arm64、FreeBSD x64
- 版本信息：版本号见 [duilib/duilib_version.h](duilib/duilib_version.h)，发布包见 [GitHub Releases](https://github.com/rhett-lee/nim_duilib/releases)，变更记录见 [CHANGELOG.md](CHANGELOG.md)
- 许可证：[MIT](LICENSE)

## 30 秒了解

| 维度 | 说明 |
| :--- | :--- |
| 这是什么 | 桌面客户端的 C++ **界面层**：窗口、布局、控件、渲染、资源与事件；网络、存储与业务逻辑仍由你自己的代码或第三方库负责 |
| 适合谁 | 需要深度定制界面、同时覆盖 Windows/Linux/macOS 的桌面应用；从 duilib / NIM_Duilib_Framework 迁移的项目；需要网页控件、托盘、系统通知等原生能力的客户端 |
| 不适合谁 | 想完全避开 C++ 工具链的项目；只需要命令行工具的场景；必须使用可视化拖拽设计器的团队（仓库不提供设计器） |
| 最快体验 | 从 [Releases](https://github.com/rhett-lee/nim_duilib/releases) 下载 Windows 体验包直接运行示例；或按[快速开始](#快速开始)从源码构建（首次需编译 Skia，建议 10 GB 磁盘 + 8 GB 内存） |
| 技术特点 | Skia 无窗口渲染 + XML 布局、50+ 新增控件/容器、四平台一套代码、CEF/WebView2、DPI 感知与多语言主题 |
| AI 辅助 | 内置 Claude / WorkBuddy / TRAE 三套同源技能，可让 AI 直接生成窗口、XML 布局与事件代码，见 [AI 辅助开发](#ai-辅助开发) |

## 界面预览

界面中的字体、配色与图片都来自 `bin/resources` 下的 XML 皮肤资源，替换资源即可得到完全不同的视觉风格，这也是本项目支持动态换肤的基础。

**控件大全（examples/controls）** ｜ **多语言与主题切换**

<img width="420" src="docs/Images/readme/controls.webp" alt="nim_duilib 控件演示：按钮、输入框、列表、标签页等常用控件"/> <img width="420" src="docs/Images/readme/ColorTheme.webp" alt="nim_duilib 主题切换演示：浅色/深色主题与强调色"/>

**聊天界面** ｜ **网页控件（CEF）**

<img width="420" src="docs/Images/readme/chat.webp" alt="nim_duilib 聊天界面示例：会话列表、消息气泡与表情面板"/> <img width="420" src="docs/Images/readme/cef.webp" alt="nim_duilib 内嵌 CEF 浏览器控件示例"/>

其余示例（basic、render、layout、ListCtrl、TreeView、CEF 等）的截图与说明见 [docs/Examples.md](docs/Examples.md)。

## 目录

- [30 秒了解](#30-秒了解) ｜ [界面预览](#界面预览)
- [快速开始](#快速开始) ｜ [环境与依赖要求](#环境与依赖要求) ｜ [分平台构建与运行](#分平台构建与运行)
- [主要特性](#主要特性) ｜ [AI 辅助开发](#ai-辅助开发) ｜ [为什么选择 nim_duilib](#为什么选择-nim_duilib)
- [项目定位与能力边界](#项目定位与能力边界) ｜ [平台验证状态](#平台验证状态)
- [新手学习路径](#新手学习路径) ｜ [下一步：创建你的第一个应用](#下一步创建你的第一个应用) ｜ [跨平台开发注意事项](#跨平台开发注意事项)
- [目录结构](#目录结构) ｜ [打包与发布](#打包与发布) ｜ [进阶用法](#进阶用法) ｜ [常见问题](#常见问题)
- [社区与贡献](#社区与贡献) ｜ [与上游 duilib / NIM_Duilib_Framework 的差异](#与上游-duilib--nim_duilib_framework-的差异)

## 快速开始

前置条件：按[环境与依赖要求](#环境与依赖要求)装好编译器与构建工具（Windows 为 VS 2022/2026 + Windows 11 SDK + LLVM，Unix 为 gcc/clang + CMake + Ninja + Python 3.8+），并且能访问 GitHub。首次构建需要编译 Skia 并下载 CEF，建议预留 **10 GB 以上磁盘**与 **8 GB 以上内存**；依赖会缓存在仓库同级目录（可用 `--deps-root` 修改），之后增量构建不再重复下载与编译。

```bash
git clone https://github.com/rhett-lee/nim_duilib.git
cd nim_duilib
python3 build/build.py doctor
python3 build/build.py
```

Windows 在 cmd 中执行同样的 4 条命令（`python3` 不可用时改用 `py -3`），四个平台共用同一条构建入口。

构建成功后运行 `bin\basic.exe`（Unix 为 `./bin/basic`，macOS 为 `open bin/basic.app`）即可看到最小窗口；这一步通过就说明工具链、依赖与运行资源都已就绪。成功日志以 `[OK] 编译完成` 结束，失败时以 `[ERROR] 编译失败` 结束。

- `doctor` 只做环境自检，不修改仓库；某项缺失或版本过低时会给出提示，先按提示修好环境再继续，正常输出类似：

  ```
  [OK] platform windows/x64
  [OK] python3 3.13.0 (...)
  [OK] cmake 4.0.2
  [OK] generator Ninja
  [OK] deps root ...
  ```

- 只想先确认库能编译通过：`python3 build/build.py build --no-examples --target duilib`。
- 暂时跳过 CEF 相关示例：`python3 build/build.py --cmake-arg=-DDUILIB_ENABLE_CEF=OFF`（其余示例照常构建）。
- 需要 Debug：`python3 build/build.py --config Debug`；一次调用只构建一个配置，需要两种配置时执行两次。

> **Windows 提示**：没有 `python3` 命令时，把命令开头的 `python3` 换成 `py -3`（如 `py -3 build\build.py deps`），或换成指向 Python 3 的 `python`（先用 `--version` 确认版本）。这只改变 `build.py` 的启动方式；Skia 构建阶段仍要求 PATH 中存在 `python3`，否则会在编译 Skia 前报错终止。

更细的分平台步骤、常用命令表、VS 解决方案与 DLL 模式见[分平台构建与运行](#分平台构建与运行)。

### 为什么统一使用 `python3 build/build.py`

仓库不再为各平台提供不同的构建脚本，所有命令统一写成 `python3 build/build.py`：Skia 的构建脚本固定调用 `python3`，缺少时会在编译 Skia 前直接失败；macOS/Linux 的常见环境也只提供 `python3`。`build.py` 会自动识别平台与编译器、选择生成器、准备依赖，并提供 `doctor`（环境自检）、`deps`（只准备依赖）、`test`（单元测试）、`pack`（出包）、`clean`（清理）等子命令。不带子命令时等价于 `python3 build/build.py build`，即构建 Release 的库与示例。

## 环境与依赖要求

构建分为两部分：编译器与基础工具由你准备，第三方源码依赖（Skia/SDL3/CEF）由 `build.py` 按 [版本清单](cmake/third_party_versions.json) 自动获取、编译并缓存到仓库同级目录。因此本机不需要预装这些依赖的库文件；但系统开发包缺失时，CMake 配置阶段会直接报错，按报错补装即可。

**首次构建的资源要求**：需要从源码编译 Skia 并下载 CEF，建议预留 **10 GB 以上空闲磁盘**（依赖源码、构建树与 CEF 运行时会占用数 GB）和 **8 GB 以上内存**。首次构建通常需要十几分钟到一小时，之后增量构建不会重复下载与编译。网络受限时可用 `--offline`（只使用已缓存或本地归档）或 `--cef-archive <file>` 指定本地 CEF 归档；依赖目录可用 `--deps-root` 放到其他磁盘，避免占用系统盘。

### 语言与编译器

| 平台 | 架构 | 编译器 | 说明 |
| :--- | :--- | :--- | :--- |
| Windows | x86 / x64 / arm64 | Visual Studio 2022（v143）、Visual Studio 2026（v145）、MSYS2 / MinGW-w64（gcc 或 clang） | 支持 Windows 7 及以上；VS2017/2019 请用 `develop-cpp17` 分支 |
| Linux | x64 | gcc 10+、clang 12+ | arm64 见下方“待确认” |
| macOS | x64 / arm64 | Xcode 16+（AppleClang，CEF wrapper 使用 C++20） | 构建机需 macOS 14.5+；产物最低支持 macOS 13.0（CEF 156 的部署目标） |
| FreeBSD | x64 | 系统自带 clang | |

Windows 7 的兼容性来自库自身配置（[duilib/duilib_config.h](duilib/duilib_config.h) 默认兼容 Win7 以上）与 CEF 109；CEF 156 要求 Windows 10 及以上。

Windows 上默认启用 CEF，**需要安装 Windows 11 SDK（10.0.26100.0 或更新版本）**；只安装 Windows 10 SDK 时，CEF 相关模块会编译失败。不打算使用 CEF 时可加 `--no-cef` 跳过。

### 构建工具

| 工具 | 要求 | 用途与说明 |
| :--- | :--- | :--- |
| CMake | 3.24+ | 生成构建文件；根工程使用 CMakePresets |
| Python | 3.8+ | 运行 `build/build.py`；Skia 的构建脚本还要求 PATH 中存在 `python3`。Windows 上没有 `python3` 时，把 `python.exe` 复制一份改名为 `python3.exe`，并关闭“设置 → 应用 → 高级应用设置 → 应用执行别名”中的 `python.exe` / `python3.exe` 别名 |
| Git | 2.44+ | 获取 Skia/SDL3 源码与 CEF 归档 |
| Ninja | 构建后端 | 由 `build.py` 自动定位：PATH → Visual Studio 自带 → Skia 补丁归档自带的副本，通常无需单独安装；手工调用 CMake 时需在 PATH 中 |
| macOS 额外 | 首次执行 `xcode-select --install`；`brew install cmake ninja`，并从源码安装 `gn` | Skia 构建需要 Xcode 命令行工具与 `gn` |
| FreeBSD 额外 | `sudo pkg install git unzip python3 cmake ninja gn llvm fontconfig freetype2 libX11 libXext mesa-libs` | 一次性装齐工具链、X11/GL 与字体依赖 |

### Windows 环境准备要点

- Visual Studio 2022/2026 需勾选“使用 C++ 的桌面开发”和 **Windows 11 SDK（10.0.26100.0 或更新版本）**；默认启用 CEF 时，只有 Windows 10 SDK 会在编译 CEF 相关模块时报错。
- Skia 在 Windows 上使用 clang：优先使用 Visual Studio 自带的 LLVM（安装 VS 时勾选“适用于 Windows 的 C++ Clang 工具”），也可以在 `C:\LLVM` 安装 LLVM 21.x（安装路径不能含空格），或设置环境变量 `LLVM_ROOT` 指向 LLVM 根目录。`build.py doctor` 会显示实际使用的工具链。
- Python 3 需要在命令行中提供 `python3`：Windows 上可复制 `python.exe` 为 `python3.exe`；同时关闭“应用执行别名”，否则 `python3` 可能被微软商店的占位程序接管。
- 仓库目录、`--deps-root`、`--build-dir` 与 LLVM 安装目录都不要包含空格，Skia 的 gn/ninja 构建脚本对路径中的空格敏感。
- Git 建议 2.44 或更新版本，并确保 `git --version` 在 cmd/PowerShell 中可用。

### 编译器与 CMake 版本要求

| 用途 | 最低版本 | 说明 |
| :--- | :--- | :--- |
| 主工程（Linux/macOS/FreeBSD） | gcc 10+ 或 clang 12+ | 配置阶段由 preflight 校验 |
| 编译 Skia（Linux/macOS/FreeBSD） | clang 12+ 或 gcc 11+ | Skia 的 `ml3`/`ml4` 目标固定使用 `-march=x86-64-v3` / `x86-64-v4`，只有 clang 12+ / gcc 11+ 认识这组取值；工具链优先用 clang，clang 低于 12 时回退 gcc，两者都过旧时配置阶段直接报错 |
| CMake | 3.24+（CMakePresets 为 version 6，需 3.25+） | 根工程由 `build.py` 通过 `cmake --preset` 配置 |

国产系统注意（中科方德 / 统信 UOS）：这两个系统**自带的编译器都不满足 Skia 的编译要求**（中科方德自带 clang 11.0.1、gcc 10.2.1；统信 UOS 自带 gcc 低于 11），必须由用户自行安装 **clang 12+（推荐）或 gcc 11+**。另外**这两个系统自带的 CMake 版本也低于 3.24**（中科方德为 3.18.4、统信 UOS 同样不满足 3.24+），**必须手工安装新版 CMake（建议 3.25 或更新版本），否则配置阶段会直接报 `CMake 3.24 or higher is required`，无法编译通过**。安装后请把新编译器和 CMake 的 `bin` 目录放到 `PATH` 最前面，`build.py doctor` 会显示实际使用的 CMake 版本与 Skia 工具链。

### Linux 系统依赖

Linux 上还需要发行版提供的 X11、字体、OpenGL/EGL、DBus/ibus 等开发包。各发行版包名差异较大，装错或漏装通常表现为 CMake 阶段报 `Could not find X11`、`Could not find Freetype` 或 `Could not find Fontconfig`。按发行版划分的安装命令、必需包清单和验证方法见单独文档：[build/docs/linux-dependencies.md](build/docs/linux-dependencies.md)。其中的命令取自仓库构建文档，覆盖 Ubuntu、Debian、Fedora、openSUSE、OpenEuler、OpenKylin、UbuntuKylin、中科方德、统信 UOS；除 Ubuntu 外未逐一实测，文档中已说明验证范围。

### 平台验证状态

下表只记录仓库中能找到证据的验证结果；没有验证记录的组合不会被写成“支持”。欢迎在 [Issues](https://github.com/rhett-lee/nim_duilib/issues) 提交你所在平台的验证报告。

| 平台 / 架构 | 验证环境 | 状态 |
| :--- | :--- | :--- |
| Windows 7 x64 | 真机手动测试（CEF 109） | 已验证 |
| Windows 10/11 x64 | VS 2022 17.14（MSVC 14.44）、VS 2026、CMake 4.3、Python 3.14；另测 MSYS2、llvm-mingw、x86 | 已验证 |
| Windows arm64 | VS 2022 交叉工具链；构建、DLL 模式与出包 | 构建/出包已验证；无 arm64 真机，未做启动验证 |
| macOS x64 | AppleClang 21、CMake 4.0.2、Python 3.13 | 已验证 |
| macOS arm64 | 无 arm64 真机（不安排） | 未验证 |
| Linux x64 | VMware 虚拟机、CMake 3.31、gcc（另测 clang） | 已验证；Ubuntu 之外的发行版待确认 |
| FreeBSD x64 | FreeBSD 虚拟机、系统 clang | 已验证 |

仍标注 **待确认** 的项目：Linux arm64、macOS arm64、Ubuntu 之外 Linux 发行版的实际验证、macOS 最低系统版本。详细用例、命令与结果见 [build/testing/docs/test-matrix.md](build/testing/docs/test-matrix.md)。

## 分平台构建与运行

### Windows（已验证：Windows 10/11 x64 + VS 2022/VS 2026）

前置：已安装 Visual Studio 2022 或 2026（含“使用 C++ 的桌面开发”工作负载，以及 Windows 11 SDK 10.0.26100.0 或更新版本）、Git 2.44+、Python 3.8+（命令行可用 `python3`）。仓库路径不能包含空格；Skia 使用 clang，VS 自带 LLVM 或安装到 `C:\LLVM` 的 LLVM 21.x 均可。

```bat
git clone https://github.com/rhett-lee/nim_duilib.git
cd nim_duilib
python3 build/build.py doctor
python3 build/build.py
bin\basic.exe
```

- 首次构建会先准备依赖再编译。成功时日志以 `[OK] 编译完成` 结束；失败时以 `[ERROR] 编译失败` 结束并提示查看上方的编译输出。
- 产物：示例程序在 `bin\`（Debug/Release 同名），静态库在 `lib\x64\Release`，构建树在 `out\x64\Release`。`bin\basic.exe` 能正常打开窗口即说明工具链、依赖与运行资源都已就绪。

### Linux / macOS / FreeBSD

前置：按上文安装编译器、CMake、Ninja、Git、Python 3.8+；Linux 还需按 [build/docs/linux-dependencies.md](build/docs/linux-dependencies.md) 安装系统开发包。

```bash
git clone https://github.com/rhett-lee/nim_duilib.git
cd nim_duilib
python3 build/build.py doctor
python3 build/build.py
./bin/basic            # macOS 为 open bin/basic.app
```

- macOS 下 `basic` 默认编译为 `bin/basic.app`，示例 C++ 代码无需修改。
- 构建成功的表现与 Windows 相同：日志以 `[OK] 编译完成` 结束，`bin/basic`（或 `bin/basic.app`）可以启动。
- 若在 CMake 配置阶段报找不到 X11/字体相关包，按 [build/docs/linux-dependencies.md](build/docs/linux-dependencies.md) 补装；若 Skia 编译阶段报找不到 `gn`/`ninja`/`clang`，补装对应构建工具。

### 常用构建与运行命令

所有命令都在仓库根目录执行，且一次调用只构建一个架构 + 一个配置；需要 Debug 与 Release 时执行两次。Windows 与 Unix 使用同一条 `python3 build/build.py` 命令。

| 目的 | 命令 |
| :--- | :--- |
| 环境自检 | `python3 build/build.py doctor` |
| 构建 Release（库 + 示例） | `python3 build/build.py` |
| 构建 Debug | `python3 build/build.py --config Debug` |
| 只准备依赖（Skia/SDL3/CEF） | `python3 build/build.py deps` |
| 只打印依赖构建命令（不执行） | `python3 build/build.py deps --dry-run`（输出 Skia 的 `gn gen`/`ninja` 与 SDL3 的 configure/build/install 命令，便于手工复现与排障） |
| 只编译库 | `python3 build/build.py build --no-examples --target duilib` |
| 运行单元测试 | `python3 build/build.py test` |
| 生成 SDK 包 | `python3 build/build.py pack --with-cef`（需要示例时再加 `--with-examples`） |
| 清理构建树 | `python3 build/build.py clean`（`clean --deps` 同时清理依赖） |
| 启用 SDL3（Windows） | `python3 build/build.py --sdl` |
| 动态运行库 | `python3 build/build.py --md` |
| DLL 模式（仅 Windows MSVC） | `python3 build/build.py --dll`（隐式 `--md`；产物 `bin/duilib*.dll` + `lib/<arch>/<Config>/duilib.lib` 导入库） |
| 指定架构 | `python3 build/build.py --arch arm64` |
| 使用 CEF 109（Windows 7） | `python3 build/build.py --cef-version 109` |
| 离线构建 | `python3 build/build.py --offline` |
| 完整参数说明 | [build/docs/build-reference.md](build/docs/build-reference.md) |

### 使用 Visual Studio 解决方案

如果团队需要在 Visual Studio IDE 中调试，解决方案仍然可用，但它不会自动准备依赖，必须先执行一次依赖准备：

```bat
python3 build/build.py deps
```

启用 SDL 时（把 `msvc/PropertySheets/SDLSettings.props` 的 `SDLEnabled` 改为 `1`），
还要按实际构建的配置安装 SDL3 变体：

```bat
python3 build/build.py deps --sdl --config Release
python3 build/build.py deps --sdl --config Debug
```

静态（非 DLL）模式默认使用 `SDL3-static.lib`，运行时不复制也不需要 `SDL3.dll`；
DLL 模式则需 `deps --sdl --dll --config <配置>` 并保持 `duilib_dll.flag` 存在。
变体缺失时构建会在编译前给出期望路径和准备命令，详见
[msvc/PropertySheets/README.md](msvc/PropertySheets/README.md) 第 7 节。

然后打开 `build/examples.sln` 构建（不需要 CEF 时用 `build/examples_no_cef.sln`）。解决方案的 Debug 产物带 `_d` 后缀（如 `basic_d.exe`），与 `build.py` 输出的 `bin\basic.exe` 不同；两者中间目录也相互独立（解决方案为 `build/build_temp`，命令行入口为 `out/<arch>/<Config>`）。

### DLL 模式（仅 Windows MSVC）

默认构建产出静态库。如果希望把界面库做成可以动态加载的组件、缩小主程序的体积，或让多个程序共享同一份库，可以在 Windows MSVC 下使用 `--dll`：

```bat
python3 build/build.py --dll --config Release
```

- `--dll` 会隐式开启 `--md`（/MD、/MDd），并把 Skia 换成对应的 `.md`/`.mdd` 变体；`deps` 会自动准备，不需要手工处理。
- 预期产物：`bin/duilib.dll`（Debug 为 `bin/duilib_d.dll`，x86 为 `duilib32*.dll`）与导入库 `lib/<arch>/<Config>/duilib.lib`；示例程序只链接导入库。构建成功的日志同样以 `[OK] 编译完成` 结束。
- 发布时 `bin/duilib*.dll` 必须与可执行文件一起分发；漏发 DLL 的典型表现是程序启动阶段报“找不到 duilib.dll”。
- 该模式只支持 Windows + MSVC；Linux/macOS/FreeBSD 仍构建静态库。`--dll` 不会顺带开启 SDL，需要时另加 `--sdl`。
- 打包时 `pack.py` 会自动收集 `bin/duilib*.dll`，包名追加 `-dll`；在 DLL 与静态模式之间切换时构建目录会自动清理，避免混用旧产物。

## 主要特性

以下能力覆盖桌面客户端最常见的需求，多数可以直接在示例程序中运行验证。

- **XML 布局驱动**：界面结构与业务逻辑分离，调整布局或换肤时只需改 XML，不必重新组织 C++ 代码。
- **丰富的控件与容器**：基础控件、虚表列表、树、菜单、属性表、标签页等，并支持自定义控件与自定义容器。
- **Skia 无窗口渲染**：绝大多数控件不依赖系统原生窗口句柄，后端可选择 CPU 或 GPU 绘制，复杂界面也能保持流畅。
- **事件驱动**：既可在 C++ 中绑定回调，也可在 XML 中直接配置事件响应代码，交互逻辑集中且易读。
- **图片格式**：SVG/PNG/GIF/JPG/BMP/APNG/WEBP/ICO。
- **动画格式**：GIF、APNG、WEBP、Lottie JSON、PAG（默认关闭）。
- **多语言、动态换肤、浅色/深色主题与强调色**：字符串与颜色集中管理，切换语言或主题不需要重启。
- **窗口阴影**：圆角/直角阴影，Windows 与 macOS 还可使用系统阴影。
- **DPI 感知**：Unaware、SystemAware、PerMonitorAware、PerMonitorAware_V2（Windows）。
- **网页控件**：CEF（Windows/Linux/macOS）与 WebView2（仅 Windows）。

## AI 辅助开发

仓库内置 Claude、WorkBuddy 与 TRAE 三套 AI 技能，内容同源，只是加载方式不同；生成窗口、XML 布局、事件代码、主题与资源包时可以让 AI 直接按本项目规范产出，而不必先把文档喂给它。Claude 需先执行 `.claude/register.bat`（Windows）或 `bash .claude/register.sh`（Linux/macOS）注册技能，然后在任意项目中运行 `/nim-init`；WorkBuddy 与 TRAE 的项目级技能无需注册脚本，按语义触发即可。三份入口说明分别为 [CLAUDE.md](CLAUDE.md)、[WORKBUDDY.md](WORKBUDDY.md)、[TRAE.md](TRAE.md)，参考手册见 [.claude/docs/nim-duilib-llm-reference.md](.claude/docs/nim-duilib-llm-reference.md)。

## 为什么选择 nim_duilib

| 方案 | 适用场景 | 优势 | 代价 |
| :--- | :--- | :--- | :--- |
| **nim_duilib**（本项目） | 需要原生窗口能力 + 深度定制界面，同时覆盖 Windows/Linux/macOS | XML + Skia、50+ 新增控件、CEF/WebView2、DPI/多语言/主题、四平台一套代码 | 首次构建需编译 Skia（约 10 GB 磁盘）；无可视化设计器；社区规模仍小 |
| 经典 duilib / NIM_Duilib_Framework | 仅 Windows 的历史项目维护 | 资料与示例多、体量小、上手快 | 以 GDI 渲染为主、无跨平台；本项目 API 与 XML 与其存在差异，需要按清单核对 |
| Qt | 大型商业桌面应用，需要成熟 IDE、组件与商业支持 | 组件齐全、工具链与生态完善、文档与商业支持成熟 | LGPL/商业授权约束、体积较大；从 duilib 迁移相当于重写界面层 |
| Dear ImGui | 工具面板、调试界面、即时模式交互 | 极轻量、上手快、与渲染后端解耦 | 不是完整的桌面 UI 框架（缺原生窗口、托盘、网页控件），复杂布局与长文本排版较弱 |
| Electron / Web 技术栈 | 前端团队快速交付跨平台应用 | 前端生态成熟、跨平台表现一致 | 体积与内存占用高、非原生体验、系统集成能力弱 |

## 项目定位与能力边界

动手之前先确认这个库能覆盖哪些需求、哪些还需要额外工作，可以避免选型后返工。

**定位**：面向桌面客户端的 C++ 界面库。适合需要深度定制界面、同时覆盖 Windows/Linux/macOS 的桌面应用，也适合从 duilib / NIM_Duilib_Framework 迁移的项目。它提供的是"界面层"：窗口、布局、控件、渲染、资源与事件；网络、存储、业务逻辑仍由你自己的代码或第三方库负责。

**能力边界**（与上手直接相关的几点）：

- **渲染**：Skia 是必需的后端，负责矢量绘制、文字与动画。构建脚本会按 [版本清单](cmake/third_party_versions.json) 自动准备并编译它，不需要手工编译；如果这一步失败，通常是网络或工具链问题，`doctor` 会指出缺少哪一项。
- **开发方式**：以 XML + C++ 为主，仓库不包含可视化设计器；另内置 Claude、WorkBuddy、TRAE 三套 AI 技能（内容同源）辅助生成界面代码，见 [AI 辅助开发](#ai-辅助开发)。
- **平台专属**：WebView2 仅 Windows；"DPI 独立设置"仅 Windows；系统窗口阴影仅 Windows/macOS。
- **CEF**：Windows/Linux/macOS 默认启用，FreeBSD 与 MinGW 不支持。默认使用 156（要求 Windows 10+）；要在 Windows 7 上运行网页控件，构建时加 `--cef-version 109`。
- **动画**：GIF/APNG/WebP/Lottie 默认可用；PAG 默认关闭，仅在 Windows + MSVC 解决方案下可启用（需自行编译 libpag）。
- **SDL3**：Windows 默认关闭（加 `--sdl` 开启），Linux/macOS/FreeBSD 强制开启，用于窗口管理与输入。
- **运行库**：Windows 默认静态运行库（/MT、/MTd）；需要动态运行库时加 `--md`（/MD、/MDd）。
- **DLL 模式**：Windows MSVC 下加 `--dll` 可把库编译为动态库，产物为 `bin/duilib.dll`（Debug 为 `bin/duilib_d.dll`；x86 为 `duilib32*.dll`），导入库在 `lib/<arch>/<Config>/duilib.lib`。适合需要动态加载、缩小可执行体量，或让多个程序共享同一份库的场景；同一程序只能选用静态库或 DLL 中的一种，发布时必须随包分发 DLL。

## 新手学习路径

1. 按[快速开始](#快速开始)跑通 `basic`，确认工具链、依赖与资源都正常。
2. 写第一个窗口：Windows + VS 用户看 [Getting-Started.md](docs/Getting-Started.md)；使用 CMake 的用户（Windows/Linux/macOS/FreeBSD）看 [Getting-Started-CMake.md](docs/Getting-Started-CMake.md)（SDK 接入详见 [Release-Deployment.md](docs/Release-Deployment.md)）。
3. 学 XML 布局与控件：[窗口](docs/Window.md)、[容器/布局](docs/Box.md)、[控件](docs/Control.md)、[事件](docs/Events.md)。
4. 对照 [examples/](examples) 找相近场景，改成自己的界面。
5. 需要发布时看[打包与发布](#打包与发布)。

### 下一步：创建你的第一个应用

`examples/basic` 是最小模板：一个窗口 XML + 少量 C++ 入口代码。按用途选一条路径：

**路径 A：以 basic 为模板学习（最快）**

- 阅读 [examples/basic](examples/basic) 的入口代码、窗口 XML，以及 `bin/resources` 的资源引用方式。
- 在自己的工程中照搬"加载 XML → 创建窗口 → 消息循环"的结构；界面资源可先复制仓库 `bin/resources/` 或 SDK 的 `resources/`，再按需修改。

**路径 B：正式项目接入（推荐）**

1. 生成 SDK 包：`python3 build/build.py pack --with-cef`（不需要 CEF 时去掉该参数），产物在 `dist/` 下。
2. 按 [Release-Deployment.md](docs/Release-Deployment.md) 安装：
   - CMake 工程：`find_package(nim_duilib CONFIG REQUIRED)`，链接 `nim_duilib::duilib`；
   - Windows + VS：在 `.vcxproj` 末尾导入 `<SDK根>\msvc\nim_duilib.targets`。
3. 最小工程结构：

| 文件/目录 | 作用 |
| :--- | :--- |
| `CMakeLists.txt` 或 `.vcxproj` | 接入 SDK，启用 C++20 |
| `main.cpp` | 程序入口：创建主窗口并进入消息循环 |
| `MainForm.xml` | 窗口结构与样式 |
| `resources/` | 皮肤、语言、图片资源，可先用 SDK 自带的一份 |
| 运行期目录 | Windows 需要 `resources/`、CEF 目录、`WebView2Loader.dll`、`duilib*.dll`（DLL 模式） |

CMake 最小片段（完整说明见 [Release-Deployment.md](docs/Release-Deployment.md)）：

```cmake
find_package(nim_duilib CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE nim_duilib::duilib)
nim_duilib_copy_runtime(my_app RESOURCES)
```

工程已经在用 vcpkg 或 Conan 管理依赖时，不必自己维护 SDK 目录：按
[通过 vcpkg / Conan 使用 nim_duilib](docs/Package-Manager-Usage.md) 接入
（Windows 上注意静态 triplet / `-s compiler.runtime=static` 的 `/MT` 约束）。

## 跨平台开发注意事项

同一套 XML + C++ 可以构建到四个平台，但以下差异需要提前处理：

- **资源路径区分大小写**：Linux/macOS/FreeBSD 区分大小写，XML 中的图片与字体路径必须和磁盘文件名大小写一致。
- **源码编码**：源码与 XML 统一使用 UTF-8；MSVC 工程需开启 `/utf-8`（本仓库的 CMake 构建已统一设置）。
- **字体**：Linux 需要 fontconfig 与中文字体，否则界面文字不显示（见 [linux-dependencies.md](build/docs/linux-dependencies.md)）。
- **窗口引擎**：Linux/macOS/FreeBSD 强制使用 SDL3 管理窗口与输入；Windows 默认关闭，需要时加 `--sdl`。
- **CEF 运行时目录**：Windows 为 `bin/libcef_win/<arch>`，Linux 为 `bin/libcef_linux`，macOS 由 App Bundle 携带。
- **平台专属能力**：WebView2 与"DPI 独立设置"仅 Windows；系统窗口阴影仅 Windows/macOS。
- **路径处理**：使用库提供的路径工具或 `std::filesystem`，不要手写 `\`；测试时覆盖包含中文与空格的路径。
- **macOS 产物形态**：默认输出 `bin/<示例名>.app`，发布前按 [macos-app-bundle.md](build/docs/macos-app-bundle.md) 检查资源与 Frameworks。

## 目录结构

了解目录划分有助于快速定位源码与文档；生成目录（`out/`、`lib/`、`dist/`）可以随时删除，重新构建即可恢复。

| 目录 | 说明 |
| :--- | :--- |
| `duilib/` | 库源码，按模块划分：`Core`、`Control`、`Box`、`Layout`、`Render`、`RenderSkia`、`Image`、`Animation`、`CEFControl`、`WebView2`、`Utils`、`third_party` |
| `examples/` | 仓库附带多个可直接运行的示例，覆盖基础窗口、控件演示、渲染、布局与 WebView 等场景；清单见 [docs/Examples.md](docs/Examples.md) |
| `bin/` | 示例程序输出目录，包含 `resources/` 皮肤与语言资源、CEF 运行时（构建后） |
| `docs/` | 控件、布局、事件、部署等文档与截图，索引见 [docs/Summary.md](docs/Summary.md) |
| `build/` | 统一构建入口 `build.py`、出包与发布脚本、VS 解决方案；对外说明文档在 `build/docs/`，测试脚本与内部回归测试文档在 `build/testing/`（[构建参考手册](build/docs/build-reference.md)、[Linux 系统依赖](build/docs/linux-dependencies.md)、[编译产物目录](build/docs/artifact-layout.md)、[平台测试矩阵](build/testing/docs/test-matrix.md)） |
| `cmake/` | 公共 CMake 模块与第三方版本清单 |
| `msvc/` | Windows 清单文件与 VS 工程公共配置（如 libpag 开关） |
| `packaging/` | SDK 接入层（CMake 包与 MSVC props/targets） |
| `licenses/` | 第三方组件的许可证文件 |
| `out/<arch>/<Config>` | 构建树（生成） |
| `lib/<arch>/<Config>` | 库产物（生成） |
| `dist/<版本>` | 发布包（`pack` 生成） |
| `.claude/` | Claude 的 AI 技能定义与注册脚本 |
| `.workbuddy/` | WorkBuddy 的项目级 AI 技能（与 `.claude` 同源） |
| `.trae/` | TRAE 的项目级 AI 技能（与 `.claude` 同源） |

## 打包与发布

`pack` 用于生成可分发的 SDK 包（根 CMake 工程不提供 `install()`）：

```bash
python3 build/build.py pack                    # Release SDK
python3 build/build.py pack --config Debug     # Debug SDK（包名带 -debug）
python3 build/build.py pack --with-cef         # 包含 CEF 运行时
python3 build/build.py pack --with-examples    # 包含示例程序
python3 build/build.py pack --out-dir dist     # 指定输出目录（默认为 dist）
```

- 产物：`dist/` 下的压缩包，文件名格式为 `nim_duilib-<版本>-<系统>-<架构>[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug].zip`；通过 `build/release.py package` 发布时输出到 `dist/<版本>/`。正式发布资产是 `.7z` 固实压缩包（体积约为 zip 的一半）：`build/release.py flow` 会在校验后自动转换并删除 zip，`SHA256SUMS.txt` 也按 7z 生成。
- 包内包含：`include/duilib/`、`lib/`（平面结构，架构与配置由包名区分）、`bin/`（运行期 DLL 与 `bin/resources/`）、`msvc/`（Windows MSVC 接入层）、`lib/cmake/nim_duilib/`、`docs/`、`LICENSES/`、`VERSION`、`MANIFEST.txt`、`SHA256SUMS`。分发 SDK 时必须保留 `LICENSES/` 与第三方声明。
- 验证：解压后按 [Release-Deployment.md](docs/Release-Deployment.md) 编译一个最小工程并运行；带示例的包可直接运行 `bin/` 下的程序。
- CEF：编译与打包必须使用同一 CEF 版本（默认 156，Windows 7 用 `--cef-version 109`）；只加 `--with-examples` 不加 `--with-cef` 时会自动跳过 CEF 示例。

应用发布时的运行期文件清单：

| 文件/目录 | 何时需要 |
| :--- | :--- |
| 应用可执行文件 | 必须 |
| `resources/` | 必须（XML 皮肤、语言、图片），除非应用自带完整主题资源 |
| `bin/libcef_win/<arch>` 或 `bin/libcef_linux` | 使用 CEF 时（macOS 由 `.app` 携带） |
| `WebView2Loader.dll` | 使用 WebView2 时（仅 Windows） |
| `duilib*.dll` | 使用 DLL 模式时 |
| VC++ 运行库 | 默认静态运行库（/MT）无需分发；改用 `--md` 时需要 |
| 字体 | Linux 使用系统字体，不随包分发 |

完整参数、包结构与各平台差异见 [build/docs/build-reference.md](build/docs/build-reference.md) 的「出包」章节与 [Release-Deployment.md](docs/Release-Deployment.md)。

## 进阶用法

按任务查找：

**写界面**

- 第一个窗口：[examples/basic](examples/basic) 是最小工程；分步教程见 [docs/Getting-Started.md](docs/Getting-Started.md)（以 VS 解决方案为例，依赖准备请以 `python3 build/build.py deps` 为准，构建入口见[快速开始](#快速开始)）；使用 CMake 的用户见 [docs/Getting-Started-CMake.md](docs/Getting-Started-CMake.md)。
- 界面开发文档：[窗口](docs/Window.md)、[容器/布局](docs/Box.md)、[控件](docs/Control.md)、[菜单](docs/Menu.md)、[全局样式](docs/Global.md)、[事件](docs/Events.md)、[XML 节点](docs/XmlNode.md)、[XML 事件](docs/XmlEvents.md)、[XML 编辑辅助工具](docs/XmlTools.md)（解析错误定位、静态检查、编辑器补全与校验）。

**内置窗口与通知**

- [MessageBoxWnd](docs/MessageBox.md)、[ToastWnd](docs/Toast.md)、[SystemNotification](docs/SystemNotification.md)。

**网页控件**

- [CEF 控件](docs/CEF.md)、[WebView2 示例](examples/WebView2)；CEF 运行需要对应的运行时目录：Windows 为 `bin/libcef_win/<arch>`，Linux 为 `bin/libcef_linux`，macOS 由 App Bundle 自动携带（见 [build/docs/macos-app-bundle.md](build/docs/macos-app-bundle.md)）。

**接入、构建与发布**

- 完整参数见 [build/docs/build-reference.md](build/docs/build-reference.md)，依赖目录与发布打包说明见 [build/README.md](build/README.md)。
- SDK 接入：[Release-Deployment.md](docs/Release-Deployment.md)、[cmake/README.md](cmake/README.md)（CMake 包接入与排障，含英文版）。
- macOS App Bundle：[build/docs/macos-app-bundle.md](build/docs/macos-app-bundle.md)。

**其他**

- 启用 PAG：仅 Windows + MSVC 解决方案。将 [msvc/PropertySheets/LibPagSettings.props](msvc/PropertySheets/LibPagSettings.props) 中的 `LibPagEnabled` 改为 `1`，并按 [libpag-build.md](duilib/third_party/libpag/windows/libpag-build.md) 编译 libpag；CMake 构建不包含 PAG。
- AI 辅助开发：见 [AI 辅助开发](#ai-辅助开发)；可从 `/nim-duilib-create-window`、`/nim-duilib-xml-layout`、`/nim-duilib-add-control`、`/nim-duilib-event-handler`、`/nim-duilib-theme`、`/nim-duilib-resource-pack` 开始。
- 变更记录：[CHANGELOG.md](CHANGELOG.md)。

## 常见问题

下表中列出了最常见的现象与处理方式；如果表中没有，`doctor` 的输出与 [build/docs/build-reference.md](build/docs/build-reference.md) 的排障章节通常能定位到具体环节。

| 现象 | 处理 |
| :--- | :--- |
| 首次构建很慢 / 失败于下载 | 首次需要编译 Skia 并下载 CEF；已有缓存或本地归档时用 `--offline`、`--cef-archive <file>` |
| 构建中途提示磁盘空间不足 | 预留 10 GB 以上空闲空间；用 `--deps-root <dir>` 把依赖目录放到其他磁盘 |
| `doctor` 报找不到 Visual Studio | 安装 VS 2022 或 2026 的 C++ 桌面开发工作负载；多版本并存时用 `--vs-version 17`（或 `18`）显式指定 |
| 报 CMake 版本过低 | 升级到 3.24+（建议 3.25+）；中科方德/UOS 自带的 CMake 低于 3.24，需手工安装 |
| Skia 编译报 unknown target CPU 'x86-64-v3' / bad value 'x86-64-v3' | 编译器版本过低：安装 clang 12+（推荐）或 gcc 11+；中科方德/UOS 自带编译器不满足要求，需自行升级 |
| 找不到 `python3` 命令 | 安装 Python 3 并确保 `python3` 在 PATH 中；Windows 的特殊处理见[快速开始](#快速开始)的 Windows 提示 |
| 切换 Debug/Release 后 `bin/` 仍是旧示例 | `build.py` 会自动清理另一种配置的示例；手工调用 CMake 时需自行清理 `bin/` |
| CEF 示例无法运行 | 确认运行时目录存在：Windows 为 `bin/libcef_win/<arch>`（CEF 109 为 `bin/libcef_win_109/<arch>`），Linux 为 `bin/libcef_linux`，macOS 由 App Bundle 自动携带（见 [build/docs/macos-app-bundle.md](build/docs/macos-app-bundle.md)）；出包用 `pack --with-cef`，且编译与打包的 CEF 版本要一致 |
| Linux 下界面文字不显示 | 安装 fontconfig 与中文字体，见 [build/docs/linux-dependencies.md](build/docs/linux-dependencies.md) |
| WebView2 示例启动失败 | 确认 `bin/WebView2Loader.dll` 已生成，详见 [cmake/README.md](cmake/README.md) 的常见问题 |
| 不知道如何创建自己的工程 | 见[下一步：创建你的第一个应用](#下一步创建你的第一个应用)；正式项目按 [Release-Deployment.md](docs/Release-Deployment.md) 接入 SDK |
| 打包后不确定要带哪些文件 | 见[打包与发布](#打包与发布)中的运行期文件清单 |
| 其他构建问题 | [build/docs/build-reference.md §10 排障](build/docs/build-reference.md) |

## 社区与贡献

- **提问与讨论**：用法、选型、经验分享请到 [Discussions](https://github.com/rhett-lee/nim_duilib/discussions)；可复现的缺陷与明确的功能需求提到 [Issues](https://github.com/rhett-lee/nim_duilib/issues)，仓库提供 [bug 报告](.github/ISSUE_TEMPLATE/bug_report.md) 与 [功能建议](.github/ISSUE_TEMPLATE/feature_request.md) 模板。
- **贡献代码**：先读[贡献指南](CONTRIBUTING.md)；PR 请指向 `develop` 分支，提交前建议运行 `python3 build/build.py test`，并确保至少一个平台的 Release 构建通过；新增或修改文档时保持中英文成对（`X.md` / `X.en.md`）。PR 检查清单见 [PR 模板](.github/pull_request_template.md)。
- **行为准则**：所有项目空间遵循[行为准则](CODE_OF_CONDUCT.md)，遇到不可接受的行为请私密联系维护者。
- **安全漏洞**：按[安全策略](SECURITY.md)私密报告，不要提交公开 Issue。
- **平台验证招募**：macOS arm64、Linux arm64 与 Ubuntu 之外的发行版目前没有完整验证记录（见[平台验证状态](#平台验证状态)）。如果你在这些环境跑通了构建或示例，欢迎在 Issues 提交说明平台、编译器/版本、构建命令与运行结果，我们会据实更新文档。
- **贡献者**：感谢所有[贡献者](https://github.com/rhett-lee/nim_duilib/graphs/contributors)，提交历史与各自改动可在该页面查看。
- **当前开发计划**：丰富控件与功能；持续测试和完善基于 SDL3 的跨平台窗口引擎（X11、XWayland 与纯 Wayland 均已适配，无已知问题）；修复缺陷。
- **许可证**：本项目使用 MIT 协议，见 [LICENSE](LICENSE)。分发衍生程序时请保留版权声明与许可文本。
- **第三方组件**：汇总见 [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)，逐项许可证在 [licenses/](licenses)；SDK 包内为 `LICENSES/`，分发 SDK 时必须一并保留。

## 与上游 duilib / NIM_Duilib_Framework 的差异

本项目在 NIM_Duilib_Framework 基础上做了系统性改造：代码按功能模块拆分、XML 解析替换为 pugixml、移除 base 库依赖、集成 Skia 与 SDL3、重写布局体系，并新增 50+ 个控件/容器。因此它与上游在 API、XML 属性与控件行为上都可能存在差异，上游文档不能直接当作本项目文档使用；从上游迁移时建议先按清单核对。

完整的差异清单（十余项整体改进、二十余项功能完善、50+ 个新增控件/容器、性能优化、示例程序与文档）以及上游项目链接，见 [docs/Differences.md](docs/Differences.md)。控件属性与用法以 [docs/Control.md](docs/Control.md) 为准。
