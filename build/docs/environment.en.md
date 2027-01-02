English | [简体中文](environment.md)

> Last synced: 2026-12-30

> Navigation: [Build Documentation Index](../README.en.md) | [Build Reference](build-reference.en.md) | [Artifact Layout](artifact-layout.en.md)

# Environment Setup (Building nim_duilib from Source)

**Prepare the environment before you start building.** When a compiler, CMake, gn/ninja, system development packages or Windows SDK/LLVM is missing, `build.py deps` usually fails only when it reaches the Skia/CEF stages, which is slow and hard to diagnose. This document lists every environment requirement up front and provides a read-only self-check: `python3 build/build.py doctor`.

> **Scope**: this document is only for **building nim_duilib itself from source** (needs Skia, gn/ninja, X11/font development packages).
> If you only **build your own application with the SDK package**, you do not need the build environment described here (no Skia, gn/ninja, LLVM, Python or Git, and no CEF build); you only need a **C++20** compiler, plus CMake 3.25+ when integrating through CMake (Windows MSVC can also use the `.vcxproj` integration directly). On Linux, linking the SDK still requires the system X11, Freetype and Fontconfig development packages (see [SDK Guide](../../docs/Release-Deployment.en.md)).
> Therefore build-environment documentation lives under `build/docs/` in the repository and is not shipped in the SDK package.

## 0. Preparation Flow (Follow in Order)

1. **Install the environment for your platform** (section 2): system packages, compiler, CMake, Python, Git, gn/ninja, etc.
2. **Get the source code**:

   ```bash
   git clone https://github.com/rhett-lee/nim_duilib.git
   cd nim_duilib
   ```

3. **Self-check** (read-only; downloads and modifies nothing):

   ```bash
   python3 build/build.py doctor
   ```

   Make sure the output has no `[ERROR]`. Once everything is `[OK]`, run `python3 build/build.py` to start building. See section 4 for the meaning of `[WARN]`.

## 1. Common Requirements (All Platforms)

| Item | Requirement | Notes |
| :--- | :--- | :--- |
| CMake | **3.25+** | `build.py` configures through `--preset` in `CMakePresets.json` (version 6); configuring the root project directly or configuring the `duilib/` subproject alone both require CMake 3.25+ |
| Python | **3.8+**, with `python3` on the command line | `build.py` itself runs on Python; the Skia build scripts always invoke `python3` (not `python` / `py -3`) |
| Git | **2.44+** recommended | Dependency fetching uses partial clone (`git clone --filter`); below 2.44 `doctor` prints `[WARN]`, and fetching usually still works |
| Ninja | Required | Skia is built with ninja after gn generates the projects; on Windows it can come from VS components or the patch archive |
| gn | Required | Build tool for Skia; the Windows patch archive ships `bin/gn.exe`; on Unix install it with your package manager |
| Disk | At least **10 GB** free | The first build downloads Skia/SDL3/CEF and compiles Skia; `doctor` checks the disk containing `--deps-root` |
| Memory | **8 GB+** recommended | Peak usage is high when compiling Skia/CEF |
| Network | Access to GitHub and the CEF download host | `doctor` only probes Skia repository reachability; for proxies see section 4 |
| Paths | **No spaces** (all platforms) | Skia's gn/ninja scripts are sensitive to spaces: the repository, `--deps-root`, `--build-dir` and the LLVM directory must not contain spaces |
| Desktop session | Not needed to build, **needed to run samples** | Linux/FreeBSD need an X11 or Wayland desktop session; headless servers/containers build fine, but windows fail to open (see section 4) |

> The first build usually takes tens of minutes (most of it compiling Skia); incremental builds afterwards are fast.

## 2. Prepare the Environment per Platform

### 2.1 Windows

| Component | Notes |
| :--- | :--- |
| Visual Studio | VS 2022 or 2026 with the "Desktop development with C++" workload; MinGW/MSYS2 is supported as well (see 2.1.1) |
| Windows SDK | With CEF enabled (the default), **Windows 11 SDK 10.0.26100.0 or newer** is required; if you only have the Win10 SDK, use `--no-cef` |
| LLVM / clang | Skia on Windows requires clang: install the "C++ Clang tools for Windows" component in the VS Installer, or install LLVM 21.x to `C:\LLVM` (or set `LLVM_ROOT`); the path must not contain spaces. Search order: `-DDUILIB_LLVM_ROOT` → `LLVM_ROOT` → `C:\LLVM` → `Program Files\LLVM` → VS bundled LLVM |
| Python | Install Python 3.8+ on PATH; **copy `python.exe` to `python3.exe` in the same directory** (or disable the python/python3 aliases under Settings → Apps → App execution aliases) so that `python3 --version` works |
| Git | 2.44+ recommended, and `git --version` must work in `cmd`/PowerShell |
| Ninja | Provided by the VS CMake tools; if missing, `build.py` uses `ninja.exe` from the patch archive under `build/skia_patch/` |

