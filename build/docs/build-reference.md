# 编译参考手册

> 导航：[build 文档索引](../README.md)

本文是 nim_duilib 的唯一编译参考手册，适用于命令行构建、依赖准备、出包与环境排查。
旧的分平台构建脚本（`build_duilib_all_in_one.*`、`msvc_build.*`、`linux_build.sh` 等）
已于 2026-10-29 删除（四个平台均验证过新入口），统一使用 `python3 build/build.py`。

英文版：[build-reference.en.md](build-reference.en.md)

## 1. 环境要求

| 项目 | 要求 |
| :--- | :--- |
| CMake | 3.24 及以上（根工程使用 CMakePresets）；单独配置 `duilib/` 子工程时要求 3.19 及以上（解析构建消息目录用 `string(JSON)`） |
| Python | **Python 3.8+（必需）**；Skia 的构建脚本固定调用 `python3`，`python` / `py -3` 不能替代。Windows 上没有 `python3` 时，复制 `python.exe` 为 `python3.exe`，并关闭“设置 → 应用 → 高级应用设置 → 应用执行别名”中的 python 别名 |
| Git | 用于获取依赖源码，建议 2.44 或更新版本 |
| Ninja | Windows 由 Visual Studio 自带（未安装该可选组件时自动使用补丁归档自带的 `bin/ninja.exe`，见第 5 节）；其他平台用包管理器安装 |
| Windows | Visual Studio 2022 及以上（含 C++ 工作负载），或 MSYS2 / MinGW-w64 |
| Windows SDK | 10.0.26100.0（Windows 11 SDK）或更新版本；默认启用 CEF 时必需，只安装 Windows 10 SDK 会导致 CEF 相关模块编译失败，不用 CEF 时可加 `--no-cef` |
| Linux | gcc 10+ 或 clang 12+，以及 X11/字体等开发包 |
| macOS | Xcode 命令行工具 13.5+（首次执行 `xcode-select --install`），Homebrew 安装 cmake/ninja，并从源码编译 `gn`（Skia 构建需要） |
| FreeBSD | clang、cmake、ninja、gn、fontconfig、freetype2、libX11、mesa-libs |

### Windows 环境准备要点

1. **Visual Studio**：安装 VS 2022 或 2026，勾选“使用 C++ 的桌面开发”；默认启用 CEF 时还要安装 **Windows 11 SDK 10.0.26100.0 或更新版本**（只装 Windows 10 SDK 会在 CEF 相关模块编译时报错）。不需要 CEF 时可用 `--no-cef`。
2. **LLVM/clang**：Skia 在 Windows 上使用 clang 编译。`build.py` 按 `-DDUILIB_LLVM_ROOT` → `LLVM_ROOT` 环境变量 → `C:/LLVM` → `Program Files/LLVM` → Visual Studio 自带 LLVM 的顺序探测；安装 VS 时勾选“适用于 Windows 的 C++ Clang 工具”，或单独安装 LLVM 21.x 到 `C:\LLVM`（安装路径不能含空格）。
3. **python3**：Skia 构建脚本固定调用 `python3`。Windows 上没有该命令时，复制 `python.exe` 为 `python3.exe`，并关闭“设置 → 应用 → 高级应用设置 → 应用执行别名”中的 `python.exe` / `python3.exe` 别名，否则可能启动微软商店的占位程序。
4. **路径**：仓库目录、`--deps-root`、`--build-dir`、LLVM 安装目录都不要包含空格；Skia 的 gn/ninja 构建脚本对空格敏感，路径含空格会直接编译失败。
5. **Git**：建议 2.44 或更新版本，确保 `git --version` 在 cmd/PowerShell 中可用。

### 编译器与 CMake 版本要求

| 用途 | 最低版本 | 说明 |
| :--- | :--- | :--- |
| 主工程（Linux/macOS/FreeBSD） | gcc 10+ 或 clang 12+ | 配置阶段由 preflight 校验 |
| 编译 Skia（Linux/macOS/FreeBSD） | clang 12+ 或 gcc 11+ | Skia 的 `ml3`/`ml4` 目标固定使用 `-march=x86-64-v3` / `x86-64-v4`，只有 clang 12+ / gcc 11+ 认识这组取值；工具链优先用 clang，clang 低于 12 时回退 gcc，两者都过旧时配置阶段直接报错 |
| CMake | 3.24+（CMakePresets 为 version 6，需 3.25+） | 根工程由 `build.py` 通过 `cmake --preset` 配置 |

国产系统注意（中科方德 / 统信 UOS）：这两个系统**自带的编译器都不满足 Skia 的编译要求**（中科方德自带 clang 11.0.1、gcc 10.2.1；统信 UOS 自带 gcc 低于 11），必须由用户自行安装 **clang 12+（推荐）或 gcc 11+**。另外**这两个系统自带的 CMake 版本也低于 3.24**（中科方德为 3.18.4，统信 UOS 同样不满足 3.24+），**必须手工安装新版 CMake（建议 3.25 或更新版本），否则配置阶段会直接报 `CMake 3.24 or higher is required`，无法编译通过**。安装后请把新编译器和 CMake 的 `bin` 目录放到 `PATH` 最前面，`build.py doctor` 会显示实际使用的 CMake 版本与 Skia 工具链。

Python 3.8+ 缺失时 `build.py` 会直接报错并给出安装提示，不提供绕过 Python 的构建
路径。Skia 的构建脚本固定调用 `python3`；若 PATH 中只有 `python` / `py -3` 而没有
`python3`，预检会给出告警，并在实际编译 Skia 前报错终止。

本文命令统一写作 `python3 build/build.py`：Windows 与 Unix 使用同一形式，参数与
子命令完全一致。macOS/Linux/FreeBSD 通常只提供 `python3`；Windows 上没有 `python3`
命令时的替代写法见根 README 的「为什么统一使用 `python3 build/build.py`」。由于
Skia 的构建脚本固定调用 `python3`，各平台都必须保证 `python3` 在 PATH 中。

## 2. 快速开始

```bash
python3 build/build.py                  # Release：自动准备依赖 + 编译库与示例
python3 build/build.py --config Debug   # Debug（独立构建目录）
python3 build/build.py doctor           # 环境自检（无副作用）
python3 build/build.py pack --with-cef  # 出 SDK 包
```

Windows 与 Unix 使用同一条命令；Windows 上没有 `python3` 时可改用 `py -3` 或指向
Python 3 的 `python`（例如 `py -3 build\build.py`），详见根 README 的
「为什么统一使用 `python3 build/build.py`」。

构建目录固定为 `out/<arch>/<Config>`（例如 `out/x64/Debug`），与 `build/` 平级，
不写入 `build/build_temp`。可执行文件与运行时资源始终输出到仓库根 `bin/`，
库文件输出到 `lib/<arch>/<Config>/`（Unix 为 `lib/<Config>/`）。

