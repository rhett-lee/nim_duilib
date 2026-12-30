简体中文 | [English](environment.en.md)

> 导航：[build 文档索引](../README.md) ｜ [构建参考](build-reference.md) ｜ [产物目录](artifact-layout.md)

# 环境准备（从源码编译 nim_duilib）

**先准备环境，再开始编译。** 编译器、CMake、gn/ninja、系统开发包或 Windows SDK/LLVM 缺失时，`build.py deps` 往往要运行到 Skia/CEF 阶段才报错，耗时且难以定位；本文把所有环境要求在动手前一次性讲清，并用 `python3 build/build.py doctor` 做只读自检。

> **适用范围**：本文只用于**从源码编译 nim_duilib 本身**（需要 Skia、gn/ninja、X11/字体等系统开发包）。
> 如果只是**用 SDK 包编译自己的应用程序**，不需要本文的编译环境（不用装 Skia、gn/ninja、LLVM、Python、Git，也无需编译 CEF）；只需支持 **C++20** 的编译器，使用 CMake 接入时需 CMake 3.25+（Windows MSVC 也可直接用 `.vcxproj` 接入）。Linux 上链接 SDK 仍需系统提供 X11、Freetype、Fontconfig 开发包（见 [SDK 使用说明](../../docs/Release-Deployment.md)）。
> 因此编译环境的文档统一放在仓库 `build/docs/` 下，不会打进 SDK 安装包。

## 0. 准备流程（按顺序执行）

1. **安装本平台的环境**（第 2 节）：系统包、编译器、CMake、Python、Git、gn/ninja 等。
2. **获取源码**：

   ```bash
   git clone https://github.com/rhett-lee/nim_duilib.git
   cd nim_duilib
   ```

3. **环境自检**（只读，不会下载或修改任何文件）：

   ```bash
   python3 build/build.py doctor
   ```

   确认输出里没有 `[ERROR]`。全部 `[OK]` 后，再执行 `python3 build/build.py` 开始编译；`[WARN]` 的含义见第 4 节。

## 1. 通用要求（所有平台）

| 项目 | 要求 | 说明 |
| :--- | :--- | :--- |
| CMake | **3.25+** | `build.py` 通过 `CMakePresets.json`（version 6）的 `--preset` 配置；直接配置根工程或单独配置 `duilib/` 子工程均要求 CMake 3.25+ |
| Python | **3.8+**，且命令行有 `python3` | `build.py` 自身由 Python 运行；编译 Skia 的脚本固定调用 `python3`（不认 `python` / `py -3`） |
| Git | 建议 **2.44+** | 依赖获取使用 partial clone（`git clone --filter`）；低于 2.44 时 `doctor` 给出 `[WARN]`，通常仍可工作 |
| Ninja | 需要 | Skia 由 gn 生成 ninja 工程后编译；Windows 可由 VS 组件或补丁归档提供 |
| gn | 需要 | Skia 的构建工具；Windows 补丁归档自带 `bin/gn.exe`，Unix 由包管理器安装 |
| 磁盘 | 至少 **10 GB** 可用 | 首次编译会下载 Skia/SDL3/CEF 并编译 Skia；`doctor` 会检查 `--deps-root` 所在磁盘 |
| 内存 | 建议 **8 GB+** | 编译 Skia/CEF 时峰值较高 |
| 网络 | 能访问 GitHub 与 CEF 下载源 | `doctor` 只探测 Skia 仓库可达性；代理环境可参考第 4 节 |
| 路径 | **不要包含空格**（所有平台） | Skia 的 gn/ninja 脚本对路径空格敏感：仓库目录、`--deps-root`、`--build-dir` 与 LLVM 安装目录都不要带空格 |
| 图形会话 | 编译不需要，**运行示例需要** | Linux/FreeBSD 需有 X11 或 Wayland 桌面会话；无桌面的服务器/容器能编译成功，但启动窗口会失败（见第 4 节） |

> 首次构建通常需要数十分钟（编译 Skia 占大部分时间），后续增量构建很快。

## 2. 按平台准备环境

### 2.1 Windows