Checkpoints: `python3 build/build.py doctor` prints the Visual Studio version, Windows SDK version, LLVM path, `cmake`, `ninja`, `python3`, `git`, and checks disk space and Skia repository reachability.

#### 2.1.1 MinGW / MSYS2

- Use the MSYS2 mingw-w64 toolchain (gcc or clang), CMake, Ninja, Git and Python, and make sure these commands are available in the MSYS2 terminal;
- **CEF is not available with MinGW/MSYS2**; use `--no-cef`. WebView2 still works on Windows;
- The remaining checks (`doctor`) are the same as MSVC (LLVM/Windows SDK are not required).

### 2.2 macOS

Prerequisites: macOS 14.5+ (Intel or Apple Silicon; x64 is currently verified, arm64 is not yet verified).

```bash
# 1. Xcode Command Line Tools (provides clang, SDK, git)
xcode-select --install

# 2. Homebrew (not installed on a fresh system; install it from https://brew.sh first)
# 3. Build tools and dependencies
brew install cmake ninja pkg-config

# 4. gn (Skia build tool): prefer Homebrew; if the formula is unavailable, build it from source
brew install gn
```

- If `brew install gn` is unavailable: build it following the official instructions at `https://gn.googlesource.com/gn` and put the resulting `gn` on `PATH`;
- macOS uses the system CoreText/Fontconfig instead of X11, so no extra X11 packages are needed;
- Make sure `clang --version` works (without the Xcode Command Line Tools, `/usr/bin/clang` fails with an install prompt);
- Running the samples: on macOS `./bin/basic` is generated as `bin/basic.app`, start it with `open bin/basic.app`; for `.app` packaging see [macos-app-bundle.md](macos-app-bundle.en.md).

### 2.3 FreeBSD

A fresh FreeBSD does not include `sudo`; run the following commands as `root` (`su -`), or install `sudo` first:

```bash
# The first pkg install bootstraps the pkg manager automatically
pkg install -y git unzip python3 cmake ninja gn llvm \
    fontconfig freetype2 libX11 libXext mesa-libs pkgconf
```

- `pkgconf` provides the `pkg-config` command, which `doctor` uses to check system libraries (when missing it only warns and skips the library checks);
- CEF is not supported on FreeBSD; use `--no-cef` (CEF is not downloaded even without the flag);
- A graphical desktop (X11) is required to run the samples; a headless server can build only.

### 2.4 Linux (Commands Differ per Distribution)

#### What to Install

| Category | Contents | Purpose |
| :--- | :--- | :--- |
| Compiler | gcc/g++ 10+ or clang/clang++ 12+ | Build the UI library, samples and Skia |
| Build tools | CMake 3.25+, Ninja, gn (package `generate-ninja` on Ubuntu-family distros), make, Git, Python 3.8+, unzip (some distros also need bzip2, wget) | Generate and run builds; Skia needs gn/ninja |
| Windowing and fonts | X11, Freetype and Fontconfig development packages | Found during CMake configure via `find_package(X11 REQUIRED)`, `find_package(Freetype REQUIRED)`, `find_package(Fontconfig REQUIRED)` |
| Graphics and input | OpenGL/GLES/EGL, Vulkan, DBus, ibus development packages | Rendering backends and input method support |
| Wayland (optional) | wayland, libxkbcommon development packages | Build and run in Wayland desktop sessions |

Installing `pkg-config` (package name `pkgconf-pkg-config` on some distros) is also recommended: `doctor` uses it to list missing system libraries in one pass; without it that check prints `[WARN]` and is skipped.

#### Compiler and CMake Version Requirements

| Purpose | Minimum | Notes |
| :--- | :--- | :--- |
| Main project (Linux/macOS/FreeBSD) | gcc 10+ or clang 12+ | Checked by preflight at configure time and earlier by `doctor` |
| Building Skia (Linux/macOS/FreeBSD) | clang 12+ or gcc 11+ | Skia's `ml3`/`ml4` targets hard-code `-march=x86-64-v3` / `x86-64-v4`, which only clang 12+ / gcc 11+ understand; clang is preferred and gcc is used when clang is older than 12; when both are too old configuration fails |
| CMake | 3.25+ | The root project is configured by `build.py` through `cmake --preset` (CMakePresets version 6) |