## 3. 子命令

| 命令 | 说明 |
| :--- | :--- |
| `build.py`（默认） | 等价于 `build.py build`：先确保依赖就绪，再编译一个配置 |
| `build.py deps` | 只准备当前配置所需的 Skia / SDL3 / CEF |
| `build.py build` | 编译一个配置；默认先准备依赖，`--no-deps` 跳过 |
| `build.py test` | 运行 `build/` 下的标准库 unittest（含 CMake 规则用例、一次真实 configure 冒烟，以及文档一致性检查：Markdown 相对链接与 `docs/` 中英成对）；PATH 上没有 cmake 时自动使用 `DUILIB_CMAKE_EXECUTABLE` 或 VS 自带 CMake |
| `build.py pack` | 调用 `pack.py` 出 SDK 包 |
| `build.py doctor` | 环境自检：工具链、版本清单、依赖目录、根工程预检（含编译器、`gn`）、Skia 仓库可达性（单次 HEAD 探测）与依赖目录剩余空间（含 Skia 补丁归档的 SHA-256 校验） |
| `build.py clean` | 清理构建树；`--deps` 同时清理依赖产物 |

一次调用只构建一个架构 + 一个配置。需要 Debug 与 Release 时调用两次：

```bash
python3 build/build.py --config Debug
python3 build/build.py --config Release
```

Debug 与 Release 的示例输出同名，都写在共享的 `bin/`，而目标文件按配置分开存放。
切换配置时 `build.py` 会先删除另一种配置的示例产物及其
`bin/.build-config/<目标>` 标记，强制当前配置重新链接；否则 Ninja 会因 `bin/`
中的文件比本配置的目标文件新而跳过链接（`ninja: no work to do`）。

## 4. 常用参数

| 参数 | 说明 |
| :--- | :--- |
| `--config Release\|Debug` | 构建配置，默认 `Release`；不提供 `--debug` 别名 |
| `--arch auto\|x86\|x64\|arm64` | 目标架构，默认主机架构；Windows + Ninja 交叉编译 arm64 时必须显式指定 |
| `--lang auto\|zh_CN\|en` | 交互语言，默认跟随系统；也读取环境变量 `DUILIB_LANG`，重复给出时以最后一个为准。`build.py pack` 调用的 `pack.py` 会收到同一个语言，子进程输出与本进程一致。全部文案集中在 [cmake/i18n/messages.json](../../cmake/i18n/messages.json)，维护方式见 [cmake/README.md](../../cmake/README.md) 的「构建消息目录」 |
| `--build-dir <dir>` | 覆盖构建目录，允许放到仓库外 |
| `--deps-root <dir>` | 依赖源码/安装根目录，默认仓库同级目录（与 `nim_duilib` 平级）；Skia、SDL3、CEF 都安装到这里。相对路径按当前目录解析，且 `build.py pack` 会原样转给 `pack.py` |
| `--jobs N` | 并行编译任务数，默认 CPU 逻辑核心数 |
| `--offline` | 只使用已缓存的依赖源码/归档，不联网 |
| `--dry-run` | 只打印将执行的命令；`deps` 模式下还会打印 Skia/SDL3 的实际命令行（见第 5 节） |
| `--cmake-arg <arg>` / `--build-arg <arg>` | 透传给 configure / build（可重复）；值以 `-` 开头时写成 `--cmake-arg=-DFOO=1` |
| `--vs-version N` | 显式指定 Visual Studio 主版本（如 `17`、`18`）；仅 Windows 有效；未指定时取机器上最新安装的版本 |
| `--cef-version 109\|latest` | CEF 版本：`109` 为旧版，`latest` 取版本清单默认值（当前为 156，清单升级后自动跟随） |
| `--skia-ref` / `--sdl-ref` | 选择版本清单中的 ref，如 `chrome/m142`、`main`、`release-3.4.18` |
| `--sdl` / `--no-sdl` | 仅 Windows 有效；Windows 默认关闭，其他平台强制开启 |
| `--cef` / `--no-cef` | CEF 开关：Windows MSVC/Linux/macOS 默认开启，MinGW/FreeBSD 不支持；`--no-cef` 时不下载、不编译 CEF 源码与示例，打包也不会包含 CEF（与 `--with-cef` 互斥） |
| `--md` | 使用 MSVC 动态运行库（/MD、/MDd）；仅 Windows 有效 |
| `--dll` | Windows MSVC DLL 模式：隐式 `--md`，自动准备 Skia `.md/.mdd`，输出 `bin/duilib*.dll`；同步 `msvc/PropertySheets/duilib_dll.flag`。SDL 不会自动开启（见 `--sdl`） |
| `--no-absolute-rpath` | 仅 Unix 有效；产物只写相对 rpath，不附加 SDL3 等绝对兜底路径 |
| `--cef-archive <file>` | 使用本地 CEF 归档，跳过下载（仍按官方 `.sha1` 校验） |
| `--no-deps`（build） | 跳过依赖准备，复用已就绪的 Skia/SDL3/CEF |
| `--target <name>`（build） | 只构建指定 CMake 目标，如 `duilib` |
| `--no-examples`（build） | 不编译示例程序（仍配置工程） |
| `--force`（deps） | 忽略完成标记，强制重建依赖 |
| `--with-cef` / `--with-sdl` / `--with-examples`（pack） | 包内包含对应内容（Unix 始终打包 SDL3，无需 `--with-sdl`） |
| `--out-dir`（pack） | 指定包输出目录（默认 `dist/`） |
| `--pack-arg <arg>`（pack） | 原样追加到 `pack.py` 命令行（可重复），例如只看文件清单用 `--pack-arg=--list`、排查时用 `--pack-arg=--allow-missing`；值以 `-` 开头时同样写在等号后 |

`--sdl` 只是编译开关；`pack` 要在包内包含 SDL3 时必须另加 `--with-sdl`
（只写 `--sdl` 时 `build.py` 会打印提示，打包内容保持不变）。

`out/<arch>/<Config>` 会复用 CMake 缓存，而 `DUILIB_MD`、`DUILIB_BUILD_EXAMPLES`、
`DUILIB_ENABLE_SDL`、`DUILIB_ENABLE_CEF`、`DUILIB_CEF_VERSION`、`DUILIB_SKIA_REF`
等都是有状态选项。`build.py` 每次都会显式传入解析后的取值，所以先跑
`--no-examples --md`、再跑默认命令不会沿用旧选项；`DUILIB_ENABLE_CEF` 也会按平台
重新传入（Windows MSVC、Linux、macOS 为 `ON`，MinGW/MSYS2、FreeBSD 为 `OFF`）。
只有绕过 `build.py` 直接用 `cmake` 配置同一目录时才需要自己清理缓存（删除构建
目录后重新配置）。用 `--cmake-arg` 临时关掉 CEF 时，`DUILIB_EXAMPLES` 中残留的
`cef`/`CefBrowser` 会被自动剔除或跳过，不会再去链接不存在的 CEF 符号。
`DUILIB_MACOS_BUNDLE_EXAMPLES`（macOS App Bundle 目标列表）只通过
`--cmake-arg` 设置，会保留在缓存中；关闭时传空值，见
[macos-app-bundle.md](macos-app-bundle.md)。