| 组件 | 说明 |
| :--- | :--- |
| Visual Studio | VS 2022 或 2026，安装“使用 C++ 的桌面开发”工作负载；MinGW/MSYS2 也受支持（见 2.1.1） |
| Windows SDK | 启用 CEF（默认开启）时需要 **Windows 11 SDK 10.0.26100.0 或更新版本**；只有 Win10 SDK 时请使用 `--no-cef` |
| LLVM / clang | Windows 上编译 Skia 需要 clang：在 VS 安装器中勾选“适用于 Windows 的 C++ Clang 工具”，或安装 LLVM 21.x 到 `C:\LLVM`（或设置环境变量 `LLVM_ROOT`）；安装路径不要含空格。查找顺序：`-DDUILIB_LLVM_ROOT` → `LLVM_ROOT` → `C:\LLVM` → `Program Files\LLVM` → VS 自带 LLVM |
| Python | 安装 Python 3.8+ 并加入 PATH；**复制 `python.exe` 为同目录的 `python3.exe`**（或在“设置 → 应用 → 应用执行别名”中关闭 python/python3 别名），确保命令行能执行 `python3 --version` |
| Git | 建议 2.44+，并能在 `cmd`/PowerShell 中执行 `git --version` |
| Ninja | 由 VS 的 CMake 工具提供；未安装时，`build.py` 会使用 `build/skia_patch/` 补丁归档自带的 `ninja.exe` |

检查点：`python3 build/build.py doctor` 会显示 Visual Studio 版本、Windows SDK 版本、LLVM 路径、`cmake`、`ninja`、`python3`、`git`，并检查磁盘与 Skia 仓库可达性。

#### 2.1.1 MinGW / MSYS2

- 使用 MSYS2 的 mingw-w64 工具链（gcc 或 clang）、CMake、Ninja、Git、Python，并确保这些命令在 MSYS2 终端中可见；
- **MinGW/MSYS2 不支持 CEF**，请使用 `--no-cef`；Windows 上的 WebView2 仍可使用；
- 其余检查（`doctor`）与 MSVC 相同（不再要求 LLVM/Windows SDK）。

### 2.2 macOS

前置：macOS 14.5+（Intel 或 Apple Silicon；当前已验证 x64，arm64 尚未验证）。

```bash
# 1. Xcode 命令行工具（提供 clang、SDK、git）
xcode-select --install

# 2. Homebrew（全新系统默认没有，先按 https://brew.sh 安装）
# 3. 构建工具与依赖
brew install cmake ninja pkg-config

# 4. gn（Skia 构建工具）：优先用 Homebrew；若当前 Homebrew 没有该 formula，按官方方式从源码编译
brew install gn
```

- 若 `brew install gn` 不可用：从 `https://gn.googlesource.com/gn` 按官方说明编译，并把生成的 `gn` 放入 `PATH`；
- macOS 使用系统自带的 CoreText/Fontconfig 替代字体，不需要额外安装 X11；
- 确认 `clang --version` 可用（未安装 Xcode 命令行工具时 `/usr/bin/clang` 会提示安装失败）；
- 运行示例：`./bin/basic` 在 macOS 上生成的是 `bin/basic.app`，用 `open bin/basic.app` 启动；打包为 `.app` 的说明见 [macos-app-bundle.md](macos-app-bundle.md)。

### 2.3 FreeBSD

全新 FreeBSD 默认没有 `sudo`，下列命令请以 `root` 执行（`su -`），或先安装 `sudo`：

```bash
# 首次执行 pkg install 会自动初始化 pkg 管理器
pkg install -y git unzip python3 cmake ninja gn llvm \
    fontconfig freetype2 libX11 libXext mesa-libs pkgconf
```

- `pkgconf` 提供 `pkg-config` 命令，`doctor` 用它检查系统库（缺少时只告警并跳过库检查）；
- FreeBSD 不支持 CEF，使用 `--no-cef`（不使用该参数时也不会下载 CEF）；
- 需要图形桌面（X11）才能运行示例；在无桌面的服务器上只能完成编译。

