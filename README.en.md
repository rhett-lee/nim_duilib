English | [简体中文](README.md)

> Last synced: 2026-12-25

# nim_duilib

[![Stars](https://img.shields.io/github/stars/rhett-lee/nim_duilib?style=flat-square&color=blue)](https://github.com/rhett-lee/nim_duilib/stargazers)
[![Forks](https://img.shields.io/github/forks/rhett-lee/nim_duilib?style=flat-square&color=blue)](https://github.com/rhett-lee/nim_duilib/network/members)
[![License](https://img.shields.io/badge/license-MIT-green?style=flat-square)](LICENSE)
[![CI](https://github.com/rhett-lee/nim_duilib/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/rhett-lee/nim_duilib/actions/workflows/ci.yml)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square)](https://isocpp.org/)
[![Platforms](https://img.shields.io/badge/platform-Windows%20%7C%20Linux%20%7C%20macOS%20%7C%20FreeBSD-lightgrey?style=flat-square)](#platform-verification-status)
[![Website](https://img.shields.io/badge/website-rhett--lee.github.io-3898EC?style=flat-square)](https://rhett-lee.github.io/)
[![Releases](https://img.shields.io/badge/download-releases-success?style=flat-square)](https://github.com/rhett-lee/nim_duilib/releases)
[![Discussions](https://img.shields.io/badge/discussions-join-blueviolet?style=flat-square)](https://github.com/rhett-lee/nim_duilib/discussions)

**Quick links**: [Download builds](https://github.com/rhett-lee/nim_duilib/releases) | [5-minute quick start](#quick-start) | [Website](https://rhett-lee.github.io/) | [Documentation map](docs/README.en.md) | [Documentation index](docs/Summary.en.md) | [Discussions](https://github.com/rhett-lee/nim_duilib/discussions) | [Issues](https://github.com/rhett-lee/nim_duilib/issues)

[nim_duilib](https://github.com/rhett-lee/nim_duilib) is a cross-platform desktop UI library based on **C++20**, derived from the classic duilib (evolved through NIM_Duilib_Framework): XML describes the UI structure and styles, C++ implements the business logic, and Skia does the rendering.
The same UI code builds for Windows, Linux, macOS and FreeBSD, which suits desktop clients that need native capabilities (tray, web controls, system notifications, DPI awareness) without rewriting the UI for every platform.

- Language standard: regular development uses `main` (the default branch, C++20); `develop` is the C++20 development branch, and `develop-cpp17` is C++17 (Windows VS2017/VS2019 only)
- Supported platforms: Windows 7/10/11 (x86/x64/arm64; Windows 7 uses CEF 109), Linux x64, macOS x64/arm64, FreeBSD x64
- Version: see [duilib/duilib_version.h](duilib/duilib_version.h); release packages on [GitHub Releases](https://github.com/rhett-lee/nim_duilib/releases); change history in [CHANGELOG.en.md](CHANGELOG.en.md)
- License: [MIT](LICENSE)

## In 30 Seconds

| Aspect | Details |
| :--- | :--- |
| What it is | The C++ **UI layer** for desktop clients: windows, layouts, controls, rendering, resources and events; networking, storage and business logic stay in your own code or third-party libraries |
| Who it is for | Desktop applications that need deep UI customization across Windows/Linux/macOS; projects migrating from duilib / NIM_Duilib_Framework; clients that need web controls, tray icons or system notifications |
| Who it is not for | Projects that want to avoid a C++ toolchain entirely; command-line-only tools; teams that require a drag-and-drop visual designer (none is shipped) |
| Fastest way to try | Download the Windows demo package from [Releases](https://github.com/rhett-lee/nim_duilib/releases) and run the examples, or follow [Quick Start](#quick-start) to build from source (the first build compiles Skia; 10 GB disk and 8 GB RAM recommended) |
| Technical highlights | Skia windowless rendering with XML layouts, 50+ new controls/containers, one codebase for four platforms, CEF/WebView2, DPI awareness, i18n and theming |
| AI assistance | Bundled Claude / WorkBuddy / TRAE skills (same content) that let an AI generate windows, XML layouts and event code; see [AI-Assisted Development](#ai-assisted-development) |

## UI Preview

Fonts, colors and images all come from the XML skin resources under `bin/resources`; replacing those resources produces a completely different visual style, which is also the basis for dynamic skinning.

**Control gallery (examples/controls)** | **Multi-language and theming**

<img width="420" src="docs/Images/readme/controls.webp" alt="nim_duilib control gallery: buttons, inputs, lists, tab pages and more"/> <img width="420" src="docs/Images/readme/ColorTheme.webp" alt="nim_duilib theme switching: light/dark themes and accent colors"/>

**Chat UI** | **Web control (CEF)**

<img width="420" src="docs/Images/readme/chat.webp" alt="nim_duilib chat UI example: conversation list, message bubbles and emoji panel"/> <img width="420" src="docs/Images/readme/cef.webp" alt="nim_duilib embedded CEF browser control example"/>

Screenshots and descriptions of the other examples (basic, render, layout, ListCtrl, TreeView, CEF, ...) are in [docs/Examples.en.md](docs/Examples.en.md).

## Table of Contents

- [In 30 Seconds](#in-30-seconds) | [UI Preview](#ui-preview)
- [Quick Start](#quick-start) | [Requirements](#requirements) | [Building and Running per Platform](#building-and-running-per-platform)
- [Key Features](#key-features) | [AI-Assisted Development](#ai-assisted-development) | [Why nim_duilib](#why-nim_duilib)
- [Positioning and Scope](#positioning-and-scope) | [Platform Verification Status](#platform-verification-status)
- [Learning Path for Newcomers](#learning-path-for-newcomers) | [Next Step: Create Your First Application](#next-step-create-your-first-application) | [Cross-Platform Development Notes](#cross-platform-development-notes)
- [Directory Layout](#directory-layout) | [Packaging and Release](#packaging-and-release) | [Advanced Usage](#advanced-usage) | [FAQ](#faq)
- [Community and Contributing](#community-and-contributing) | [Differences from Upstream duilib / NIM_Duilib_Framework](#differences-from-upstream-duilib--nim_duilib_framework)

## Quick Start

Prerequisites: the compilers and build tools from [Requirements](#requirements) (VS 2022/2026 + Windows 11 SDK + LLVM on Windows; gcc/clang + CMake + Ninja + Python 3.8+ on Unix) and a reachable GitHub. The first build compiles Skia and downloads CEF, so reserve **at least 10 GB of free disk space** and **8 GB of RAM**; dependencies are cached next to the repository (change the location with `--deps-root`), and later incremental builds skip the downloads and compilation.

```bash
git clone https://github.com/rhett-lee/nim_duilib.git
cd nim_duilib
python3 build/build.py doctor
python3 build/build.py
```

On Windows run the same four commands in cmd (use `py -3` when `python3` is unavailable); all four platforms share the same build entry.

A successful build ends with `[OK] build finished` (`[ERROR] build failed` otherwise). Run `bin\basic.exe` (`./bin/basic` on Unix, `open bin/basic.app` on macOS) to see the minimal window; once that works, the toolchain, dependencies and runtime resources are all in place.

- `doctor` only checks the environment and does not modify the repository. If something is missing or too old it gives a hint, so fix the environment first; a normal run looks like:

  ```
  [OK] platform windows/x64
  [OK] python3 3.13.0 (...)
  [OK] cmake 4.0.2
  [OK] generator Ninja
  [OK] deps root ...
  ```

- To check only that the library compiles: `python3 build/build.py build --no-examples --target duilib`.
- To skip the CEF examples for now: `python3 build/build.py --cmake-arg=-DDUILIB_ENABLE_CEF=OFF` (the other examples still build).
- Debug build: `python3 build/build.py --config Debug`. One invocation builds one configuration; run it twice for both.

> **Windows note**: when there is no `python3` command, replace the leading `python3` with `py -3` (for example `py -3 build\build.py deps`), or with the `python` that points to Python 3 (check with `--version` first). This only changes how `build.py` is launched; the Skia build stage still requires `python3` on PATH, otherwise it aborts before compiling Skia.

Per-platform details, the command reference, the VS solution and DLL mode are in [Building and Running per Platform](#building-and-running-per-platform).

### Why Always `python3 build/build.py`

The repository no longer ships a separate build script per platform, and every command is written as `python3 build/build.py`: the Skia build scripts call `python3` directly and fail before compiling Skia when it is missing, and common macOS/Linux environments only provide `python3`. `build.py` detects the platform and compiler, selects the generator, prepares dependencies, and provides the subcommands `doctor` (environment check), `deps` (dependencies only), `test` (unit tests), `pack` (packaging) and `clean` (cleanup). Without a subcommand it is equivalent to `python3 build/build.py build`, i.e. a Release build of the library and examples.

## Requirements

The build has two parts: you provide the compiler and basic tools, while third-party source dependencies (Skia/SDL3/CEF) are fetched, compiled and cached by `build.py` according to the [version manifest](cmake/third_party_versions.json), into directories next to the repository. Prebuilt libraries therefore do not need to be installed locally; however, when system development packages are missing, the CMake configure step fails immediately, so install what the error message asks for.

**Resources for the first build**: Skia is compiled from source and the CEF runtime is downloaded, so reserve **at least 10 GB of free disk space** (dependency sources, build trees and the CEF runtime occupy several GB) and **8 GB of RAM or more**. The first build usually takes from a dozen minutes to an hour; later incremental builds skip the downloads and compilation. On restricted networks use `--offline` (cached or local archives only) or `--cef-archive <file>` for a local CEF archive, and use `--deps-root` to place dependencies on another disk instead of the system drive.

### Languages and Compilers

| Platform | Architecture | Compiler | Notes |
| :--- | :--- | :--- | :--- |
| Windows | x86 / x64 / arm64 | Visual Studio 2022 (v143), Visual Studio 2026 (v145), MSYS2 / MinGW-w64 (gcc or clang) | Supports Windows 7 and later; for VS2017/2019 use the `develop-cpp17` branch |
| Linux | x64 | gcc 10+, clang 12+ | arm64: see "pending confirmation" below |
| macOS | x64 / arm64 | Xcode 16+ (AppleClang; the CEF wrapper uses C++20) | Build host needs macOS 14.5+; binaries target macOS 13.0 (CEF 156 deployment target) |
| FreeBSD | x64 | system clang | |

Windows 7 compatibility comes from the library configuration ([duilib/duilib_config.h](duilib/duilib_config.h) targets Windows 7+ by default) plus CEF 109; CEF 156 requires Windows 10 or later.

CEF is enabled by default on Windows and **requires the Windows 11 SDK (10.0.26100.0 or newer)**; with only the Windows 10 SDK installed, CEF-related modules fail to compile. Add `--no-cef` to skip CEF.

### Build Tools

| Tool | Requirement | Purpose and notes |
| :--- | :--- | :--- |
| CMake | 3.24+ | Generates build files; the root project uses CMakePresets |
| Python | 3.8+ | Runs `build/build.py`; the Skia build scripts additionally require `python3` on PATH. On Windows without `python3`, copy `python.exe` to `python3.exe` and turn off the `python.exe` / `python3.exe` aliases under Settings → Apps → Advanced app settings → App execution aliases |
| Git | 2.44+ | Fetches Skia/SDL3 sources and CEF archives |
| Ninja | build backend | Located automatically by `build.py`: PATH → the copy bundled with Visual Studio → the copy bundled in the Skia patch archive, so installing it separately is usually unnecessary; manual CMake invocations need it on PATH |
| macOS extras | Run `xcode-select --install` first; `brew install cmake ninja`, and build `gn` from source | The Skia build needs the Xcode command line tools and `gn` |
| FreeBSD extras | `sudo pkg install git unzip python3 cmake ninja gn llvm fontconfig freetype2 libX11 libXext mesa-libs` | Installs the toolchain, X11/GL and font dependencies in one go |

### Windows environment checklist

- Visual Studio 2022/2026 must include "Desktop development with C++" and the **Windows 11 SDK (10.0.26100.0 or newer)**; with CEF enabled by default, the Windows 10 SDK alone makes CEF-related modules fail to compile.
- Skia uses clang on Windows: prefer the LLVM bundled with Visual Studio (select "C++ Clang tools for Windows" in the VS installer), or install LLVM 21.x into `C:\LLVM` (the install path must not contain spaces), or set the `LLVM_ROOT` environment variable to the LLVM root. `build.py doctor` shows the toolchain actually in use.
- Python 3 must provide `python3` on the command line: on Windows, copy `python.exe` to `python3.exe` and turn off the app execution aliases; otherwise the Microsoft Store stub may intercept `python3`.
- The repository path, `--deps-root`, `--build-dir` and the LLVM install path must not contain spaces; Skia's gn/ninja build scripts are space-sensitive.
- Git 2.44 or newer is recommended; make sure `git --version` works in cmd/PowerShell.

### Compiler and CMake version requirements

| Purpose | Minimum | Notes |
| :--- | :--- | :--- |
| Main project (Linux/macOS/FreeBSD) | gcc 10+ or clang 12+ | Checked by the preflight at configure time |
| Building Skia (Linux/macOS/FreeBSD) | clang 12+ or gcc 11+ | Skia's `ml3`/`ml4` targets always use `-march=x86-64-v3` / `-march=x86-64-v4`, which only clang 12+ / gcc 11+ understand; clang is preferred and falls back to gcc when older than 12, and configuration fails early when both are too old |
| CMake | 3.24+ (CMakePresets is version 6, so 3.25+ in practice) | The root project is configured via `cmake --preset` from `build.py` |

Domestic distributions (NFSChina/中科方德 and UnionTech UOS): **the compilers shipped with both systems cannot build Skia** (NFSChina ships clang 11.0.1 and gcc 10.2.1; UOS ships gcc older than 11), so users must install **clang 12+ (recommended) or gcc 11+** themselves. In addition, **the CMake shipped with both systems is older than 3.24** (NFSChina ships 3.18.4, and UOS also misses the 3.24+ requirement), so you **must install a newer CMake manually (3.25 or newer is recommended); otherwise configuration fails immediately with `CMake 3.24 or higher is required` and the build cannot proceed**. Put the new compiler's and CMake's `bin` directories first in `PATH`; `build.py doctor` prints the CMake version and the Skia toolchain actually in use.

### Linux System Dependencies

Linux also needs distribution-provided development packages for X11, fonts, OpenGL/EGL, DBus/ibus and so on. Package names differ between distributions, and a wrong or missing package usually shows up at the CMake stage as `Could not find X11`, `Could not find Freetype` or `Could not find Fontconfig`. Per-distribution install commands, the required package list and verification steps are in a separate document: [build/docs/linux-dependencies.en.md](build/docs/linux-dependencies.en.md). The commands come from the repository's build documentation and cover Ubuntu, Debian, Fedora, openSUSE, OpenEuler, OpenKylin, UbuntuKylin, Zhongke Fangde and UnionTech UOS; apart from Ubuntu they have not been tested one by one, and the document states the verification scope.

### Platform Verification Status

The table records only results for which evidence exists in the repository; combinations without a verification record are never described as "supported". You are welcome to post verification reports for your platform in [Issues](https://github.com/rhett-lee/nim_duilib/issues).

| Platform / arch | Verification environment | Status |
| :--- | :--- | :--- |
| Windows 7 x64 | manual test on physical hardware (CEF 109) | verified |
| Windows 10/11 x64 | VS 2022 17.14 (MSVC 14.44), VS 2026, CMake 4.3, Python 3.14; MSYS2, llvm-mingw and x86 also tested | verified |
| Windows arm64 | VS 2022 cross toolchain; build, DLL mode and packaging | build/packaging verified; no arm64 machine available, so startup not verified |
| macOS x64 | AppleClang 21, CMake 4.0.2, Python 3.13 | verified |
| macOS arm64 | no arm64 machine (not scheduled) | not verified |
| Linux x64 | VMware virtual machine, CMake 3.31, gcc (clang also tested) | verified; distributions other than Ubuntu pending confirmation |
| FreeBSD x64 | FreeBSD virtual machine, system clang | verified |

Items still marked **pending confirmation**: Linux arm64, macOS arm64, actual verification on Linux distributions other than Ubuntu, and the minimum macOS version. Detailed cases, commands and results are in [build/testing/docs/test-matrix.md](build/testing/docs/test-matrix.md) (Chinese).

## Building and Running per Platform

### Windows (verified: Windows 10/11 x64 + VS 2022/VS 2026)

Prerequisites: Visual Studio 2022 or 2026 with the "Desktop development with C++" workload and the Windows 11 SDK 10.0.26100.0 or newer, Git 2.44+ and Python 3.8+ (with `python3` available on the command line). The repository path must not contain spaces; Skia uses clang from the LLVM bundled with VS or LLVM 21.x installed into `C:\LLVM`.

```bat
git clone https://github.com/rhett-lee/nim_duilib.git
cd nim_duilib
python3 build/build.py doctor
python3 build/build.py
bin\basic.exe
```

- The first build prepares dependencies and then compiles. On success the log ends with `[OK] build finished`; on failure it ends with `[ERROR] build failed` and points to the compiler output above.
- Output: example programs in `bin\` (same name for Debug/Release), static libraries in `lib\x64\Release`, build tree in `out\x64\Release`. If `bin\basic.exe` opens its window, the toolchain, dependencies and runtime resources are all in place.

### Linux / macOS / FreeBSD

Prerequisites: the compiler, CMake, Ninja, Git and Python 3.8+ as described above; on Linux also install the system development packages listed in [build/docs/linux-dependencies.en.md](build/docs/linux-dependencies.en.md).

```bash
git clone https://github.com/rhett-lee/nim_duilib.git
cd nim_duilib
python3 build/build.py doctor
python3 build/build.py
./bin/basic            # on macOS: open bin/basic.app
```

- On macOS, `basic` is built as `bin/basic.app` by default; the example C++ code needs no changes.
- A successful build looks the same as on Windows: the log ends with `[OK] build finished`, and `bin/basic` (or `bin/basic.app`) starts.
- If the CMake configure step cannot find X11 or font packages, install them as described in [build/docs/linux-dependencies.en.md](build/docs/linux-dependencies.en.md); if the Skia build cannot find `gn`/`ninja`/`clang`, install the corresponding build tools.

### Common Build and Run Commands

All commands run from the repository root, and one invocation builds one architecture plus one configuration; run twice for Debug and Release. Windows and Unix use the same `python3 build/build.py` command.

| Goal | Command |
| :--- | :--- |
| Environment check | `python3 build/build.py doctor` |
| Build Release (library + examples) | `python3 build/build.py` |
| Build Debug | `python3 build/build.py --config Debug` |
| Prepare dependencies only (Skia/SDL3/CEF) | `python3 build/build.py deps` |
| Print dependency build commands only | `python3 build/build.py deps --dry-run` (prints Skia's `gn gen`/`ninja` and SDL3's configure/build/install commands, useful for manual reproduction and troubleshooting) |
| Library only | `python3 build/build.py build --no-examples --target duilib` |
| Run unit tests | `python3 build/build.py test` |
| Build an SDK package | `python3 build/build.py pack --with-cef` (add `--with-examples` for examples) |
| Clean the build tree | `python3 build/build.py clean` (`clean --deps` cleans dependencies too) |
| Enable SDL3 (Windows) | `python3 build/build.py --sdl` |
| Dynamic runtime | `python3 build/build.py --md` |
| DLL mode (Windows MSVC only) | `python3 build/build.py --dll` (implicit `--md`; output `bin/duilib*.dll` + `lib/<arch>/<Config>/duilib.lib` import library) |
| Select architecture | `python3 build/build.py --arch arm64` |
| Use CEF 109 (Windows 7) | `python3 build/build.py --cef-version 109` |
| Offline build | `python3 build/build.py --offline` |
| Full parameter reference | [build/docs/build-reference.en.md](build/docs/build-reference.en.md) |

### Using the Visual Studio Solution

If your team wants to debug in the Visual Studio IDE, the solutions still work, but they do not prepare dependencies automatically, so run dependency preparation once first:

```bat
python3 build/build.py deps
```

To enable SDL (set `SDLEnabled` to `1` in
`msvc/PropertySheets/SDLSettings.props`), also install the SDL3 variant for each
configuration you build:

```bat
python3 build/build.py deps --sdl --config Release
python3 build/build.py deps --sdl --config Debug
```

Static (non-DLL) mode links `SDL3-static.lib` and neither copies nor requires
`SDL3.dll` at runtime; DLL mode needs `deps --sdl --dll --config <Config>` and an
existing `duilib_dll.flag`. When the variant is missing, the build reports the
expected path and the preparation command before compiling; see section 7 of
[msvc/PropertySheets/README.en.md](msvc/PropertySheets/README.en.md).

Then open `build/examples.sln` and build (use `build/examples_no_cef.sln` when CEF is not needed). Debug output from the solution carries a `_d` suffix (such as `basic_d.exe`), which differs from the `bin\basic.exe` produced by `build.py`; the intermediate directories are independent as well (the solution uses `build/build_temp`, the command-line entry uses `out/<arch>/<Config>`).

### DLL Mode (Windows MSVC only)

The default build produces a static library. To turn the UI library into a dynamically loaded component, shrink the main executable, or share one library between several programs, use `--dll` on Windows MSVC:

```bat
python3 build/build.py --dll --config Release
```

- `--dll` implicitly enables `--md` (/MD, /MDd) and switches Skia to the matching `.md`/`.mdd` variants; `deps` prepares them automatically, with no manual step.
- Expected output: `bin/duilib.dll` (`bin/duilib_d.dll` for Debug, `duilib32*.dll` on x86) plus the import library `lib/<arch>/<Config>/duilib.lib`; example programs link only the import library. The success log also ends with `[OK] build finished`.
- Release packaging must ship `bin/duilib*.dll` together with the executable; the typical symptom of a missing DLL is "duilib.dll not found" at program startup.
- This mode supports Windows + MSVC only; Linux/macOS/FreeBSD still build static libraries. `--dll` does not enable SDL as a side effect; add `--sdl` when needed.
- When packaging, `pack.py` collects `bin/duilib*.dll` automatically and appends `-dll` to the package name; switching between DLL and static mode cleans the build directory automatically so old artifacts are never mixed in.

## Key Features

The following capabilities cover the most common desktop client needs; most of them can be verified directly in the example programs.

- **XML-driven layout**: UI structure and business logic are separated, so adjusting a layout or re-skinning only requires editing XML instead of reorganizing C++ code.
- **Rich controls and containers**: basic controls, virtual lists, trees, menus, property grids, tab pages and more, plus support for custom controls and custom containers.
- **Skia windowless rendering**: most controls do not depend on native window handles, and the backend can draw on CPU or GPU, keeping complex UIs smooth.
- **Event driven**: callbacks can be bound in C++, or event handlers configured directly in XML, keeping interaction logic centralized and readable.
- **Image formats**: SVG/PNG/GIF/JPG/BMP/APNG/WEBP/ICO.
- **Animation formats**: GIF, APNG, WEBP, Lottie JSON, PAG (off by default).
- **Multi-language, dynamic skinning, light/dark themes and accent colors**: strings and colors are managed centrally, and switching language or theme needs no restart.
- **Window shadows**: rounded and square shadows, plus system shadows on Windows and macOS.
- **DPI awareness**: Unaware, SystemAware, PerMonitorAware and PerMonitorAware_V2 (Windows).
- **Web controls**: CEF (Windows/Linux/macOS) and WebView2 (Windows only).

## AI-Assisted Development

The repository ships three AI configurations—Claude, WorkBuddy and TRAE—with the same skill content, only loaded differently; an AI can generate windows, XML layouts, event handlers, themes and resource packs that follow this project's conventions without being fed the documentation first. For Claude, run `.claude/register.bat` (Windows) or `bash .claude/register.sh` (Linux/macOS) to register the skills, then run `/nim-init` in any project; WorkBuddy and TRAE project-level skills need no registration script and trigger by intent. The three guides are [CLAUDE.md](CLAUDE.md), [WORKBUDDY.md](WORKBUDDY.md) and [TRAE.md](TRAE.md), and the reference manual is [.claude/docs/nim-duilib-llm-reference.md](.claude/docs/nim-duilib-llm-reference.md).

## Why nim_duilib

| Option | Typical scenario | Strengths | Trade-offs |
| :--- | :--- | :--- | :--- |
| **nim_duilib** (this project) | Native window capabilities plus deep UI customization across Windows/Linux/macOS | XML + Skia, 50+ new controls, CEF/WebView2, DPI/i18n/theming, one codebase for four platforms | The first build compiles Skia (about 10 GB of disk); no visual designer; a small community |
| Classic duilib / NIM_Duilib_Framework | Windows-only maintenance of legacy projects | Plenty of samples and articles, small footprint, quick to start | Mostly GDI rendering and no cross-platform support; APIs and XML differ from this project, so migration needs a checklist |
| Qt | Large commercial desktop applications that need a mature IDE, widgets and commercial support | Complete widget set, mature toolchain and ecosystem, commercial support | LGPL/commercial licensing constraints and a large footprint; migrating from duilib means rewriting the UI layer |
| Dear ImGui | Tool panels, debug UIs and immediate-mode interaction | Extremely light, quick to learn, renderer-agnostic | Not a complete desktop UI framework (no native windows, tray or web controls); weaker for complex layouts and long-form text |
| Electron / web stack | Web teams delivering cross-platform applications quickly | Mature front-end ecosystem, consistent cross-platform behavior | Large size and memory usage, non-native experience, weaker system integration |

## Positioning and Scope

Confirming up front what the library covers, and what still needs extra work, avoids rework after the technology choice.

**Positioning**: a C++ UI library for desktop clients. It fits desktop applications that need deep UI customization while covering Windows/Linux/macOS, and projects migrating from duilib / NIM_Duilib_Framework. It provides the *UI layer*: windows, layouts, controls, rendering, resources and events; networking, storage and business logic remain in your own code or third-party libraries.

**Scope** (the points that matter most when getting started):

- **Rendering**: Skia is the required backend for vector drawing, text and animation. The build script prepares and compiles it automatically from the [version manifest](cmake/third_party_versions.json), so no manual build is needed; if that step fails it is usually a network or toolchain issue, and `doctor` points out which item is missing.
- **Development workflow**: XML + C++ is the primary approach; the repository ships no visual designer. Bundled Claude, WorkBuddy and TRAE AI skills (same content) can help generate UI code; see [AI-Assisted Development](#ai-assisted-development).
- **Platform-specific features**: WebView2 is Windows only; "independent DPI settings" is Windows only; system window shadows are Windows/macOS only.
- **CEF**: enabled by default on Windows/Linux/macOS; not supported on FreeBSD or MinGW. Version 156 is the default (requires Windows 10+); to run web controls on Windows 7, build with `--cef-version 109`.
- **Animation**: GIF/APNG/WebP/Lottie work out of the box; PAG is disabled by default and can only be enabled on Windows with the MSVC solution (libpag must be compiled yourself).
- **SDL3**: off by default on Windows (enable with `--sdl`), mandatory on Linux/macOS/FreeBSD for window management and input.
- **Runtime library**: static runtime (/MT, /MTd) is the Windows default; add `--md` for the dynamic runtime (/MD, /MDd).
- **DLL mode**: with `--dll` on Windows MSVC the library is built as a dynamic library, producing `bin/duilib.dll` (`bin/duilib_d.dll` for Debug, `duilib32*.dll` on x86) with the import library at `lib/<arch>/<Config>/duilib.lib`. It suits dynamic loading, smaller executables, or sharing one library between several programs; a program can use either the static library or the DLL, and the DLL must be shipped with it.

## Learning Path for Newcomers

1. Follow [Quick Start](#quick-start) to run `basic`, confirming the toolchain, dependencies and resources work.
2. Write your first window: Windows + VS users read [Getting-Started.en.md](docs/Getting-Started.en.md); CMake users (Windows/Linux/macOS/FreeBSD) read [Getting-Started-CMake.en.md](docs/Getting-Started-CMake.en.md) (SDK integration details are in [Release-Deployment.en.md](docs/Release-Deployment.en.md)).
3. Learn XML layouts and controls: [Windows](docs/Window.en.md), [containers/layouts](docs/Box.en.md), [controls](docs/Control.en.md), [events](docs/Events.en.md).
4. Compare with [examples/](examples) for a similar scenario and adapt it to your UI.
5. See [Packaging and Release](#packaging-and-release) when you are ready to ship.

### Next Step: Create Your First Application

`examples/basic` is the minimal template: one window XML plus a small C++ entry point. Pick the path that fits:

**Path A: learn from basic (fastest)**

- Read the entry code, window XML and `bin/resources` references in [examples/basic](examples/basic).
- Reuse the "load XML → create window → message loop" structure in your own project; copy the UI resources from `bin/resources/` in the repository or from the SDK's `resources/`, then modify them.

**Path B: integrate into a real project (recommended)**

1. Generate an SDK package: `python3 build/build.py pack --with-cef` (drop the option when CEF is not needed); the artifact lands under `dist/`.
2. Install it as described in [Release-Deployment.en.md](docs/Release-Deployment.en.md):
   - CMake project: `find_package(nim_duilib CONFIG REQUIRED)` and link `nim_duilib::duilib`;
   - Windows + VS: import `<SDK root>\msvc\nim_duilib.targets` at the end of the `.vcxproj`.
3. Minimal project structure:

| File/directory | Purpose |
| :--- | :--- |
| `CMakeLists.txt` or `.vcxproj` | Integrates the SDK and enables C++20 |
| `main.cpp` | Entry point: creates the main window and runs the message loop |
| `MainForm.xml` | Window structure and styles |
| `resources/` | Skins, languages and images; start from the copy shipped with the SDK |
| Runtime directory | Windows needs `resources/`, the CEF directory, `WebView2Loader.dll`, and `duilib*.dll` (DLL mode) |

Minimal CMake snippet (full details in [Release-Deployment.en.md](docs/Release-Deployment.en.md)):

```cmake
find_package(nim_duilib CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE nim_duilib::duilib)
nim_duilib_copy_runtime(my_app RESOURCES)
```

If your project already uses vcpkg or Conan, you do not need to maintain an SDK folder
by hand: follow [Using nim_duilib via vcpkg / Conan](docs/Package-Manager-Usage.en.md)
(on Windows mind the `/MT` constraint: static triplet or
`-s compiler.runtime=static`).

## Cross-Platform Development Notes

The same XML + C++ builds for four platforms, but handle these differences up front:

- **Case-sensitive resource paths**: Linux/macOS/FreeBSD are case-sensitive, so image and font paths in XML must match the on-disk names exactly.
- **Source encoding**: keep sources and XML in UTF-8; MSVC projects need `/utf-8` (the repository's CMake build already sets it).
- **Fonts**: Linux needs fontconfig and a CJK font, otherwise text does not render (see [linux-dependencies.en.md](build/docs/linux-dependencies.en.md)).
- **Window engine**: Linux/macOS/FreeBSD always use SDL3 for window management and input; Windows has it off by default and enables it with `--sdl`.
- **CEF runtime directory**: `bin/libcef_win/<arch>` on Windows, `bin/libcef_linux` on Linux, and the App Bundle on macOS.
- **Platform-specific features**: WebView2 and "independent DPI settings" are Windows only; system window shadows are Windows/macOS only.
- **Path handling**: use the library's path utilities or `std::filesystem`, never hard-code `\`; test paths containing Chinese characters and spaces.
- **macOS artifact form**: examples build as `bin/<name>.app` by default; before releasing, check resources and Frameworks as described in [macos-app-bundle.en.md](build/docs/macos-app-bundle.en.md).

## Directory Layout

Understanding the layout helps locate sources and documents quickly; the generated directories (`out/`, `lib/`, `dist/`) can be deleted at any time and restored by rebuilding.

| Directory | Description |
| :--- | :--- |
| `duilib/` | Library sources, split by module: `Core`, `Control`, `Box`, `Layout`, `Render`, `RenderSkia`, `Image`, `Animation`, `CEFControl`, `WebView2`, `Utils`, `third_party` |
| `examples/` | Several ready-to-run examples covering basic windows, control demos, rendering, layouts and WebView; the list is in [docs/Examples.en.md](docs/Examples.en.md) |
| `bin/` | Output directory for example programs, including the `resources/` skins and language resources and the CEF runtime (after building) |
| `docs/` | Documents and screenshots for controls, layouts, events and deployment; index in [docs/Summary.en.md](docs/Summary.en.md) |
| `build/` | Unified build entry `build.py`, packaging and release scripts, VS solutions; user-facing documents live in `build/docs/`, test scripts and internal regression documents in `build/testing/` ([build reference](build/docs/build-reference.en.md), [Linux system dependencies](build/docs/linux-dependencies.en.md), [artifact layout](build/docs/artifact-layout.en.md), [platform test matrix](build/testing/docs/test-matrix.md)) |
| `cmake/` | Shared CMake modules and the third-party version manifest |
| `msvc/` | Windows manifest files and shared VS project settings (such as the libpag switch) |
| `packaging/` | SDK integration layer (CMake package and MSVC props/targets) |
| `licenses/` | License files of third-party components |
| `out/<arch>/<Config>` | Build tree (generated) |
| `lib/<arch>/<Config>` | Library output (generated) |
| `dist/<version>` | Release packages (generated by `pack`) |
| `.claude/` | Claude AI skill definitions and registration scripts |
| `.workbuddy/` | WorkBuddy project-level AI skills (same source as `.claude`) |
| `.trae/` | TRAE project-level AI skills (same source as `.claude`) |

## Packaging and Release

`pack` produces distributable SDK packages (the root CMake project has no `install()` target):

```bash
python3 build/build.py pack                    # Release SDK
python3 build/build.py pack --config Debug     # Debug SDK (package name ends with -debug)
python3 build/build.py pack --with-cef         # include the CEF runtime
python3 build/build.py pack --with-examples    # include the example programs
python3 build/build.py pack --out-dir dist     # custom output directory (defaults to dist)
```

- Output: an archive under `dist/` named `nim_duilib-<version>-<system>-<arch>[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug].zip`; publishing through `build/release.py package` writes to `dist/<version>/`. The released assets are solid `.7z` archives (roughly half the zip size): `build/release.py flow` converts them after verification, deletes the zips and generates `SHA256SUMS.txt` from the 7z files.
- Package contents: `include/duilib/`, `lib/` (flat layout; architecture and configuration are encoded in the package name), `bin/` (runtime DLLs and `bin/resources/`), `msvc/` (Windows MSVC integration layer), `lib/cmake/nim_duilib/`, `docs/`, `LICENSES/`, `VERSION`, `MANIFEST.txt` and `SHA256SUMS`. When distributing the SDK, `LICENSES/` and the third-party notices must be kept.
- Verification: unzip, build a minimal project as described in [Release-Deployment.en.md](docs/Release-Deployment.en.md), and run it; packages with examples can run the programs under `bin/` directly.
- CEF: building and packaging must use the same CEF version (156 by default, `--cef-version 109` for Windows 7); `--with-examples` without `--with-cef` skips the CEF examples automatically.

Runtime files required when shipping an application:

| File/directory | When it is needed |
| :--- | :--- |
| Application executable | Always |
| `resources/` | Always (XML skins, languages, images), unless the application ships a complete theme |
| `bin/libcef_win/<arch>` or `bin/libcef_linux` | When using CEF (macOS ships it inside the `.app`) |
| `WebView2Loader.dll` | When using WebView2 (Windows only) |
| `duilib*.dll` | In DLL mode |
| VC++ runtime | Not needed with the default static runtime (/MT); required when using `--md` |
| Fonts | Linux uses system fonts; do not bundle |

Full parameters, package structure and platform differences are in the "packaging" chapter of [build/docs/build-reference.en.md](build/docs/build-reference.en.md) and in [Release-Deployment.en.md](docs/Release-Deployment.en.md).

## Advanced Usage

Browse by task:

**Writing the UI**

- First window: [examples/basic](examples/basic) is the minimal project; the step-by-step tutorial is in [docs/Getting-Started.en.md](docs/Getting-Started.en.md) (it uses the VS solution, so take `python3 build/build.py deps` as the dependency-preparation command and [Quick Start](#quick-start) as the build entry); CMake users can follow [docs/Getting-Started-CMake.en.md](docs/Getting-Started-CMake.en.md).
- UI development documents: [Windows](docs/Window.en.md), [containers/layouts](docs/Box.en.md), [controls](docs/Control.en.md), [menus](docs/Menu.en.md), [global styles](docs/Global.en.md), [events](docs/Events.en.md), [XML nodes](docs/XmlNode.en.md), [XML events](docs/XmlEvents.en.md), [XML editing helper tools](docs/XmlTools.en.md) (parse error locations, static checks, editor completion and validation).

**Built-in dialogs and notifications**

- [MessageBoxWnd](docs/MessageBox.en.md), [ToastWnd](docs/Toast.en.md), [SystemNotification](docs/SystemNotification.en.md).

**Web controls**

- [CEF control](docs/CEF.en.md), [WebView2 example](examples/WebView2); running CEF examples requires the matching runtime directory: `bin/libcef_win/<arch>` on Windows, `bin/libcef_linux` on Linux, and the App Bundle on macOS (see [build/docs/macos-app-bundle.en.md](build/docs/macos-app-bundle.en.md)).

**Integration, build and release**

- Full parameters in [build/docs/build-reference.en.md](build/docs/build-reference.en.md); dependency directories and release packaging in [build/README.en.md](build/README.en.md).
- SDK integration: [Release-Deployment.en.md](docs/Release-Deployment.en.md), [cmake/README.en.md](cmake/README.en.md) (CMake package integration and troubleshooting).
- macOS App Bundle: [build/docs/macos-app-bundle.en.md](build/docs/macos-app-bundle.en.md).

**Other**

- Enabling PAG: Windows + the MSVC solution only. Set `LibPagEnabled` to `1` in [msvc/PropertySheets/LibPagSettings.props](msvc/PropertySheets/LibPagSettings.props) and build libpag as described in [libpag-build.md](duilib/third_party/libpag/windows/libpag-build.md) (Chinese); CMake builds do not include PAG.
- AI-assisted development: see [AI-Assisted Development](#ai-assisted-development); start with `/nim-duilib-create-window`, `/nim-duilib-xml-layout`, `/nim-duilib-add-control`, `/nim-duilib-event-handler`, `/nim-duilib-theme` and `/nim-duilib-resource-pack`.
- Change history: [CHANGELOG.en.md](CHANGELOG.en.md).

## FAQ

The table lists the most common symptoms and their fixes; for anything else, the output of `doctor` and the troubleshooting section of [build/docs/build-reference.en.md](build/docs/build-reference.en.md) usually pinpoint the failing step.

| Symptom | Fix |
| :--- | :--- |
| First build is very slow / fails while downloading | The first build compiles Skia and downloads CEF; with an existing cache or local archive use `--offline` or `--cef-archive <file>` |
| The build stops with a disk-space error | Reserve at least 10 GB of free space; use `--deps-root <dir>` to place dependencies on another disk |
| `doctor` reports that Visual Studio is missing | Install the C++ desktop workload of VS 2022 or 2026; when several versions coexist, select one explicitly with `--vs-version 17` (or `18`) |
| CMake version too old | Upgrade to 3.24+ (3.25+ recommended); the CMake shipped with NFSChina/UOS is older than 3.24 and must be installed manually |
| Skia fails with unknown target CPU 'x86-64-v3' / bad value 'x86-64-v3' | Compiler too old: install clang 12+ (recommended) or gcc 11+; the compilers bundled with NFSChina/UOS are not sufficient |
| `python3` command not found | Install Python 3 and make sure `python3` is on PATH; see the Windows note in [Quick Start](#quick-start) |
| `bin/` still holds old examples after switching Debug/Release | `build.py` removes the examples of the other configuration automatically; when invoking CMake by hand, clean `bin/` yourself |
| CEF examples do not run | Check that the runtime directory exists: `bin/libcef_win/<arch>` on Windows (`bin/libcef_win_109/<arch>` for CEF 109), `bin/libcef_linux` on Linux, and the App Bundle on macOS (see [build/docs/macos-app-bundle.en.md](build/docs/macos-app-bundle.en.md)); package with `pack --with-cef`, and keep the CEF version used for building and packaging identical |
| No text on Linux | Install fontconfig and a CJK font, see [build/docs/linux-dependencies.en.md](build/docs/linux-dependencies.en.md) |
| WebView2 example fails to start | Check that `bin/WebView2Loader.dll` was generated; see the FAQ in [cmake/README.en.md](cmake/README.en.md) |
| Don't know how to create your own project | See [Next Step: Create Your First Application](#next-step-create-your-first-application); for a real project integrate the SDK as described in [Release-Deployment.en.md](docs/Release-Deployment.en.md) |
| Unsure which files to ship after packaging | See the runtime file list in [Packaging and Release](#packaging-and-release) |
| Other build problems | [build/docs/build-reference.en.md §10 Troubleshooting](build/docs/build-reference.en.md) |

## Community and Contributing

- **Questions and discussions**: usage, selection and experience sharing go to [Discussions](https://github.com/rhett-lee/nim_duilib/discussions); reproducible defects and concrete feature requests go to [Issues](https://github.com/rhett-lee/nim_duilib/issues), where the repository provides a [bug report](.github/ISSUE_TEMPLATE/bug_report.md) and a [feature request](.github/ISSUE_TEMPLATE/feature_request.md) template (Chinese).
- **Contributing code**: read [CONTRIBUTING.en.md](CONTRIBUTING.en.md) first. Target the `develop` branch; before submitting, run `python3 build/build.py test` and make sure at least one platform builds Release successfully; keep documentation in pairs (`X.md` / `X.en.md`) when adding or changing docs. The PR checklist is in the [PR template](.github/pull_request_template.md) (Chinese).
- **Code of conduct**: all project spaces follow [CODE_OF_CONDUCT.en.md](CODE_OF_CONDUCT.en.md); report unacceptable behavior privately to the maintainers.
- **Security**: report vulnerabilities privately as described in [SECURITY.en.md](SECURITY.en.md), never in a public issue.
- **Platform verification**: macOS arm64, Linux arm64 and distributions other than Ubuntu still have no full verification record (see [Platform Verification Status](#platform-verification-status)). If the build or the examples work in your environment, post the platform, compiler/version, build command and results in Issues so the documentation can be updated accordingly.
- **Contributors**: thanks to all [contributors](https://github.com/rhett-lee/nim_duilib/graphs/contributors); the commit history and each person's changes are visible on that page.
- **Current development plan**: enrich controls and features; keep testing and improving the SDL3-based cross-platform window engine (X11, XWayland and pure Wayland are all supported, with no known issues); fix defects.
- **License**: this project uses the MIT license, see [LICENSE](LICENSE). Keep the copyright notice and license text when distributing derived programs.
- **Third-party components**: overview in [THIRD-PARTY-NOTICES.en.md](THIRD-PARTY-NOTICES.en.md), per-component licenses in [licenses/](licenses); SDK packages contain `LICENSES/`, which must be kept when the SDK is distributed.

## Differences from Upstream duilib / NIM_Duilib_Framework

This project systematically reworked NIM_Duilib_Framework: code split by functional module, XML parsing replaced with pugixml, the base library dependency removed, Skia and SDL3 integrated, the layout system rewritten, and 50+ controls/containers added. As a result, APIs, XML attributes and control behavior may differ from upstream, and upstream documentation cannot be used as documentation for this project; when migrating from upstream, check the list first.

The complete list of differences (a dozen overall improvements, twenty-odd feature refinements, 50+ new controls/containers, performance optimizations, example programs and documentation) and links to the upstream projects are in [docs/Differences.en.md](docs/Differences.en.md). Control attributes and usage are documented in [docs/Control.en.md](docs/Control.en.md).