Unix 上示例程序默认写入相对 rpath（`$ORIGIN/../lib`、`@loader_path/../lib` 等），
并追加 SDL3 依赖前缀作为构建树兜底。要生成完全不含构建机绝对路径的产物，可加
`--no-absolute-rpath`（等价于 `--cmake-arg=-DDUILIB_RPATH_ABSOLUTE=OFF`）；此时
构建树中的示例需自行设置 `LD_LIBRARY_PATH`/`DYLD_LIBRARY_PATH`，打包后的程序仍
通过相对 rpath 找到包内 SDL3。

## 5. 依赖准备

依赖目录默认位于仓库同级（可用 `--deps-root` 覆盖）：

```
<deps-root>/
  skia/            # Skia 源码（解压补丁后编译）
  SDL/             # SDL3 源码
  SDL3/            # SDL3 安装根目录（Windows 下按变体分出子目录，见下）
  SDL3/msvc.x64.debug/     # Windows 变体前缀（完整安装：include/、lib/、share/licenses）
  SDL3/msvc.x64.release/   # 每个“架构 × 配置 × 运行库”一份，Debug/Release 不再覆盖
  SDL3_build/      # SDL3 构建目录
  cef_binary/      # CEF 下载/解压缓存（macOS 为完整分发目录）
```

Skia 的补丁归档随仓库提交，位于 `build/skia_patch/`（由清单 `skia.patchDir` 指定），
归档内的 `SHA1.txt` 记录它对应的 Skia 提交。`build.py deps`（以及默认的 `build`）
与 CMake 依赖脚本在使用前会做两级校验：清单里配置了 `patchZipSha256` 时先比对归档
自身的 SHA-256（归档被截断或替换时立刻失败），再校验 `SHA1.txt` 与清单 `skia.default`
是否一致，不一致时直接报错，避免用错版本的补丁编译。补丁内容变化会让对应的 Skia 产物
重新编译。切换到清单指定的提交、或重新解压补丁之前，依赖脚本会先用 `git stash`
保存 `skia/` 工作区里已跟踪文件的修改（旧版本补丁的改动不会被删除），需要时可用
`git stash list` / `git stash pop` 找回。这一步不需要联网，也不再克隆外部补丁
仓库；归档缺失时用
`git checkout -- build/skia_patch` 恢复（仅有 Skia 产物、无需重建时只告警，不中断）。
`doctor` 会显示归档是否存在、SHA-256 与 SHA1 是否都与清单一致。

归档同时提供 Windows 版 `bin/gn.exe` 与 `bin/ninja.exe`：全新环境里归档尚未解压时，
根工程预检只提示由 `deps` 解压这两个工具，不会中断配置；解压后仍是硬性检查。
重新解压补丁时，源码树里已存在且与归档内容一致的 `bin/gn.exe`、`bin/ninja.exe`
会原样保留（正在运行的 `ninja.exe` 无法被覆盖）；内容不同时先解到临时目录再替换，
仍被占用则只告警并继续使用现有文件，源码文件照旧覆盖。

某些 Visual Studio 安装不含 ninja（“适用于 Windows 的 C++ CMake 工具”是可选组件）。
`build.py` 依次在 PATH、VS 安装目录、已解压的 `skia/bin/ninja.exe`、补丁归档里查找
ninja，仍找不到时从归档解压到 `out/.duilib-tools/bin/ninja.exe` 并继续使用 Ninja
生成器；根工程在 `project()` 之前执行同样的自举（解压到
`<构建树>/.duilib-tools/bin/ninja.exe` 并写入 `CMAKE_MAKE_PROGRAM`），因此直接运行
`cmake --preset x64-release` 也不要求系统装有 ninja。两者都不会写入 `skia/` 源码树；
需要指定其它 ninja 时用环境变量或缓存项 `DUILIB_NINJA_EXECUTABLE`。

`build.py deps --dry-run` 除打印 configure/build 两条顶层命令外，还会执行只读目标
`duilib_deps_plan`，把 Skia（`gn gen` + `ninja`）与 SDL3（configure / build / install）
实际会用的命令行逐条打印出来，便于手工复现或排查问题：

```text
[build] 正在编译 (deps)
+ "C:\Program Files\CMake\bin\cmake.EXE" --build ... --target duilib_deps
+ "C:\Program Files\CMake\bin\cmake.EXE" --build ... --target duilib_deps_plan
-- [plan] Skia/SDL3 构建命令（仅打印，不执行）：
-- [plan]   cd E:/develop/skia
-- [plan]   E:/develop/skia/bin/gn.exe gen out/llvm.x64.release.md "--args=target_cpu=\"x64\" ..."
-- [plan]   .../ninja.exe -C out/llvm.x64.release.md -j 6
-- [plan]   ".../cmake.exe" -S E:/develop/SDL -B E:/develop/SDL3_build/x64-release -DCMAKE_INSTALL_PREFIX=... -G Ninja ...
-- [plan]   ".../cmake.exe" --build E:/develop/SDL3_build/x64-release --parallel 6
-- [plan]   ".../cmake.exe" --install E:/develop/SDL3_build/x64-release --config Release
```

要点：

- 参数与真实准备同源（都是配置期生成的同一组 `-D` 值），不会出现“文档里一套、执行另一套”。
- 计划目标是只读的：不创建依赖目录、不加文件锁、不 clone/切换源码、不编译、不写 stamp；
  已就绪的变体会标注“实际运行会跳过该步骤”，命令仍完整列出。
- 计划目标通过 `cmake --build --target duilib_deps_plan` 执行；`CMakeLists.txt` 或
  `cmake/*.cmake` 比构建系统新时，CMake 会先按常规重跑一次配置（只更新 `out/` 下的
  构建目录，不做依赖准备、不联网、不编译），这是 CMake 自身的行为。
- 需要构建目录已经配置过（`out/<arch>/<Config>/CMakeCache.txt` 存在）；未配置时只打印
  `deps.plan_unconfigured` 提示，`--dry-run` 不会主动配置。命令反映的是
  **上次真实配置**的缓存（`--md`/`--dll`、`--sdl`、`--deps-root` 等）；本次参数与缓存
  不一致时会先打印 `[WARN] 计划命令按构建目录中的上次配置生成…DUILIB_MD=ON (now OFF)`
  警告，此时先执行一次不带 `--dry-run` 的 `build.py deps` 再看计划命令。