### 2.4 Linux（各发行版命令不同）

#### 需要安装什么

| 类别 | 内容 | 用途 |
| :--- | :--- | :--- |
| 编译器 | gcc/g++ 10+ 或 clang/clang++ 12+ | 编译界面库、示例与 Skia |
| 构建工具 | CMake 3.25+、Ninja、gn（Ubuntu 系包名为 `generate-ninja`）、make、Git、Python 3.8+、unzip（部分发行版还需 bzip2、wget） | 生成并执行构建；Skia 依赖 gn/ninja |
| 窗口与字体 | X11、Freetype、Fontconfig 的开发包 | CMake 配置阶段通过 `find_package(X11 REQUIRED)`、`find_package(Freetype REQUIRED)`、`find_package(Fontconfig REQUIRED)` 查找 |
| 图形与输入 | OpenGL/GLES/EGL、Vulkan、DBus、ibus 开发包 | 渲染后端与输入法支持 |
| Wayland（可选） | wayland、libxkbcommon 开发包 | Wayland 桌面环境下构建与运行 |

另外建议安装 `pkg-config`（部分发行版的包名为 `pkgconf-pkg-config`）：`doctor` 用它一次性列出缺失的系统库；没有它时该项检查只输出 `[WARN]` 并跳过。

#### 编译器与 CMake 版本要求

| 用途 | 最低版本 | 说明 |
| :--- | :--- | :--- |
| 主工程（Linux/macOS/FreeBSD） | gcc 10+ 或 clang 12+ | 配置阶段由 preflight 校验，`doctor` 也会提前检查 |
| 编译 Skia（Linux/macOS/FreeBSD） | clang 12+ 或 gcc 11+ | Skia 的 `ml3`/`ml4` 目标固定使用 `-march=x86-64-v3` / `x86-64-v4`，只有 clang 12+ / gcc 11+ 认识这组取值；工具链优先用 clang，clang 低于 12 时回退 gcc，两者都过旧时报错 |
| CMake | 3.25+ | 根工程由 `build.py` 通过 `cmake --preset`（CMakePresets version 6）配置 |

国产系统注意（中科方德 / 统信 UOS）：这两个系统**自带的编译器都不满足 Skia 的编译要求**（中科方德自带 clang 11.0.1、gcc 10.2.1；统信 UOS 自带 gcc 低于 11），必须由用户自行安装 **clang 12+（推荐）或 gcc 11+**。另外**这两个系统自带的 CMake 版本也低于 3.25**（中科方德为 3.18.4，统信 UOS 同样不满足），**必须手工安装新版 CMake（建议 3.25 或更新版本）**。安装后请把新编译器和 CMake 的 `bin` 目录放到 `PATH` 最前面，`build.py doctor` 会显示实际使用的 CMake 版本与编译器版本。