Notes for domestic Linux systems (NFS China / UnionTech UOS): **their bundled compilers do not meet Skia's requirements** (NFS China ships clang 11.0.1 and gcc 10.2.1; UOS ships gcc older than 11), so you must install **clang 12+ (recommended) or gcc 11+** yourself. **Their bundled CMake is also older than 3.25** (NFS China 3.18.4; UOS likewise), so **install a newer CMake (3.25 or newer) manually**. Put the new compiler and CMake `bin` directories at the front of `PATH`; `build.py doctor` reports the CMake version and compiler versions actually in use.

Older LTS distributions may also ship CMake that is too old (for example Ubuntu 22.04 has 3.22, Debian 11 has 3.18): upgrade CMake before running `doctor`. The recommended way is to download the binary package from [cmake.org/download](https://cmake.org/download/) and put its `bin` directory at the front of `PATH`; you can also use the official Kitware apt repository (https://apt.kitware.com/) or `python3 -m pip install --user cmake`.

#### Install Commands per Distribution

The table lists the required install commands from the repository build documentation; the "Desktop" column notes the desktop environment assumed by each command (X11 vs Wayland is reflected by whether wayland/xkbcommon packages are included).

| Distribution | Desktop | Install command |
| :--- | :--- | :--- |
| Ubuntu | GNOME (Wayland) | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip bzip2 libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev` |
| Debian | GNOME (Wayland) | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev` |
| UbuntuKylin | X11 | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev` |
| NFS China (中科方德) | X11 | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev` |
| UnionTech UOS (统信 UOS) | X11 | `sudo apt install -y gcc g++ gdb make git cmake python3 ninja-build wget unzip libfontconfig1-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev` |
| OpenKylin | Wayland | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev` |
| OpenEuler | UKUI/DDE (X11) | `sudo dnf install -y gcc g++ gdb make git ninja-build gn python cmake llvm clang unzip fontconfig-devel mesa-libGL-devel mesa-libGLU-devel mesa-libGLES-devel mesa-libEGL-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-devel ibus-devel wayland-devel libxkbcommon-devel` |
| Fedora | GNOME (Wayland) | `sudo dnf install -y gcc g++ gdb make git ninja-build gn python cmake llvm clang unzip fontconfig-devel mesa-libGL-devel mesa-libGLU-devel mesa-libGLES-devel mesa-libEGL-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-devel ibus-devel wayland-devel libxkbcommon-devel` |
| openSUSE | KDE (X11) | `sudo zypper install -y gcc gcc-c++ gdb make git ninja gn python cmake llvm clang unzip fontconfig-devel Mesa-libGL-devel Mesa-libEGL-devel Mesa-libGLESv3-devel glu-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-1-devel ibus-devel` |

> Verification note: the repository test matrix records Linux x64 (VMware VM) builds and packaging, not per-distribution results; commands for distributions other than Ubuntu come from the build documentation and were not tested one by one (see [2.4.2 Open Items](#242-open-items)).

#### 2.4.1 Verify After Installation

```bash
python3 build/build.py doctor        # self-check first; make sure there is no [ERROR]
python3 build/build.py               # build once the self-check passes
```

Typical errors when system packages are missing:

- `Could not find X11`, `Could not find Freetype`, `Could not find Fontconfig`: install the corresponding `-dev` / `-devel` packages;
- `[ERROR] 未找到必需的工具：fontconfig freetype2 x11 ...` (required tool missing): the root preflight lists all missing system libraries through `pkg-config`; install them and retry. Without `pkg-config` this check only prints `[WARN]` and is skipped;
- Skia configuration or compilation cannot find `gn` / `ninja` / `clang`: install the build tools; the package is `generate-ninja` on Ubuntu-family distros and `gn` on Fedora/openSUSE.

#### 2.4.2 Open Items

- **Testing beyond Ubuntu**: the test matrix ([test-matrix.md](../testing/docs/test-matrix.md)) records Linux x64 (VMware VM) builds and packaging, without per-distribution records; commands for distributions other than Ubuntu come from the build documentation and have not been individually verified.

## 3. What `doctor` Checks

```bash
python3 build/build.py doctor
```

`doctor` is read-only: it does not download/install dependencies or modify the build directory. It covers:

| Platform | Checks |
| :--- | :--- |
| All platforms | Python (3.8+), CMake (3.25+), git (warns below 2.44), repository and deps directory, free disk space (≥10 GB), Skia repository reachability |
| Windows (MSVC) | Visual Studio 2022+, Windows SDK version (≥ 10.0.26100.0 when CEF is enabled), LLVM/clang, `gn`, `ninja`, `python3`, gn/ninja supplied by the patch archive |
| Windows (MinGW) | Compiler, `gn`, `ninja`, `python3`, git (LLVM/Windows SDK not required) |
| Linux | Compiler runs and meets the version (gcc 10+ / clang 12+; gcc 11+ for the Skia gcc path), `gn`, `ninja`, `python3`, `curl`/`wget`, `pkg-config` and 12 system development libraries (fontconfig, freetype2, x11, gl, egl, glesv2, vulkan, xext, xcursor, xi, xrandr, dbus-1) |
| FreeBSD | Compiler version, `gn`, `ninja`, `python3`, `curl`/`wget`, `pkg-config` and core system development libraries (fontconfig, freetype2, x11, xext) |
| macOS | Xcode Command Line Tools (`xcode-select -p`), compiler version, `gn`, `ninja`, `python3`, `curl`/`wget` |

`doctor` prints three kinds of lines:

- `[OK]`: requirement satisfied;
- `[WARN]`: does not block the build, for example git older than recommended, missing `pkg-config` (system library checks skipped), missing `curl`/`wget`, or `--no-deps` with missing `gn`/`ninja` when reusing existing dependencies;
- `[ERROR]`: **must be fixed**; `doctor` exits with a non-zero status. See section 4.

## 4. Common Environment Problems

| Symptom / message | Cause and fix |
| :--- | :--- |
| `需要 CMake 3.25 或更高版本` (CMake 3.25 or newer is required) | The system CMake is too old (e.g. Ubuntu 22.04, Debian 11); upgrade CMake as described in 2.4 |
| `未找到 python3` / `python3 的版本为 …；需要 Python 3.8+` | Install Python 3.8+ and make sure `python3` is on PATH; on Windows copy `python.exe` to `python3.exe` and disable the app execution aliases; on macOS finish `xcode-select --install` first |
| `gcc <version> is too old` / `clang <version> is too old` | Install gcc 10+ / clang 12+; the Skia gcc path needs gcc 11+, so clang 12+ is recommended |
| `找不到可编译 Skia 的编译器` (no compiler can build Skia) | clang is missing and gcc < 11; install clang 12+ (recommended) or upgrade gcc |
| `未找到 git` / `git <version> is older than the recommended 2.44` | Install Git; being below 2.44 is only a warning and usually still works; upgrade Git if dependency fetching fails |
| `未找到 LLVM/clang` (Windows) | Add the "C++ Clang tools for Windows" component in the VS Installer, or install LLVM 21.x to `C:\LLVM` (no spaces in the path) |
| `Windows SDK <version> is too old` / `Windows SDK not found` | Check Windows 11 SDK 10.0.26100.0+ in the VS Installer, or use `--no-cef` |
| `未找到 Xcode 命令行工具` / compiler cannot run (macOS) | Run `xcode-select --install`, finish the installation, reopen the terminal and retry |
| `未找到 gn` / `未找到 ninja` | Install them as described in section 2; on Windows make sure the patch archive exists under `build/skia_patch/` (it ships with the repository; restore it with `git checkout -- build/skia_patch`) |
| Missing system libraries such as `fontconfig freetype2 x11 gl ...` | Install the development packages for your distribution (2.4); package names differ from pkg-config names (e.g. `libfontconfig-dev` provides `fontconfig`) |
| `未找到 pkg-config；跳过系统库检查` (pkg-config not found; skipping system library checks) | Install `pkg-config` (or `pkgconf-pkg-config`) and rerun `doctor` to enable the automatic library checks |
| `Could not find X11` / `Could not find Freetype` / `Could not find Fontconfig` | Install the corresponding `-dev` / `-devel` packages and reconfigure |
| Build succeeds but `./bin/basic` reports it cannot open a display | Linux/FreeBSD require a graphical desktop session (X11/Wayland); headless servers/containers can build only. Run from a desktop session or a terminal with X11 forwarding |
| UI text missing or Chinese shown as boxes | Install fontconfig and CJK fonts (e.g. `fonts-noto-cjk`); see the font chapter of [Global Styles](../../docs/Global.en.md) |
| Dependency downloads are slow or fail | Check proxy settings (`HTTPS_PROXY`) and GitHub reachability; offline environments can reuse existing dependencies with `--offline`, see section 10 of [build-reference.md](build-reference.en.md) |

## 5. Related Documents

- [Build Reference](build-reference.en.md): command options, dependency preparation, module switches, troubleshooting
- [Artifact Layout and bin Self-Containment](artifact-layout.en.md)
- [macOS App Bundle](macos-app-bundle.en.md)
- [Build Documentation Index](../README.en.md)
- The root [README.en.md](../../README.en.md) sections "Environment and Dependencies" and "Quick Start"
- Building your own app with the SDK: [SDK Guide](../../docs/Release-Deployment.en.md) (does not need this build environment)