- 编译工具链（MSVC ↔ MinGW）或运行库/DLL 模式（`--md`/`--dll`）发生切换时，真正的
  `deps` 会先清空构建树再重新配置，因此 `--dry-run` 只打印 `deps.plan_reset` 提示，
  不按即将被丢弃的旧缓存展开命令（否则会列出旧编译器/旧模式的 `gn`、`ninja` 参数）。
- 直接调用等价写法：`cmake -P cmake/duilib_deps_run.cmake -DDUILIB_DEPS_PLAN=ON ...`
  （或在构建目录执行 `cmake --build . --target duilib_deps_plan`）。
- CEF 运行时由下载/解压完成，计划模式只给一行提示，不展开下载命令。

所有网络操作（git clone/fetch、CEF 下载）共用一套重试参数，维护在
[third_party_versions.json](../../cmake/third_party_versions.json) 的 `retry` 段：

```json
"retry": { "maxAttempts": 0, "delaySeconds": 20 }
```

`maxAttempts=0` 表示无限重试（默认），`delaySeconds` 为两次尝试之间的固定间隔。
`git pull` 例外：只尝试一次，失败仅告警并继续使用本地内容（与旧脚本一致）。
把依赖源码切到清单 ref 时，只有本地缺少目标提交才会 fetch；本地已有该提交时直接
`git checkout`，离线构建同样可用。

版本由 [third_party_versions.json](../../cmake/third_party_versions.json) 统一锁定：

- **Skia**：固定 commit（`skia.default`）+ 对应补丁 zip；Windows 使用 VS 自带
  clang/ninja。非 Windows 平台优先用 clang/clang++ 编译（GCC 版 Skia 运行性能明显
  较差），只有 clang 不可用时才回退 gcc/g++；产物目录相应为
  `out/llvm.<arch>.release` 或 `out/gcc.<arch>.release`。Windows MSVC 的 Debug
  复用 Release 编译模式，仅切换运行库（`/MTd` 或 `/MDd`），因此每种配置需要各自的
  Skia 变体目录；MinGW 没有这种运行库切换，Debug 与 Release 共用同一份
  `<前缀><gcc|llvm>.<arch>.release`（`deps` 也只编译这一份）。
  本地 `skia/` 源码不在清单 commit（或 `--skia-ref` 指定的 tag/branch）上时，
  `deps` 会把工作区切到清单指定的提交；branch ref 只要求当前就在该分支上，
  不会每次都去追远端新提交。
- **SDL3**：默认 ref 为 `main` 分支（`sdl.default`；`refs` 中也保留
  `release-3.4.18` tag，源码编译报错时不要选用，需要时可用 `--sdl-ref` 切换）。
  Windows 默认不启用；显式启用时由 `deps` 按“架构 × 配置 × 运行库”安装到
  `<deps-root>/SDL3/<变体>`（MSVC 为 `msvc.<arch>.<debug|release>[.mdd|.md]`，
  `/MD`/DLL 模式带后缀；MinGW 复用 Skia 的 release 变体名，Debug/Release 共用
  一份静态库）。SDL3 不设置 `DEBUG_POSTFIX`，Debug/Release 静态库同名，因此
  只能靠变体目录区分；MT/MTd 与 MD/MDd 混链会在链接期报 LNK2038。
  Unix 构建动态库，并写入 rpath（相对条目在前，绝对兜底由
  `DUILIB_RPATH_ABSOLUTE` 控制）。本地 `SDL/` 源码停在别的分支/标签时，`deps`
  会先切到清单指定的 ref 再编译（branch ref 只要求当前就在该分支上，不追远端）；
  SDL3 的安装 stamp 记录源码提交与变体名，切到清单版本或换配置/运行库后旧产物
  会自动重建（升级到本版本时会重建一次）。
  变体目录缺失时 `duilib_common.cmake` 会回退到 `<deps-root>/SDL3` 单前缀并给出
  告警（兼容旧布局或自备产物）；显式 `-DDUILIB_SDL_ROOT=<目录>` / `pack.py --sdl-dir`
  同样把该目录当作单前缀回退。`pack.py` 按 `--config`、`--arch` 与运行库选择变体：
  DLL 模式或 `--msvc-runtime md` 取 `.md`（Debug 为 `.mdd`），否则取无后缀变体，
  与构建侧的 `DUILIB_MD` 语义一致（Skia 目录同样按此规则选择）。
  MinGW 的 MSYS2 判定同样依据编译器安装位置（`CC`/`CXX` 或 `PATH` 上的编译器），
  与构建侧口径一致；探测不到编译器的配置下才会回退 `MSYSTEM`，且 `pack.py` 的
  候选列表末尾始终带有 `gcc.msvcrt.<arch>.release` 兜底。`pack.py` 与
  `build.py doctor --sdl` 仍按候选顺序逐个探测（首个为规范变体名，最后回退
  `<deps-root>/SDL3` 单前缀），命中任一已安装变体即可。
- **CEF**：固定版本分支（`cef.default`，可选 `109` 兼容 Windows 7）。统一使用
  `_minimal` 发行包（体积约为标准包的一半，含 `include/`、`Release/`、
  `Resources/`），只安装 `Release/*` 与 `Resources/*` 运行时，放到：
  - Windows：`bin/libcef_win/<arch>`（156）或 `bin/libcef_win_109/<arch>`（109）
  - Linux：`bin/libcef_linux`
  - macOS：`<deps-root>/cef_binary`
  编译使用仓库中已跟踪的头文件与导入库；下载包内的 `CEF_VERSION` 必须与跟踪
  头文件一致，否则报错。Debug 使用 Release 运行时与框架（CEF 分发包通常只在
  `Release/` 下提供 `Chromium Embedded Framework.framework`，CMake 会自动回退）。
  MinGW 不支持 CEF。

下载的 CEF 归档会按官方发布的 `<下载地址>.sha1` 校验完整性。哈希文件与归档一起
缓存，离线时可复用；拿不到时 `deps` 回退版本清单中的 `sha256`，两者都没有时
只告警并跳过校验。

已有依赖产物但没有 stamp 文件时，`deps` 会校验版本后直接采纳，避免重复编译或重复
下载：Skia 校验源码 HEAD 与补丁指纹，CEF 仅在 macOS 采纳（能读到
`include/cef_version.h` 且与该版本匹配）；Windows/Linux 的 CEF 运行时目录只放
二进制、读不到版本号，为避免把上一版本的 `libcef.dll`/`libcef.so` 标成新版本，
每次都按归档重新解压覆盖。

依赖模式由 `DUILIB_DEPS_MODE` 控制：`off`（只检查）、`prepare`（由构建目标
准备）、`auto`（配置阶段准备）。`build.py` 默认使用 `prepare`，`clean` 默认
不删除依赖缓存。

## 6. 构建产物