较旧的 LTS 发行版同样可能自带过旧的 CMake（例如 Ubuntu 22.04 为 3.22、Debian 11 为 3.18）：先升级 CMake 再运行 `doctor`。推荐从 [CMake 官方下载页](https://cmake.org/download/) 下载二进制包并把 `bin` 目录放到 `PATH` 最前面；也可以使用 Kitware 官方 apt 仓库（https://apt.kitware.com/）或 `python3 -m pip install --user cmake`。

#### 各发行版安装命令

下表是仓库构建文档中列出的“必选”安装命令，“桌面”列注明了该命令对应的桌面环境（X11 与 Wayland 的差异体现在是否包含 wayland/xkbcommon 包）。

| 发行版 | 桌面 | 安装命令 |
| :--- | :--- | :--- |
| Ubuntu | GNOME (Wayland) | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip bzip2 libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev` |
| Debian | GNOME (Wayland) | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev` |
| UbuntuKylin（优麒麟） | X11 | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev` |
| 中科方德 | X11 | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev` |
| 统信 UOS | X11 | `sudo apt install -y gcc g++ gdb make git cmake python3 ninja-build wget unzip libfontconfig1-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev` |
| OpenKylin（开放麒麟） | Wayland | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev` |
| OpenEuler | UKUI/DDE (X11) | `sudo dnf install -y gcc g++ gdb make git ninja-build gn python cmake llvm clang unzip fontconfig-devel mesa-libGL-devel mesa-libGLU-devel mesa-libGLES-devel mesa-libEGL-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-devel ibus-devel wayland-devel libxkbcommon-devel` |
| Fedora | GNOME (Wayland) | `sudo dnf install -y gcc g++ gdb make git ninja-build gn python cmake llvm clang unzip fontconfig-devel mesa-libGL-devel mesa-libGLU-devel mesa-libGLES-devel mesa-libEGL-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-devel ibus-devel wayland-devel libxkbcommon-devel` |
| openSUSE | KDE (X11) | `sudo zypper install -y gcc gcc-c++ gdb make git ninja gn python cmake llvm clang unzip fontconfig-devel Mesa-libGL-devel Mesa-libEGL-devel Mesa-libGLESv3-devel glu-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-1-devel ibus-devel` |

> 验证说明：仓库测试矩阵记录的是 Linux x64（VMware 虚拟机）的构建与打包结果，未按发行版逐一记录；Ubuntu 之外的发行版命令来自构建文档，未逐一实测（见 [待确认事项](#242-待确认事项)）。

#### 2.4.1 安装后验证

```bash
python3 build/build.py doctor        # 先自检，确认没有 [ERROR]
python3 build/build.py               # 自检通过后开始构建
```

系统包缺失时的典型报错：

- `Could not find X11`、`Could not find Freetype`、`Could not find Fontconfig`：补装对应的 `-dev` / `-devel` 开发包；
- `[ERROR] 未找到必需的工具：fontconfig freetype2 x11 ...`：根工程预检用 `pkg-config` 列出缺失的系统库，补装后重试；没有 `pkg-config` 时该检查只输出 `[WARN]` 并跳过；
- Skia 配置或编译阶段找不到 `gn` / `ninja` / `clang`：补装构建工具；Ubuntu 系包名为 `generate-ninja`，Fedora/openSUSE 为 `gn`。

#### 2.4.2 待确认事项

- **Ubuntu 之外的发行版实测**：测试矩阵（[test-matrix.md](../testing/docs/test-matrix.md)）记录的是 Linux x64（VMware 虚拟机）的构建与打包结果，未按发行版逐一记录；Ubuntu 之外的发行版命令来自构建文档，未逐一实测。

## 3. doctor 检查范围

```bash
python3 build/build.py doctor
```

`doctor` 是只读检查，不会下载/安装依赖或修改构建目录。它覆盖：

| 平台 | 检查项 |
| :--- | :--- |
| 所有平台 | Python（3.8+）、CMake（3.25+）、git（低于 2.44 告警）、仓库与依赖目录、磁盘剩余空间（≥10 GB）、Skia 仓库网络可达性 |
| Windows（MSVC） | Visual Studio 2022+、Windows SDK 版本（启用 CEF 时要求 ≥ 10.0.26100.0）、LLVM/clang、`gn`、`ninja`、`python3`、补丁归档提供的 `gn`/`ninja` |
| Windows（MinGW） | 编译器、`gn`、`ninja`、`python3`、git（不要求 LLVM/Windows SDK） |
| Linux | 编译器可运行且满足版本（gcc 10+ / clang 12+；Skia 的 gcc 路径要求 gcc 11+）、`gn`、`ninja`、`python3`、`curl`/`wget`、`pkg-config` 与 12 个系统开发库（fontconfig、freetype2、x11、gl、egl、glesv2、vulkan、xext、xcursor、xi、xrandr、dbus-1） |
| FreeBSD | 编译器版本、`gn`、`ninja`、`python3`、`curl`/`wget`、`pkg-config` 与核心系统开发库（fontconfig、freetype2、x11、xext） |
| macOS | Xcode 命令行工具（`xcode-select -p`）、编译器版本、`gn`、`ninja`、`python3`、`curl`/`wget` |

`doctor` 输出三类行：

- `[OK]`：满足要求；
- `[WARN]`：不阻断构建，例如 git 低于建议版本、缺少 `pkg-config` 导致跳过系统库检查、缺少 `curl`/`wget`，或使用 `--no-deps` 且未安装 `gn`/`ninja` 复用已有依赖；
- `[ERROR]`：**必须解决**，`doctor` 返回非 0 退出码，按第 4 节处理。

## 4. 常见环境问题对照

| 现象 / 报错 | 原因与处理 |
| :--- | :--- |
| `需要 CMake 3.25 或更高版本` | 系统 CMake 过旧（如 Ubuntu 22.04、Debian 11）；按 2.4 节升级 CMake |
| `未找到 python3` / `python3 的版本为 …；需要 Python 3.8+` | 安装 Python 3.8+ 并保证命令行有 `python3`；Windows 复制 `python.exe` 为 `python3.exe`，关闭应用执行别名；macOS 先完成 `xcode-select --install` |
| `gcc <版本> 版本过旧` / `clang <版本> 版本过旧` | 安装 gcc 10+ / clang 12+；Skia 的 gcc 路径需要 gcc 11+，推荐直接使用 clang 12+ |
| `找不到可编译 Skia 的编译器` | 未安装 clang 且 gcc < 11；安装 clang 12+（推荐）或升级 gcc |
| `未找到 git` / `git <版本> 低于建议的 2.44` | 安装 Git；版本低于 2.44 只是告警，通常可继续；如依赖获取失败再升级 Git |
| `未找到 LLVM/clang`（Windows） | 在 VS 安装器中添加“适用于 Windows 的 C++ Clang 工具”，或安装 LLVM 21.x 到 `C:\LLVM`（路径不能有空格） |
| `Windows SDK <版本> 版本过旧` / `未找到 Windows SDK` | 在 VS 安装器中勾选 Windows 11 SDK 10.0.26100.0+，或使用 `--no-cef` |
| `未找到 Xcode 命令行工具` / 编译器无法运行（macOS） | 执行 `xcode-select --install` 并完成安装，重新打开终端后重试 |
| `未找到 gn` / `未找到 ninja` | 按第 2 节安装；Windows 请确认 `build/skia_patch/` 下补丁归档存在（随仓库提供，可用 `git checkout -- build/skia_patch` 恢复） |
| 缺少系统库，如 `fontconfig freetype2 x11 gl …` | 按 2.4 节安装对应发行版的开发包；Ubuntu/Debian 的包名与 pkg-config 名不同（如 `libfontconfig-dev` 提供 `fontconfig`） |
| `未找到 pkg-config；跳过系统库检查` | 安装 `pkg-config`（或 `pkgconf-pkg-config`）后重新运行 `doctor`，才能自动检查系统库 |
| `Could not find X11` / `Could not find Freetype` / `Could not find Fontconfig` | 补装对应的 `-dev` / `-devel` 开发包后重新配置 |
| 编译成功但运行 `./bin/basic` 报无法打开显示 | Linux/FreeBSD 需要图形桌面会话（X11/Wayland）；服务器/容器/无桌面环境只能编译，请在带桌面的会话或挂载 X11 转发的终端中运行 |
| 界面文字不显示或中文为方块 | 安装 fontconfig 与中文字体（如 `fonts-noto-cjk`）；字体配置见 [全局样式](../../docs/Global.md) 的字体章节 |
| 依赖下载很慢或失败 | 检查代理设置（`HTTPS_PROXY`）与 GitHub 可达性；离线环境可使用 `--offline` 复用已有依赖，见 [build-reference.md](build-reference.md) 第 10 节 |

## 5. 相关文档

- [构建参考](build-reference.md)：命令参数、依赖准备、模块开关、排障
- [产物目录与 bin 自包含约定](artifact-layout.md)
- [macOS App Bundle](macos-app-bundle.md)
- [build 文档索引](../README.md)
- 根目录 [README.md](../../README.md) 的“环境与依赖要求”“快速开始”
- 使用 SDK 编译自己的应用：[SDK 使用说明](../../docs/Release-Deployment.md)（不需要本文的编译环境）