| 路径 | 内容 |
| :--- | :--- |
| `out/<arch>/<Config>/` | CMake 构建树（可随时删除） |
| `lib/<arch>/<Config>/` | Windows 静态库；Unix 为 `lib/<Config>/` |
| `bin/` | 示例程序可执行文件、`resources/`、CEF 运行时 |
| `bin/resources/` | XML 皮肤、图片、`fonts/`、`lang/`、`themes/` |

`bin/resources` 的发布裁剪规则：`fonts/`（未用自定义字体可删）、`lang/`（未用
多语言可删）、`themes/default/`（只保留 `public/` 与 `global.xml`）。需要把资源
打包进 exe 时，将整理后的 `resources/` 压成 `resources.zip` 替换 `bin/resources.zip`
后重新编译，参见 `examples/basic`。

CEF 运行时目录需要随程序一起发布；CEF 的用法见 [docs/CEF.md](../../docs/CEF.md)。
只有 `cef` 与 `CefBrowser` 示例链接 CEF（`DUILIB_EXAMPLE_CEF`），其余示例的可执行
文件不导入 `libcef`；`DUILIB_ENABLE_CEF` 只决定库是否编译 CEF 控件源码。

### macOS App Bundle

macOS 下 `basic` 默认编译为 `bin/basic.app`。其他示例可以在自己的
`CMakeLists.txt` 中加一行 `set(DUILIB_EXAMPLE_MACOS_BUNDLE ON)`，或用
`-DDUILIB_MACOS_BUNDLE_EXAMPLES=<目标名列表>` 指定；示例 C++ 代码无需修改，
资源按 macOS 标准布局复制到 `Contents/Resources/duilib/resources`（与普通程序的
`<exe 目录>/resources/` 同构），SDL3 动态库复制到 `Contents/Frameworks` 并设置相对
rpath。`GlobalManager::GetResourceRootPath(true)`（默认参数）在 macOS 下返回该目录，
传 `false` 时回退到可执行文件同目录的 `resources/`。

完整说明（开关、目录结构、图标、验证、签名、打包）见
[macos-app-bundle.md](macos-app-bundle.md)。

## 7. 出包

SDK 只由 `pack.py` 生成，根 CMake 工程不提供 `install()` 目标。

```bash
python3 build/build.py pack                    # Release SDK
python3 build/build.py pack --config Debug     # Debug SDK（包名带 -debug）
python3 build/build.py pack --with-cef         # 包含 CEF 运行时
python3 build/build.py pack --with-examples    # 包含示例程序
python3 build/build.py pack --out-dir dist     # 指定输出目录
```

`build.py pack` 只转发通用参数；`pack.py` 自身的 `--list`、`--verify`、
`--msvc-runtime`、`--skia-lib-dir`、`--sdl-dir`、`--allow-missing`、`--deps-root`
等选项见 [docs/Release.md 的命令行参数](../../docs/Release.md#命令行参数)。

包内包含 `include/duilib/`、`lib/`（平面结构，配置与架构由包名区分）、`bin/`
（运行期 DLL 与 `bin/resources/`）、`msvc/`（Windows MSVC 接入层）、
`lib/cmake/nim_duilib/`、`docs/`、`LICENSES/`、`THIRD-PARTY-NOTICES*.md`、
`VERSION`、`MANIFEST.txt` 与 `SHA256SUMS`。合规要求：分发 SDK 时必须保留
`LICENSES/` 与中英文两份第三方声明。

只给 `--with-examples` 而不给 `--with-cef` 时，会自动跳过 `cef` 与 `CefBrowser`
（Windows 为 `cef.exe`/`CefBrowser.exe`），避免包内留下缺少 libcef 运行时、
必然启动失败的程序；需要可运行的 CEF 示例请同时加 `--with-cef`。

macOS 例外：CEF 示例是 App Bundle（`bin/cef.app`、`bin/CefBrowser.app` 目录），
普通示例也可以按 [macos-app-bundle.md](macos-app-bundle.md) 编译为
`bin/<示例名>.app`。`.app` 目录会整体收集（含 `Contents/` 下的可执行文件、
资源与 Frameworks）。
`--with-examples` 时同样以 `--with-cef` 决定 CEF 示例是否随包：未指定则跳过并告警，
指定后整个目录（含 `Contents/Frameworks` 下的 CEF Framework 与 Helper）按原结构打包。
Bundle 自带运行时，因此 macOS 的 `--with-cef` 只控制示例，不收集 CEF 开发文件与
运行时目录（SDK 不含 macOS CEF 开发文件，需按 [Release.md](../../docs/Release.md)
的 macOS 章节从源码树构建）。

## 8. 平台 × 编译器 × 依赖 × 可选模块

| 平台 | 编译器 | Skia | SDL3 | CEF | WebView2 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Windows | MSVC 2022+ | 必须 | 默认关闭，可 `--sdl` 启用 | 默认启用（109/156） | 支持 |
| Windows | MSYS2 / MinGW-w64 gcc、clang | 必须 | 默认关闭，可启用 | 不支持 | 支持 |
| Linux | gcc 10+ / clang 12+ | 必须 | 强制启用 | 默认启用 | 不支持 |
| macOS | clang（Xcode） | 必须 | 强制启用 | 默认启用 | 不支持 |
| FreeBSD | clang | 必须 | 强制启用 | 不支持 | 不支持 |

Linux 各发行版所需的系统包（字体、GL、X11、ibus 等）参考下表：

| 发行版 | 桌面 | 安装命令（必选） |
| :--- | :--- | :--- |
| OpenEuler | UKUI/DDE (X11) | `sudo dnf install -y gcc g++ gdb make git ninja-build gn python cmake llvm clang unzip fontconfig-devel mesa-libGL-devel mesa-libGLU-devel mesa-libGLES-devel mesa-libEGL-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-devel ibus-devel wayland-devel libxkbcommon-devel` |
| OpenKylin | Wayland | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev` |
| UbuntuKylin | X11 | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev` |
| 中科方德 | X11 | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev` |
| 统信UOS | X11 | `sudo apt install -y gcc g++ gdb make git cmake python3 ninja-build wget unzip libfontconfig1-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev` |
| Ubuntu | GNOME (Wayland) | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip bzip2 libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev` |
| Debian | GNOME (Wayland) | `sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev` |
| Fedora | GNOME (Wayland) | `sudo dnf install -y gcc g++ gdb make git ninja-build gn python cmake llvm clang unzip fontconfig-devel mesa-libGL-devel mesa-libGLU-devel mesa-libGLES-devel mesa-libEGL-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-devel ibus-devel wayland-devel libxkbcommon-devel` |
| OpenSuse | KDE (X11) | `sudo zypper install -y gcc gcc-c++ gdb make git ninja gn python cmake llvm clang unzip fontconfig-devel Mesa-libGL-devel Mesa-libEGL-devel Mesa-libGLESv3-devel glu-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-1-devel ibus-devel` |

注意：发行版仓库里的 gcc/clang/cmake 版本偏旧（中科方德自带 CMake 3.18.4、clang 11.0.1、gcc 10.2.1；统信 UOS 自带 gcc 低于 11，自带的 CMake 也低于 3.24），均不满足编译要求。上述命令装完后仍需自行安装 clang 12+（推荐）或 gcc 11+；同时**必须手工安装 CMake 3.24+（建议 3.25+），否则配置阶段会直接报 `CMake 3.24 or higher is required`，无法编译通过**。

各发行版的系统包命令见上表；Skia 由 `build.py deps` 自动编译，无需手工准备。
macOS 需要 `brew install cmake ninja` 并从源码安装 `gn`；FreeBSD 执行
`sudo pkg install git unzip python3 cmake ninja gn llvm fontconfig freetype2 libX11 libXext mesa-libs`。
其中 X11 是根工程 `find_package(X11 REQUIRED)` 的硬依赖；SDL3 的 X11/OpenGL 后端
也需要对应的开发包（`libX11`、`mesa-libs` 提供头文件与库）。

### 强制指定编译器

默认由 CMake 选择编译器：`CC`/`CXX` 环境变量优先，否则使用 `cc`/`c++`
（Linux 上通常指向 gcc/g++）。需要固定工具链时用以下任一方式：

```bash
# 方式一：环境变量（推荐，对 doctor/deps/build 全部生效）
CC=clang CXX=clang++ python3 build/build.py
CC=gcc   CXX=g++     python3 build/build.py

# 方式二：通过 --cmake-arg 传给 CMake configure
python3 build/build.py --cmake-arg -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++
python3 build/build.py --cmake-arg -DCMAKE_C_COMPILER=gcc   -DCMAKE_CXX_COMPILER=g++
```

- 非 Windows 平台的 `build.py doctor` 会按 `CC`/`CXX` 报告实际将使用的编译器。
- 切换编译器后无需手动删目录：`build.py` 发现 `out/<arch>/<Config>` 缓存中的编译器
  变化时，会自动清空该构建目录后重新配置，并删除 `lib/`、`build/build_temp` 与
  `bin/` 中的旧编译器产物（`bin/` 的运行时资源保留）。VS 版本切换（如 `--vs-version 17`
  与默认最新版互切）同样适用；不同工具集的产物无需共存。
- Windows/MSVC 不使用 `CC`/`CXX`，工具链由 vcvars 提供；MSYS2 中可用
  `CC=gcc CXX=g++` 或 `CC=clang CXX=clang++` 指定。
- 非 Windows 的 Skia 与主工程工具链解耦：Skia 始终优先 clang/clang++（GCC 版 Skia
  运行性能明显较差），因此主工程用 gcc 时也不会改变 Skia 使用 clang 的选择。

MSYS2 各环境使用各自目录下的工具链（MSYS2 终端中 `MSYSTEM` 与 `PATH` 已就绪）：

| 环境 | `MSYSTEM` | 工具链目录 | 建议的 `CC`/`CXX` | Skia 目录候选（`skia/out/`，按顺序取第一个） | 包名后缀 |
| --- | --- | --- | --- | --- | --- |
| MINGW64（msvcrt） | `MINGW64` | `E:\msys64\mingw64\bin` | `gcc` / `g++` | `gcc.msvcrt.<arch>.release` → `gcc.<arch>.release` → `mingw64-gcc.<arch>.release` | `-mingw-gcc` |
| UCRT64 | `UCRT64` | `E:\msys64\ucrt64\bin` | `gcc` / `g++` | `gcc.<arch>.release` → `mingw64-gcc.<arch>.release` | `-mingw-gcc` |
| CLANG64 | `CLANG64` | `E:\msys64\clang64\bin` | `clang` / `clang++` | `llvm.<arch>.release` → `mingw64-llvm.<arch>.release` | `-mingw-llvm` |

表中的候选与 `--config` 无关：MinGW 的 Skia 只有 release 变体，Debug 构建同样使用
`.<arch>.release` 目录，`deps` 也不会为 Debug 另编一份。

MINGW64（msvcrt）与 UCRT64（ucrt）的 gcc 静态库 C 运行库不同，Skia 也必须用同源目录；
MINGW64 会优先选带 `.msvcrt` 的目录（只在该环境提供，其他环境不会误选）。
两者的包名都是 `-mingw-gcc`，**不能归档到同一目录**。
独立版 llvm-mingw 使用 `mingw64-llvm.<arch>.release`（libc++），与 MSYS2 CLANG64 的
`llvm.<arch>.release` 也不是同一份产物，`pack.py` 会按库内符号（`libstdc++` / `libc++`）区分。
上表规则由 `cmake/duilib_skia_variants.cmake` 统一实现（配置期解析、off 模式检查、
依赖准备共用），`build/pack.py` 的打包侧候选与之保持一致，并由
`build/testing/test_cmake_scripts.py` 逐项比对。
需要强制指定某个 Skia 目录时用 `--skia-lib-dir <目录>`（编译侧对应
`-DDUILIB_SKIA_LIB_SUBPATH=<目录>`）。

MSYS2 判定（决定是否用 `.msvcrt` 变体、SDL3 变体前缀的 `mingw64-` 前缀是否存在，
以及依赖目录的 CRT 标识）在构建侧与打包侧都**依据编译器安装位置**
（`<root>/<env>/bin` 且存在 `<root>/usr/bin/pacman.exe`），而不是 `MSYSTEM`
—— Git Bash 同样会设置 `MSYSTEM=MINGW64`，照搬会让同一个构建在不同 shell
（cmd / MSYS2 / Git Bash）里得到不同的结论。打包侧（`pack.py`）没有编译器配置时
依次尝试 `CC`/`CXX`、`PATH` 上的 gcc/clang、Python 解释器所在目录，最后才回退
`MSYSTEM`；若仍无法确定（例如从 cmd 打包 MSYS2 产物且 PATH 上没有 MSYS2 编译器），
`gcc.msvcrt.<arch>.release` 会作为**最后一个**候选兜底，既不会盖过独立 MinGW-w64 /
UCRT64 的产物，也不会漏掉实际存在的 msvcrt 变体。

从 PowerShell 调用时同样导出 `MSYSTEM`，并把对应 `bin` 目录放到 `PATH` 最前面；
只要设置了 `MSYSTEM`，`build.py` 就不会执行 vcvars，而是使用 `CC`/`CXX` 指定的编译器。
独立版 llvm-mingw 也可用同样方式：设置 `MSYSTEM`，`CC`/`CXX` 指向其 `clang.exe` /
`clang++.exe` 的绝对路径，并保证使用的 Skia 是 `mingw64-llvm.<arch>` 变体。

## 9. 运行库切换

- 默认使用静态运行库（/MT、/MTd）。
- `--md` 切换为动态运行库（/MD、/MDd）；`pack.py` 端为 `--msvc-runtime md`。
- Skia 与 nim_duilib 的运行库必须一致；`deps` 会按配置构建对应的 Skia 变体：
  `/MT` 使用 `llvm.<arch>.debug` / `llvm.<arch>.release`，`/MD` 使用
  `llvm.<arch>.debug.mdd` / `llvm.<arch>.release.md`。
- SDL3 同样按运行库分变体（仅 Windows MSVC）：`--md`/`--dll` 时安装并链接
  `.mdd`/`.md` 前缀；`deps` 发现目标变体不存在或 CRT stamp 不一致时会重新构建
  （见第 5 节）。MinGW 没有 MT/MD 之分，始终复用 release 变体。
- 若 nim_duilib 最终编译为 DLL，必须使用动态运行库。
- `--dll` = `--md` + `DUILIB_DLL=ON`：duilib 目标改为 `SHARED`，输出
  `bin/duilib*.dll`（x86 为 `duilib32*.dll`，Debug 带 `_d`）与
  `lib/<arch>/<Config>/duilib.lib` 导入库；示例只链接导入库。
- `--dll` 不会开启 SDL：Windows 上 SDL 默认关闭，DLL 模式也不隐式启用；
  关闭时 `deps` 不 clone SDL 源码、也不构建 SDL3，需要时显式 `--sdl`。
- **模式切换自动清理**：`build.py` 在 `out/<arch>/<Config>/.duilib-build-mode`
  记录上次模式（`mt`/`md`/`dll`）。在 `mt`/`md`/`dll` 之间切换时自动删除整个
  构建目录，CEF wrapper 与所有目标按新 CRT 重新编译。任何静态模式构建都会清理
  `bin/` 中遗留的 `duilib*.dll` 与 `SDL3.dll`（删除失败会重试并告警），避免
  `pack.py` 把静态包误判为 DLL 包；`pack.py` 只接受与目标架构/配置精确匹配的
  DLL 名（如 x86 Debug 为 `duilib32_d.dll`）。MSBuild 路径由
  `CommonSettings.props` 的 `IntDir` 标记完成同样的自动重编。
- libjpeg-turbo：DLL 模式使用 `turbojpeg.lib` 导入库并复制
  `bin/turbojpeg.dll`；静态模式仍为 `turbojpeg-static.lib`（/MT）。

## 10. 排障

| 现象 | 处理 |
| :--- | :--- |
| `Visual Studio not found` | 安装 VS 2022+ 与 C++ 工作负载；或用 `--vs-version` 指定版本 |
| 编译 CEF 相关模块报错（找不到符号/头文件） | 安装 Windows 11 SDK 10.0.26100.0 或更新版本；只装 Windows 10 SDK 不满足 CEF 的编译要求。不需要 CEF 时加 `--no-cef` |
| 执行 `python3` 打开微软商店，或提示找不到 `python3` | 复制 `python.exe` 为 `python3.exe`，并关闭“设置 → 应用 → 高级应用设置 → 应用执行别名”中的 python 别名 |
| Skia 编译报路径相关错误 | 确认仓库、`--deps-root`、`--build-dir` 与 LLVM 安装路径都不含空格后重试 |
| `Skia not found` | 首次执行 `python3 build/build.py deps`，或检查 `--deps-root` |
| `gn/ninja not found` | Windows 使用 VS 自带目录，或执行 `python3 build/build.py deps` 从 Skia 补丁归档解压自带的 `bin/gn.exe`；VS 未装 ninja（可选组件）时 `build.py` 与根工程都会自动从归档解压自带的 `bin/ninja.exe`（`out/.duilib-tools` 或构建树 `.duilib-tools`），无需单独安装。Unix 安装 `ninja` 与 `gn`。Unix 不会使用 Skia 目录里的 `gn.exe`（Windows 版无法运行），只有 `gn.exe` 时必须另装原生 `gn` |
| `python: command not found`（macOS/Linux） | 这些系统通常只有 `python3`：改用 `python3 build/build.py ...`，参数不变 |
| `python3 not found`（编译 Skia 时报错） | Skia 构建脚本固定调用 `python3`，不认 `python` / `py -3`；安装 Python 3 并确认 `python3 --version` 可用（Windows 可把 Python 安装目录加入 PATH） |
| `CMake 3.24 or higher is required` | 根工程要求 CMake 3.24+（单独配置 `duilib/` 子工程为 3.19+）：升级 CMake 后重试 |
| CEF 示例无法运行 | 确认 `bin/libcef_win/<arch>`（或 `bin/libcef_linux`）包含运行时；`pack --with-cef` 会带上 |
| macOS Debug 构建复制 `Chromium Embedded Framework.framework` 失败 | CEF 分发包通常只带 Release 框架；现已在配置期检测并自动回退到 `Release/`，日志会打印 `[WARN] 未找到 CEF 的 Debug 框架；改用 Release 框架：<Release 框架路径>`（英文环境为 `[WARN] CEF Debug framework not found; using the Release framework: <path>`）。若 Debug/Release 都没有框架，配置期会直接报错并提示检查 `CEF_ROOT` |
| 打包的示例程序加载了构建机的 `.so` | 示例程序已写入相对 rpath（`$ORIGIN/../lib`、`$ORIGIN/libcef_linux`），优先使用包内库；Linux 示例依赖 libcef 时请用 `pack --with-cef`，否则包内缺少 CEF 运行时 |
| 产物中仍有构建机绝对路径（`otool`/`readelf` 可见） | 这些路径来自 `DUILIB_RPATH_ABSOLUTE=ON` 的 SDL3 兜底；发布构建可加 `--cmake-arg=-DDUILIB_RPATH_ABSOLUTE=OFF`，或改用 `DUILIB_SDL_RPATH=OFF` 完全关闭 rpath |
| CEF 下载失败 | 用 `--cef-archive <file>` 指定本地归档，或 `--offline` 使用缓存 |
| Linux 文本不显示 | 安装 fontconfig 与中文字体，确认 `bin/resources/fonts` 存在 |
| 构建目录损坏 | `python3 build/build.py clean` 后重试 |
| `clean` 删除失败（权限/占用） | 关闭占用构建树的程序（编辑器、运行中的示例、杀毒软件）后重试；错误信息会给出无法删除的具体路径 |
| 切换编译器后配置失败（如 cl.exe 找不到 `kernel32.lib`） | 无需手动清理：`build.py` 检测到 `out/<arch>/<Config>` 缓存中的编译器变化会自动清空该目录，并删除 `lib/`、`build/build_temp` 与 `bin/` 中的旧编译器产物 |
| 先编译 Debug 再编译 Release 时直接结束（`ninja: no work to do`），`bin/` 仍是 Debug 示例 | 两个配置的示例都写到共享的 `bin/`，切换配置时 `build.py` 会删除另一种配置的示例产物与 `bin/.build-config` 标记后重新链接；macOS 的 `.app` 只删 `Contents/MacOS` 下的可执行文件，保留 configure 阶段生成的 `Contents/Info.plist`；手工调用 CMake 时需自行清理 `bin/` 中的同名示例 |
| macOS 切换 Debug/Release 后第一次启动即崩溃，栈顶为 `+[UNUserNotificationCenter currentNotificationCenter]` 断言 | 旧版 `build.py` 在 configure 之后整个删除 `bin/<目标>.app`，重新链接只重建可执行文件，`Contents/Info.plist` 缺失导致 LaunchServices 无法解析进程的 bundle。现已修复：切换配置时只删 `.app` 内的可执行文件。已有产物可 `rm -rf bin/<目标>.app` 后重新构建（configure 会重新生成 `Info.plist`），用 `plutil -p bin/<目标>.app/Contents/Info.plist` 确认 |
| `Visual Studio C++ tools for <arch> are not installed` | 在 Visual Studio Installer 中为对应架构安装 MSVC 生成工具（如 ARM64）；仅有 x64/x86 工具集时不要构建 arm64 |
| MSYS2 CLANG64 配置期报 Skia 目录没有 `.a` | 已按候选顺序自动回退到 `mingw64-llvm.<arch>.release`；若仍无可用的 `.a` 目录，请用 `-DDUILIB_SKIA_LIB_SUBPATH=<目录>` 指定 clang64 编译的 Skia |
| `--cef-version 109` 构建报找不到 `libcef_dll_wrapper_109` | 已修复：wrapper 的源码目录与目标名现在跟随 `DUILIB_CEF_VERSION`；旧构建树需 `build.py clean` 后重新配置 |
| `--cef-version 109` Debug 链接报 `_ITERATOR_DEBUG_LEVEL` 0 vs 2（LNK2038） | 已修复：109 配置期强制 `USE_SANDBOX=OFF`，避免 wrapper 的 `_HAS_ITERATOR_DEBUGGING=0` 与 Debug 主工程冲突 |
| `pack` 报“库目录同时包含 MSVC（.lib）与 MinGW（.a）产物” | 编译器切换时 `build.py` 已自动删除 `lib/`、`build/build_temp` 与 `bin/` 中的旧产物；若构建目录被手动删除（无法检测切换），请删除该库目录（或 `build.py clean`）后用单一工具链重新构建 |
| `pack --with-cef` 报缺少所选版本的 wrapper | 编译与打包的 CEF 版本必须一致（如 `build --cef-version 109` 对应 `pack --with-cef --cef-version 109`）；错误信息会指出库目录中实际存在的版本 |
| `pack --with-examples` 报“bin 的架构与目标 x86/x64 不一致” | Windows 的 `bin/` 被多个架构共用；清理 `bin/` 中其它架构的 exe/dll，或只保留目标架构的构建产物后重新打包 |
| MinGW 编译或链接（尤其 Debug）报 `out of memory allocating ...` | 降低并行度：`--jobs 2`；链接阶段 GNU ld 已追加 `-Wl,--no-keep-memory`（clang/CLANG64 的 lld 不需要该参数） |
| MSVC 链接（尤其 Debug）报 `LNK1102: out of memory` | 多个链接任务并行时内存峰值过高：降低并行度，如 `--jobs 2`（或 4）；也可先 `--target duilib` 单独构建，再执行整体构建 |
| MinGW 关闭静态链接（`DUILIB_MINGW_STATIC=OFF`）后示例启动缺 `libstdc++-6.dll` 等 | 该模式依赖编译器运行库，需把 `libstdc++-6.dll`、`libgcc_s_seh-1.dll`（x86 为 `libgcc_s_dw2-1.dll`）、`libwinpthread-1.dll` 复制到 exe 同级；默认静态链接无此问题 |
| `deps` 构建 SDL3 时出现 `cl.exe`/`LNK1104`，或切换 MSVC/MinGW 后 `--sdl` 失败 | SDL3 构建目录被其它工具链或运行库使用过；依赖准备会在 CRT 不一致时自动清理，直接重试即可 |
| MSVC 链接 SDL3 报 LNK2038（`RuntimeLibrary` 值不匹配） | Debug/Release 的 SDL3 静态库同名，新版按变体前缀安装。若 `SDL3/` 下只有旧的单前缀，执行 `python3 build.py deps --force` 生成 `msvc.<arch>.debug`/`msvc.<arch>.release` 等变体；不要手工把 Release 库复制进 Debug 前缀 |
| MinGW Debug 链接报 `No space left on device` | MinGW Debug 示例单个约 200–280 MB，全部示例约 10 GB；清理 `bin/` 后重试，或改用 Release 配置 |
| `doctor` 提示 `network skia repo unreachable` | 探测的是清单里的 Skia 仓库地址（只做一次 HEAD，5 秒超时）：代理/镜像/DNS 不通时按网络环境配置 `HTTP(S)_PROXY`；依赖已缓存时可用 `--offline` 跳过这类联网步骤 |
| `doctor` 提示 `disk free ... (less than 10 GB)` | Skia 源码与各变体的静态库合计约 10 GB：清理磁盘，或把 `--deps-root` 指到更大的分区 |

历史验证记录（各平台、工具链、架构与特性组合的实测结论）见 [test-matrix.md](../testing/docs/test-matrix.md)；
已修复问题的来龙去脉见根目录 [CHANGELOG.md](../../CHANGELOG.md)。

## 11. 与旧脚本的差异

| 项目 | 旧脚本 | 现在 |
| :--- | :--- | :--- |
| 入口 | 11 个 .bat/.sh | `python3 build/build.py` |
| 配置 | 一次构建 Debug + Release | 一次一个 `--config`，调用两次 |
| 构建树 | `build/build_temp` | `out/<arch>/<Config>` |
| 依赖 | all-in-one 脚本内部处理 | `deps` 子命令，按版本清单准备 |
| SDK | 手工整理 | `build.py pack`（含 `LICENSES/`、`THIRD-PARTY-NOTICES.md` / `.en.md`） |

VS 解决方案文件（`build/duilib.sln`、`examples.sln` 等）仍保留，使用前先运行
`python3 build/build.py deps` 准备依赖。解决方案中启用 SDL
（`msvc/PropertySheets/SDLSettings.props` 的 `SDLEnabled=1`）时，需按配置补充
`python3 build/build.py deps --sdl --config Release`（Debug 换 `Debug`）；
静态（非 DLL）模式链接 `SDL3-static.lib`，运行期不需要 `SDL3.dll`；DLL 模式
使用 `deps --sdl --dll` 并保持 `duilib_dll.flag`。属性表与变体规则见
[msvc/PropertySheets/README.md](../../msvc/PropertySheets/README.md) 第 7 节。

回归测试的全部构建/打包组合、各平台状态与执行顺序见 [test-matrix.md](../testing/docs/test-matrix.md)。
