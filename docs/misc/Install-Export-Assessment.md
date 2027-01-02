# 上游补标准 install() / export() 的评估

> 本文是开发过程文档（面向维护者，仅中文）。发版时的操作以
> [发布与打包](../Release.md) 与 [发布 checklist](../Release-Checklist.md) 为准。

> 状态：评估记录（2026-12-27 初稿；2026-12-28 复核进展，补入 vcpkg 与 Conan 两条线的实测结论）
> 实施状态：S1–S6、P1、Debug 回归、安装期 CRT 校验、port 内自编译 Skia、Conan recipe 对齐
> **均已落地并实测**；剩余项都依赖外部条件（发新 tag / Linux 环境）
> 目的：给出改造范围、影响面、风险与分步顺序，供决定是否排期
> 前置阅读：`Vcpkg-Integration-Gaps.md`（问题 #1、#3、#10）、`Vcpkg-Support-Plan.md`、
> `Package-Manager-Recipes.md`、`CM-5-Build-Artifacts-Inventory.md`

## 0. 工作项进展总览（2026-12-28 核对）

| # | 工作项 | 状态 | 证据 | 下一步 |
| :--- | :--- | :--- | :--- | :--- |
| 1 | S1 新增 `cmake/duilib_install.cmake` + `DUILIB_INSTALL` | 完成 | 第 5 节实施进展；`test_pack.py::InstallRulesHeaderConsistencyTests` | — |
| 2 | S2 配置脚本双候选包根 / `OPTIONAL` targets / 属性 `APPEND` | 完成 | 第 5 节；三种落位实测 | — |
| 3 | S3 `install(TARGETS ... EXPORT)` + `nim_duilib::duilib` ALIAS | 完成 | 第 5 节；导出文件无源码树路径 | — |
| 4 | S4 portfile 改走 `vcpkg_cmake_install()` + `config_fixup` | 完成 | 第 5 节；`lib/cmake` 不再存在 | — |
| 5 | S5 `DUILIB_DLL` 跟随 `BUILD_SHARED_LIBS` | 完成 | 第 5 节；静态/动态两态实测 | — |
| 6 | S6 头文件清单收敛到 `cmake/sdk_headers.json` | 完成 | `test_pack.py::SdkHeaderManifestTests` | — |
| 7 | P1 versions 基线（`build/vcpkg_versions.py`） | 完成 | 第 5 节；具体 `port-version` 与 `git-tree` 以 `packaging/vcpkg/` 下的文件为准（随端口内容变化） | 发版后重算 |
| 8 | Debug 回归（本地静态 / DLL / vcpkg debug-only） | 完成 | 第 5 节“Debug 回归”；`acd32fdb` | — |
| 9 | 安装期 CRT 一致性校验 | 完成 | 第 7 节；`d9e14a3f`；伪造标记实测触发 | — |
| 10 | 安装树与 SDK 包 `lib/` 一致性 | Windows 完成 / Unix 未验证 | 第 7 节：17 个库 SHA256 全等 | 需 Linux 机复跑 |
| 11 | vcpkg port 内自编译 Skia（L-1 ~ L-3） | 完成 | `Vcpkg-Integration-Gaps.md` 第 3、6 节；`3ec4a2c1`；四种 triplet 实测 | — |
| 12 | Conan recipe 对齐（含 `test_package`） | 完成 | `Package-Manager-Recipes.md` 第六节；`a5c2c21b`、`8c31672f` | — |
| 13 | 上游 PR 到 microsoft/vcpkg | **阻塞** | portfile 的 `REF` 是 `v${VERSION}`，已发布 tag 不含 `cmake/duilib_install.cmake` | 先发含 install/export 的新 tag，再更新 `REF`/`SHA512`/versions 并提 PR |
| 14 | CI 端到端（vcpkg 三 triplet + `test_package`） | **不做** | 2026-12-28 决定；四个 triplet 已本地实测 | — |
| 15 | D-4 Unix 导出 | 未开始 | 依赖 R-1（`$<LINK_ONLY>` 与绝对路径） | 需 Linux 环境 |
| 16 | D-1 多配置生成器 install | 未做（有意限制） | 第 2.2 节；Conan 侧已用单配置生成器 Ninja 绕开（见 `Package-Manager-Recipes.md` 第六节） | 需要时单独排期 |

核对结论：四份文档（本文、`Vcpkg-Integration-Gaps.md`、`Vcpkg-Support-Plan.md`、
`Package-Manager-Recipes.md`）对上述 16 项的状态描述一致；已删除的本地旁路
（`NIM_DUILIB_SOURCE_DIR`、`skia-path.txt`）只在历史记录段落里出现，并标注为已删除。

---

**Executive summary** — The repository has zero active `install()` rules (`zlib`'s are
disabled by `ZLIB_INSTALL=OFF`, `libpng`'s by `SKIP_INSTALL_ALL`), so the SDK layout is
produced exclusively by `build/pack.py`, and the vcpkg portfile re-installs that zip with
`file(INSTALL)` plus four bypass policies. Two facts make the change cheaper than it looks:
a static `duilib` target links **nothing** on Windows, and private dependencies of a
*shared* `duilib` are not propagated by CMake — so `install(TARGETS duilib EXPORT ...)`
has no unexported-dependency problem in either mode. The real work is the *material list*
(curated headers, SDL3 headers, four third-party archives, prebuilt Skia/SDL3 libs, WebView2
loader, CMake config) which today exists only in Python, plus a config-file rewrite that must work
both as a plain SDK file (`lib/cmake/nim_duilib`) and under `vcpkg_cmake_config_fixup`
(`share/nim_duilib`). Recommendation: add a gated `DUILIB_INSTALL` module that reproduces
the layout from CMake, keep `pack.py` as the release entry point, then let the portfile
switch to `cmake --install`. Scope it to single-config generators, Windows first, CEF off.

---

## 1. 现状盘点

### 1.1 构建期产物布局

| 内容 | 位置 | 维护点 |
| :--- | :--- | :--- |
| duilib 静态/导入库 | `<repo>/lib/<arch>/<Config>/duilib.lib` | `cmake/duilib_lib_output.cmake:15-55` |
| 第三方静态库 | 同上（`duilib-zlib` / `duilib-png` / `duilib-cximage` / `duilib-webp`） | 各自 `CMakeLists.txt` 的 `OUTPUT_NAME` |
| DLL 模式产物 | `bin/duilib[_d].dll`（x86 为 `duilib32[_d].dll`）+ `lib/.../duilib.lib` | `duilib/CMakeLists.txt:372-422` |
| SDL3.dll（DLL 模式） | `bin/SDL3.dll` | `cmake/duilib_common.cmake:503-533` |
| 示例 exe | `bin/<示例>.exe` | `cmake/duilib_bin.cmake:58` |

输出目录全部是**源码树内**的固定路径，与 `CMAKE_INSTALL_PREFIX` 无关。

### 1.2 SDK 包布局（`build/pack.py`）

```text
<包根>/
  include/duilib/...       裁剪后的对外头文件（RenderSkia/、内部实现头不转发）
                          第三方头只有 WebView2（Windows）
  include/SDL3/            启用 SDL 时随包（`pack.py:1279`）
  lib/                     5 个库 + Skia 全部静态库 + SDL3 + WebView2 loader
                           （+ CEF 导入库、turbojpeg-static.lib）
  lib/cmake/nim_duilib/    Config / ConfigVersion / PackageInfo / Helpers
  bin/                     运行期 DLL、resources/
  msvc/                    VS props/targets/manifest（仅 Windows+MSVC）
  docs/  LICENSES/  MANIFEST.txt  SHA256SUMS  VERSION
```

裁剪与材料规则全部在 `pack.py`：头文件清单（`collect_headers()`，清单数据在
`cmake/sdk_headers.json`）、库收集、Skia 整目录、WebView2 loader、JPEG、
包元数据（`_build_package_info_cmake()`）、接入文件生成。行号随代码演进漂移，
按函数名检索即可。

### 1.3 三个消费面

| 消费面 | 接入文件 | 依赖安装树 |
| :--- | :--- | :--- |
| 仓库内示例 | `cmake/duilib_bin*.cmake`（源码树路径 + 目标名链接） | 否 |
| SDK / vcpkg 下游 | `packaging/cmake/nim_duilibConfig.cmake`（包根推导见 `:29-36`） | 是 |
| Windows VS | `msvc/nim_duilib.props` / `.targets` | 是 |

### 1.4 决定改造难度的五个事实

> 以下 1.1–1.6 描述的是**改造前**的现状（评估基线）；S1–S6 之后已新增受
> `DUILIB_INSTALL` 控制的 install/export 规则，落地结果见第 5 节。

1. **零 install/export**：根 `CMakeLists.txt`、`duilib/CMakeLists.txt`、`cmake/*.cmake`
   无生效的 `install(` / `export(`；`zlib` 的 install 被 `ZLIB_INSTALL=OFF` 关闭
   （`duilib/third_party/zlib/CMakeLists.txt:20`），`libpng` 由根工程
   `SKIP_INSTALL_ALL` 屏蔽（`duilib/third_party/libpng/CMakeLists.txt:1149-1188`
   只在未设置该变量时才 install）。
2. **Windows 静态 `duilib` 不链接任何依赖**：静态分支只设置 include 与宏，链接只出现在
   `if(DUILIB_DLL)` 分支（`:372-422`）与 Unix 分支（FreeBSD 字体库 `:308-312`、
   Linux/FreeBSD Wayland `:321-330`）。因此 `install(TARGETS duilib EXPORT ...)`
   在 Windows 上**不存在“依赖目标不在导出集”**的问题。
3. **共享库的 PRIVATE 依赖不会被导出**：DLL 模式下 `duilib` 用 PRIVATE 链接 4 个第三方
   静态库、Skia、SDL3 与系统库（`:394-421`），CMake 只对 **STATIC** 目标把 PRIVATE
   依赖写成 `$<LINK_ONLY:...>` 放进导出文件，SHARED 目标不会。因此 DLL 模式同样
   不需要把第三方目标放进导出集。
4. **依赖关系全在配置脚本里**：静态消费需要 4 个第三方库 + Skia 十件套 + SDL3（可选）
   + WebView2 loader + 系统库，由 `nim_duilibConfig.cmake:271-441` 手工拼装
   （Skia 链接顺序、`/NODEFAULTLIB`、`/DELAYLOAD` 等细节都在这里）。
5. **install 模块不能复用 `duilib_common.cmake` 的变量**：该文件只在 `DUILIB_DLL`
   或构建示例时被 include（`duilib/CMakeLists.txt:126-130`、`cmake/duilib_bin.cmake:14-16`）。
   vcpkg 关闭示例后，`DUILIB_SKIA_LIBS` / `DUILIB_SDL_LIBS` / `DUILIB_SKIA_LIB_PATH`
   **在根作用域并不存在**。install 模块必须自己解析，且只能复用纯函数规则文件。

### 1.5 材料来源与可用性（实现时的直接依据）

| 材料 | 来源 | 根作用域可见 | 备注 |
| :--- | :--- | :--- | :--- |
| duilib / 4 个第三方库 | 目标自身 | 是 | `install(TARGETS ...)` |
| Skia 目录 | `${DUILIB_SKIA_ROOT}/out/<variant>` | 目录变量是；`<variant>` 需自行计算 | 规则函数 `duilib_skia_variant_candidates()`（`cmake/duilib_skia_variants.cmake:29`） |
| Skia 库文件集 | 该目录下全部 `.lib` / `.a` | — | 与 `pack.py` 的 Skia 库收集一致（不是白名单） |
| SDL3 库 | `${DUILIB_SDL_PREFIX}` | 是（根选项已解析） | 库名 `duilib_sdl_lib_names()`、库目录 `duilib_sdl_lib_dir()`（`cmake/duilib_sdl_variants.cmake:62-82`） |
| SDL3.dll | `DUILIB_SDL_RUNTIME_DLL` | 是 | 仅 DLL 模式非空 |
| SDL3 头文件 | `<SDL3 前缀>/include/SDL3` | 是 | 与 SDK 一致（`pack.py:1279`），见下 |
| WebView2 | `duilib/third_party/Microsoft.Web.WebView2/build/native/{include,<arch>}` | 是（源码内） | 头 + `WebView2LoaderStatic.lib` + `WebView2Loader.dll` |
| 资源 | `<repo>/bin/resources` | 是 | `nim_duilib_copy_runtime(RESOURCES)` 依赖 |

关于 SDL3 头文件：全仓库 `duilib/` 下的 `*.h` 中没有任何 `#include <SDL3/...>`
（只有 `.cpp` 引用），内部 `Core/SDL_*.h` 也不随 SDK 转发（`pack.py:197-253` 的清单）。
也就是说 **duilib 的公共头不依赖 SDL3 头**；但 SDK 一直随包含 `include/SDL3`
（`pack.py:1279`），示例程序也直接调用 SDL API，因此 install 侧**仍应安装**
（`DUILIB_ENABLE_SDL=ON` 时），否则安装树与 SDK 出现无谓差异、下游直接写 SDL 代码会失败。
这一条只影响“是否与 SDK 对齐”，不影响 duilib 自身能否被消费。

### 1.6 当前 vcpkg 侧代价

> 改造前的状态（S4 已改为 `vcpkg_cmake_install()` +
> `vcpkg_cmake_config_fixup`，只保留两个功能限制类 POLICY）。

portfile 用 `build/pack.py` 产出 zip 再解包安装，靠 4 个 POLICY 通过
检查；其中两个 POLICY 存在的唯一原因是 CMake 配置落在
`lib/cmake/nim_duilib`。

---

## 2. 目标设计

### 2.1 目标

- `cmake --install` 产出与 `pack.py` 同构、可搬运的前缀（`include/` `lib/` `bin/`）。
- 导出导入目标 `nim_duilib::duilib`，配置脚本在导入后追加平台链接表。
- 安装树可被 `find_package(nim_duilib CONFIG REQUIRED)` 消费，
  `nim_duilib_copy_runtime` 可用。
- vcpkg portfile 退化为 `configure → build → install → config_fixup`。
- 不改变现有构建产物位置、命名，示例与 `pack.py` 零影响。

### 2.2 范围限制（必须写进文档与报错文案）

| # | 限制 | 原因 |
| :--- | :--- | :--- |
| D-1 | **仅单配置生成器**（Ninja / Makefiles）；多配置生成器直接 `FATAL_ERROR` | Skia 变体目录与 SDL3 前缀在多配置下是生成器表达式，`install(FILES)` 无稳定路径；vcpkg 全程单配置 |
| D-2 | **CEF 必须关闭**（`DUILIB_ENABLE_CEF=OFF`），否则 `FATAL_ERROR` | Windows 默认 CEF=ON，但 CEF 头/导入库/运行时目录的安装规则不在本期；漏装会让配置脚本声明 `HAS_CEF=1` 而下游编译失败 |
| D-3 | JPEG 不随安装树（`DUILIB_JPEG_TURBO=0`） | CMake 构建本就不链接 libjpeg-turbo（见 `pack.py` 中 `turbojpeg-static` 的处理说明），只有 MSBuild/SDK 路径带 `turbojpeg-static.lib` |
| D-4 | Unix 只 install、暂不进导出集（或延后到独立任务） | Linux/FreeBSD 的静态 `duilib` 有 PRIVATE 依赖（字体库、Wayland），见 R-1 |
| D-5 | 安装树不含 `docs/` `LICENSES/` `msvc/` `MANIFEST.txt` `SHA256SUMS` `VERSION` | 这些由发布流程承担，`pack.py` 仍是 Release SDK 唯一入口 |

D-2 的报错必须中英双语，并按既有约定走 `cmake/i18n/messages.json` 的消息键
（`cmake/duilib_i18n.cmake`），不要直接写死中文。

### 2.3 install 清单（修订版）

| 类别 | 内容 | 目标目录 | 条件 |
| :--- | :--- | :--- | :--- |
| 主目标 | `duilib`（静态或 DLL） | `ARCHIVE lib` / `RUNTIME bin` | 始终 |
| 第三方静态库 | `duilib-zlib` `duilib-png` `duilib-cximage` `duilib-webp` | `lib` | `if(TARGET ...)`，受 `DUILIB_BUILD_THIRD_PARTY` 影响 |
| Skia | `${Skia 目录}/*.lib`（MSVC）或 `*.a`（MinGW），整目录 | `lib` | 目录存在；报告缺失与 `pack.py` 一致 |
| SDL3 | `SDL3-static.lib`（静态）/ `SDL3.lib`（DLL 模式） | `lib` | `DUILIB_ENABLE_SDL` |
| SDL3 头 | `<SDL3 前缀>/include/SDL3` 整目录 | `include/SDL3` | `DUILIB_ENABLE_SDL`，与 SDK 对齐 |
| SDL3.dll | `DUILIB_SDL_RUNTIME_DLL` | `bin` | `DUILIB_ENABLE_SDL AND DUILIB_DLL` |
| WebView2 | `include/` 下头 + `WebView2LoaderStatic.lib` / `WebView2Loader.dll.lib` + `WebView2Loader.dll` | `include/duilib/third_party/...`、`lib`、`bin` | Windows |
| 头文件 | 裁剪后的 `duilib/**/*.h` | `include/duilib` | 与 `pack.py` 同一份清单（见 3.1） |
| 资源 | `<repo>/bin/resources` 整目录 | `bin/resources` | 始终（见 R-6） |
| CMake 接入 | `nim_duilibConfig.cmake` / `Helpers.cmake` / `PackageInfo.cmake` / `ConfigVersion.cmake` | `share/nim_duilib`（唯一落位；发布 SDK 仍用 `lib/cmake/nim_duilib`，配置脚本两种都兼容） | 始终 |
| 导出目标 | `nim_duilibTargets.cmake` | 同配置目录 | 仅 Windows（Unix 见 D-4；不设独立开关） |

不以 `GNUInstallDirs` 推导目录：固定 `include` / `lib` / `bin`，与 SDK 包和 vcpkg
约定一致，避免 `lib64`、多架构前缀带来的路径差异。

**Skia 变体选择必须同源**（这是最容易被忽略的返工点）：`/MT` 与 `/MD` 对应不同
`out/<variant>` 目录（`llvm.x64.release` vs `llvm.x64.release.md`），选错会在下游报
LNK2038。安装模块的取值顺序固定为：

1. 显式 `-DDUILIB_SKIA_LIB_SUBPATH=<variant>`（vcpkg portfile 已这样传）；
2. 否则用 `duilib_skia_variant_candidates()`（`cmake/duilib_skia_variants.cmake:29`）
   推导，变体名规则不在 install 侧另写一份。

同时建议把 `_duilib_check_deps_crt()`（`cmake/duilib_common.cmake:214-234`）的 CRT
一致性校验移植到安装期（或用 `dumpbin` 抽查一条），保证装出的 `duilib.lib` 与
`skia.lib` 运行库一致——这一项是 `f8bd394a` 解决过的问题，不应在 install 侧回退。
**现状**：S1 未把它做成安装期自动校验，一致性靠实测 `dumpbin /headers` 抽查
（S4 两个静态 triplet、S5 动态包各查一次），保留为后续可选增强。

### 2.4 配置与版本文件

**结论：保持单份纯 CMake 脚本，不引入 `configure_package_config_file`。**
理由（复核时发现，直接影响实现方式）：

- `pack.py` 用 `_render_template()` **原样**输出这两份文件，并拒绝任何残留的
  `@...@` 占位符（`build/pack.py:1834-1860`）；一旦引入 `@PACKAGE_INIT@`，
  SDK 打包会直接抛 `pkg.template_placeholder`。
- `vcpkg_cmake_config_fixup` 会把配置里
  `get_filename_component(PACKAGE_PREFIX_DIR "${CMAKE_CURRENT_LIST_DIR}/../..." ...)`
  统一改写成 `../../`（`E:\develop\vcpkg\ports\vcpkg-cmake-config\vcpkg_cmake_config_fixup.cmake:136-152`）。
  SDK 落位是三层（`lib/cmake/nim_duilib`，需要 `../../..`），install 落位是两层
  （`share/nim_duilib`，需要 `../..`）。**任何固定层数的推导都会在其中一边算错。**

因此包根推导统一改成“双候选 + 存在性探测”，且不使用会被改写的变量名模式：

```cmake
set(_nim_root "")
foreach(_nim_cand IN ITEMS "${CMAKE_CURRENT_LIST_DIR}/../.." "${CMAKE_CURRENT_LIST_DIR}/../../..")
    if(EXISTS "${_nim_cand}/include/duilib/duilib.h")
        get_filename_component(_nim_root "${_nim_cand}" ABSOLUTE)
        break()
    endif()
endforeach()
```

其余要点：

- 同一份配置要兼容两种形态：先 `include(.../nim_duilibTargets.cmake)`（存在才引入），
  再 `if(NOT TARGET nim_duilib::duilib)` 兜底创建 `INTERFACE IMPORTED` 目标（今天的
  SDK 形态），最后统一追加 `INTERFACE_INCLUDE_DIRECTORIES` /
  `INTERFACE_COMPILE_DEFINITIONS` / `INTERFACE_LINK_LIBRARIES` /
  `INTERFACE_LINK_OPTIONS`。文件开头保留的 `if(TARGET ...) return()` 只用于
  重复 include 的幂等短路，真正的“导入目标优先”由 targets 引入之后的 `NOT TARGET`
  判断承担——不能把兜底创建放在 targets 引入之前，否则导出目标会被顶掉。
- 追加属性一律用 `set_property(TARGET ... APPEND PROPERTY ...)`，不整体覆盖用户设置。
- 版本文件沿用 `pack.py:_build_config_version()` 的语义（同主版本、且不高于包版本），
  不用 `write_basic_package_version_file(SameMajorVersion)`：后者允许“包版本更低但
  主版本相同”的组合，与现状不一致。
- 版本号来源仍是 `duilib/duilib_version.h`（`DUILIB_VER_MAJOR/MINOR/PATCH/BUILD`），
  CMake 侧用 `file(STRINGS ... REGEX)` 解析，规则与 `pack.py` 的版本解析一致。

### 2.5 依赖传播

保持“两段式”，不做静态库合并：

```text
导出文件：  nim_duilib::duilib（Windows 静态时 INTERFACE_LINK_LIBRARIES 为空）
配置脚本：  zlib/png/cximage/webp → Skia 十件套 → SDL3 → WebView2 → 系统库
```

不复用 `_build_sdk_props`/`INTERFACE_LINK_LIBRARIES` 的自动推导，也不建议
`lib.exe /OUT` 合并：合并会把 Skia 的库内顺序约束转移到归档顺序，并抹掉
`dumpbin` 可核查的 CRT 证据。

导出目标自身只需显式补一项：

```cmake
target_include_directories(duilib PUBLIC $<INSTALL_INTERFACE:include>)
```

`/utf-8`、`cxx_std_20`、`DUILIB_SDL`/`DUILIB_CEF`/`DUILIB_WEBVIEW2`/`DUILIB_JPEG_TURBO`
**不加到目标上**，仍由配置模板追加：加了会改变仓库内示例的编译命令行
（示例目前自行设置 `DUILIB_SDL`/`DUILIB_WEBVIEW2`，见 `cmake/duilib_bin_windows.cmake:140,151`）。
其中 `DUILIB_CEF=0` 必须显式写入——`duilib_config.h:50-57` 在未定义该宏时**默认开启 CEF**，
漏写会让下游包含不存在的 CEF 头。

S3 里的 `add_library(nim_duilib::duilib ALIAS duilib)` **只解决目标名**；include 目录
在 S3 已拆分为 `PUBLIC` 的 `$<BUILD_INTERFACE:...>` / `$<INSTALL_INTERFACE:include>`，
但 `DUILIB_SDL` / `DUILIB_WEBVIEW2` / `DUILIB_CEF` 等宏仍只由配置模板追加，仓库内消费
继续走 `cmake/duilib_bin*.cmake`（它们自行设置这些宏，见
`cmake/duilib_bin_windows.cmake:140,151`）。

### 2.6 PackageInfo 字段与取值来源

字段名必须与 `pack.py:_build_package_info_cmake()`（`:2036-2062`）逐字一致，
因为 `build/sdk_test/CMakeLists.txt:118-141` 会对它们做一致性断言。

| 字段 | 安装期来源 |
| :--- | :--- |
| `VERSION` | `duilib_version.h` |
| `SYSTEM` | win / linux / macos / freebsd |
| `ARCH` | `DUILIB_TARGET_ARCH_RESOLVED` |
| `CONFIG` | `CMAKE_BUILD_TYPE`（D-1 保证单配置） |
| `TOOLCHAIN` | msvc / mingw / gcc / llvm |
| `MINGW_VARIANT` | `gcc` / `llvm`（MinGW 时） |
| `IS_DLL` | `DUILIB_DLL` |
| `HAS_SDL` / `SDL_KIND` | `DUILIB_ENABLE_SDL` 与实际装入的库文件名 |
| `HAS_WEBVIEW2` | Windows 且 loader 库已存在 |
| `HAS_JPEG` | 固定 0（D-3） |
| `HAS_CEF` / `CEF_SRC` / `CEF_WRAPPER` | 固定空 / 0（D-2） |
| `MSVC_RUNTIME` | `DUILIB_MD` → `MD` / `MT` |
| `RUNTIME_DLLS` | 已装入 `bin/` 的 DLL 名（`WebView2Loader.dll`、DLL 模式的 `SDL3.dll` 与 `duilib[_d].dll`） |

建议把“已装入 bin 的 DLL 集合”由 install 代码显式维护成列表（而不是 `file(GLOB)` 安装后
再回扫），保证 `RUNTIME_DLLS` 与实际内容天然一致。

### 2.7 `nim_duilib_copy_runtime` 的归属（问题 #10）

函数本身不改（`packaging/cmake/nim_duilibHelpers.cmake:26-56`），随配置一起安装；
需要保证 `NIM_DUILIB_ROOT` 与 `NIM_DUILIB_RUNTIME_DLLS` 两个全局属性在安装树里也有值
（前者由 2.4 的双候选推导给出，后者来自 PackageInfo）。macOS 的
`NIM_DUILIB_SDL_DYLIBS` 本期不动。

### 2.8 `BUILD_SHARED_LIBS` 支持（问题 #4）

现状：`add_library(${PROJECT_NAME} ${LIBRARY_SOURCES})`（`duilib/CMakeLists.txt:318`）
本身读 `BUILD_SHARED_LIBS`，但 DLL 所需的三件事只在 `DUILIB_DLL` 分支：
导出宏（`:391-392`）、依赖链接（`:394-421`）、产物命名与 SDL3.dll 复制
（`:372-388`、`:344-349`）。缺这些就是 275 个未解析符号的直接原因。

最小改法：在 `cmake/duilib_root_options.cmake:294-306` 让 `DUILIB_DLL` 默认跟随
`BUILD_SHARED_LIBS`（显式 `-DDUILIB_DLL=OFF` 可覆盖），保留“仅 Windows MSVC”限制。
落地时又收窄了一层：默认值只在 Windows MSVC 上跟随 `BUILD_SHARED_LIBS`，非 Windows
仍是显式 `STATIC`（`duilib/CMakeLists.txt`）——否则 `-DBUILD_SHARED_LIBS=ON` 这种
全局习惯会让 Unix 配置直接失败，或在没有验证过的平台上产出 `.so`。

vcpkg 侧的可行性已核实：`vcpkg_cmake_configure` 会按 triplet 链接方式自动传
`-DBUILD_SHARED_LIBS=ON/OFF`（`E:\develop\vcpkg\scripts\cmake\vcpkg_configure_cmake.cmake:177-185`），
所以 portfile 可以删掉 `-DBUILD_SHARED_LIBS=OFF` 与 `-DDUILIB_DLL` 的人工翻译。
四个第三方目标都是显式 `STATIC`，其共享库另有开关（zlib 用 `ZLIB_BUILD_SHARED`、
libpng 用 `PNG_SHARED`，均默认 OFF），因此 `BUILD_SHARED_LIBS` 只影响 `duilib` 自身。

---

## 3. 与现有流程的关系

| 流程 | 改造后定位 |
| :--- | :--- |
| `build/pack.py` → `dist/*.zip` | **保持为 Release SDK 唯一入口**：MANIFEST/SHA256SUMS、文档链接重写、示例与 macOS Bundle、CEF、msvc props、`--verify` 都在这里，不搬进 install |
| `cmake --install` | 新增能力，服务包管理器与“直接装到前缀”的用户，输出是子集 |
| 仓库内示例 | 不受影响 |

用户入口不必新增脚本：CMake 在存在 install 规则时会自动生成 `install` 目标，
`cmake --build <build-dir> --target install` 即可（等价 `cmake --install <build-dir>`）。
若需要与 `build.py build/deps/pack/doctor` 一致的参数拼装体验，可在 `build/build.py`
补一个 `install` 子命令（在子命令注册处追加），属可选体验项，不属本期范围。

### 3.1 头文件清单的单一来源

这是唯一必须防漂移的部件。推荐做法（改动小于“搬 60 行到 CMake”）：

1. 新增 `cmake/sdk_headers.json`：`exclude_files`（现有 `INTERNAL_HEADER_FILES` +
   `IMAGE_DECODER_HEADER_FILES`）、`exclude_dirs`（`RenderSkia/`）、按平台/开关的
   `WEBVIEW2_*` / `CEF_*` / `SDL_*` 分组。
2. CMake 用 `string(JSON)` 读取（与 `duilib_root_options.cmake` 读版本清单同一手法），
   Python 用 `json` 读取；`pack.py` 的收集逻辑不变，只换数据来源。
3. 加一条测试：`build/testing/test_pack.py` 现有用例覆盖打包；再补一条断言
   “JSON 展开后的头文件集合 == 旧常量集合”，保证迁移零差异。

阶段划分上，S1 先接受“CMake 侧一份列表、`pack.py` 保持原样 + 清单 diff 测试”，
S6 再收敛为 JSON。

**S6 已完成**：`cmake/sdk_headers.json` 现在是唯一数据源，键名按语义分组
（`internalHeaderFiles` / `imageDecoderHeaderFiles` / `excludeDirs` /
`windowsNoSdlHeaderFiles` / `nonWindowsHeaderFiles` / `nonWindowsHeaderDirs` /
`noCefHeaderFiles` / `noCefHeaderDirs` / `headerExtensions` /
`webview2IncludeDir`）。`pack.py` 的常量改为从它加载（对外名字不变，
`collect_headers` 的裁剪改由 `SDK_EXCLUDE_DIRS` + `SDK_HEADER_EXTENSIONS`
驱动），`cmake/duilib_install.cmake` 删除两份硬编码列表，改用
`_duilib_sdk_headers_list()` 读同一文件。实测：Release 静态安装树的 265 个头文件
与 `pack.collect_headers` 结果**逐项相同**（与 S1 的基线一致，迁移零差异）；
`test_pack.py::SdkHeaderManifestTests`（4 项）守护“清单 == pack 常量”、
“CMake 不再写死列表”、“CMake 读取的键都存在于清单”、“collect_headers 行为
符合清单”。

---

## 4. 对 vcpkg portfile 的简化效果

```cmake
vcpkg_cmake_configure(SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS -DDUILIB_DEPS_MODE=off -DDUILIB_PREFLIGHT=OFF
            -DDUILIB_BUILD_TESTS=OFF -DDUILIB_BUILD_EXAMPLES=OFF
            -DDUILIB_ENABLE_CEF=OFF -DDUILIB_INSTALL=ON
            -DDUILIB_SKIA_ROOT=... -DDUILIB_SKIA_LIB_SUBPATH=...)
vcpkg_cmake_build()
vcpkg_cmake_install()
vcpkg_cmake_config_fixup(PACKAGE_NAME nim_duilib CONFIG_PATH share/nim_duilib)
vcpkg_copy_pdbs()
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
```

| 现有内容 | 改造后 |
| :--- | :--- |
| `vcpkg_find_acquire_program(PYTHON3)` + 调 `pack.py` | 删除 |
| zip 产出/唯一性校验/解包 | 删除 |
| `foreach(include lib bin) file(INSTALL ...)` | 删除 |
| `file(REMOVE_RECURSE "${SOURCE_PATH}/lib")` | 保留（防御 `/MT` 与 `/MD` 混用，零成本） |
| `SKIP_MISPLACED_CMAKE_FILES_CHECK` | 预期可删（配置移到 `share/nim_duilib`） |
| `SKIP_LIB_CMAKE_MERGE_CHECK` | 预期可删（`config_fixup` 会把 `lib/cmake` 整个删掉，见其实现 `:46-77`） |
| `DLLS_IN_STATIC_LIBRARY` | **保留**：静态包 `bin/` 有 `WebView2Loader.dll` 与 `resources/` |
| `MISMATCHED_NUMBER_OF_BINARIES` | **保留**：单配置安装，release/debug 的 `bin/` 不对称 |
| `-DBUILD_SHARED_LIBS=OFF` + `-DDUILIB_DLL` 翻译 | 删除（见 2.8） |
| `usage` + `vcpkg_install_copyright` | 保留 |

**两处原先的误判已被 S4 实测纠正**：

- portfile 曾写“CMake 只会按 `<prefix>/lib/cmake/<包名>` 查找”。这个说法不完整：
  CMake 的 config 模式搜索路径还包含 `<prefix>/(lib|lib*|share)/<name>*/`，
  `share/nim_duilib` 正是匹配 `share/<name>*` 的落位。真正需要保留的是“目录名必须是
  `nim_duilib`（下划线）而不是 `nim-duilib`（连字符）”，因此 `config_fixup` 必须显式给
  `PACKAGE_NAME nim_duilib`（默认值是 `${PORT}`，即 `nim-duilib`，会落错目录）。
  S4 已按此改写 portfile 注释。
- “vcpkg 的 misplaced 检查是否接受 `share/<PACKAGE_NAME>` ≠ `share/<PORT>`”已由 S4
  实测确认：去掉 `SKIP_MISPLACED_CMAKE_FILES_CHECK` 与 `SKIP_LIB_CMAKE_MERGE_CHECK`
  后两个静态 triplet 均安装成功，两个策略不再需要。

---

## 5. 实施顺序

| 步骤 | 内容 | 完成判据（DoD） |
| :--- | :--- | :--- |
| S1 | 新增 `cmake/duilib_install.cmake` + `option(DUILIB_INSTALL OFF)`：主目标、4 个第三方库、Skia、SDL3、WebView2、头文件、资源、配置四件套；D-1/D-2 报错（**已完成**） | 默认配置不产生任何 install 规则；`-DDUILIB_INSTALL=ON` 后 `cmake --install --prefix <tmp>` 成功；`include/` 与 `lib/*.lib` 与 `pack.py` 产出做逐项 diff（仅允许 D-3/D-5 差异） |
| S2 | 配置脚本改造：双候选包根、`OPTIONAL` 引入 targets、属性 `APPEND`；版本文件语义对齐（**已完成**） | SDK 包（`lib/cmake`）与安装树（`share`）两处 `find_package` 都能拿到正确的 `nim_duilib_ROOT`、`INCLUDE_DIR`、版本号 |
| S3 | `install(TARGETS duilib EXPORT nim_duilibTargets)` + `target_include_directories(... $<INSTALL_INTERFACE:include>)`；加 `add_library(nim_duilib::duilib ALIAS duilib)`（**已完成**） | 导出文件不含源码树路径；`build/sdk_test` 在安装树上编译、链接、运行通过 |
| S4 | portfile 切换为 `vcpkg_cmake_install()` + `config_fixup`（**已完成**） | `x64-windows-static`（/MT）与 `x64-windows-static-md`（/MD）重装后 `test_package` 通过；`lib/cmake` 目录确实消失 |
| S5 | `DUILIB_DLL` 跟随 `BUILD_SHARED_LIBS`；portfile 去掉人工翻译（**已完成**） | `x64-windows`（动态）安装后下游可运行；`RUNTIME_DLLS` 与实际一致 |
| S6（可选） | 头文件清单收敛到 `cmake/sdk_headers.json`；`pack.py` 改数据来源（**已完成**） | 迁移前后 SDK 头文件集合完全一致（测试断言） |

S1–S2 默认关闭、纯增量，可独立验收；S3 起才改变外部可见行为。
Unix（D-4）不排在这些步骤里。

**实施进展**：S1 已完成（`cmake/duilib_install.cmake` + `DUILIB_INSTALL`，默认 OFF）。
Windows x64 / MSVC / Release 实测：`cmake --install` 产出的头文件集合与 `pack.py`
完全一致（265 个，含 WebView2），`lib/` 为 5 个自有库 + 10 个 Skia 库 + 2 个 WebView2
loader，`bin/` 为 `resources/` + `WebView2Loader.dll`；`build/sdk_test` 在该安装树上
`find_package`、编译、链接、运行期复制全部通过；D-1（多配置）与 D-2（CEF 未关闭）
两条报错路径已实测。头文件清单的一致性最初由
`build/testing/test_pack.py::InstallRulesHeaderConsistencyTests` 静态守护，S6 之后由
`SdkHeaderManifestTests` 守护（清单单一来源）。

**S2 已完成**：`nim_duilibConfig.cmake` 的包根改为“候选 + 存在性探测”
（`<root>/lib/cmake/nim_duilib` 与 `<root>/share/nim_duilib` 同时兼容，也不受
`vcpkg_cmake_config_fixup` 改写固定层数的影响）；安装树的 CMake 文件改落
`share/nim_duilib`，`lib/cmake` 不再生成；`nim_duilibTargets.cmake` 以 `OPTIONAL`
引入，缺失时退化为 `INTERFACE IMPORTED`，其余属性一律 `APPEND`。
实测三种形态全部通过：`share` 落位、`lib/cmake` 落位（模拟发布 SDK）、以及人工
合成的 targets 文件（模拟 S3 产物，链接仍成功）；`build/sdk_test` 的 SDK 根探测
已同步支持两种落位。回归：`test_pack` 112 项、`test_build` 120 项、
`sdl_dll_link_check` 3 项全过。

**S3 已完成**：`duilib` 的 include 目录拆成公开/私有两部分——对外只有
`$<BUILD_INTERFACE:<仓库根>>` 与 `$<INSTALL_INTERFACE:include>`，Skia/SDL/CEF 的
源码树路径仍是 PRIVATE；新增 `add_library(nim_duilib::duilib ALIAS duilib)`；
`install(TARGETS duilib EXPORT nim_duilibTargets)` 与
`install(EXPORT ... NAMESPACE nim_duilib:: DESTINATION share/nim_duilib)` 只在
Windows 建立（Unix 见 D-4，配置脚本会自动退化为 `INTERFACE IMPORTED`）。
实测：导出的 `nim_duilibTargets.cmake` 不含任何源码树路径，
`INTERFACE_INCLUDE_DIRECTORIES` 为 `${_IMPORT_PREFIX}/include`，
`TYPE=STATIC_LIBRARY` 且 `$<TARGET_FILE:nim_duilib::duilib>` 解析到
`<prefix>/lib/duilib.lib`；`build/sdk_test` 在安装树上配置、编译、链接、**运行**
全部通过（`SDK_TEST_RESULT=ok`）；全量构建 682 个目标（含示例与单测）通过，
`ctest` 41/41、`test_pack` 112、`test_build` 120、`sdl_dll_link_check` 3 全过。

**S4 已完成**：portfile 改为 `vcpkg_cmake_install()` +
`vcpkg_cmake_config_fixup(PACKAGE_NAME nim_duilib CONFIG_PATH share/nim_duilib)`，
删除 `vcpkg_find_acquire_program(PYTHON3)`、`pack.py` 调用、zip 解包与
`file(INSTALL)` 中转，并去掉 `SKIP_MISPLACED_CMAKE_FILES_CHECK`、
`SKIP_LIB_CMAKE_MERGE_CHECK` 两个策略（`DLLS_IN_STATIC_LIBRARY`、
`MISMATCHED_NUMBER_OF_BINARIES` 属功能限制，保留）；`vcpkg.json` 补
`vcpkg-cmake-config` 依赖。实测 `x64-windows-static`（/MT）与
`x64-windows-static-md`（/MD）重装均成功，包内为 `share/nim_duilib/` 6 个 CMake
文件（含 `nim_duilibTargets.cmake`）+ 17 个库 + 265 个头文件 + `bin/resources`
与 `WebView2Loader.dll`，`lib/cmake` 不再存在；两个 triplet 的 `test_package`
均配置、链接、运行通过（版本号取自 PackageInfo，资源复制到位）。
本地验证要点（当时用端口目录内的 `skia-path.txt` 旁路指向本机 Skia；该旁路已在
port 内自编译 Skia 后删除，见 `docs/misc/Vcpkg-Integration-Gaps.md` 第 3 节）。

**S5 已完成**：`DUILIB_DLL` 的默认值改为跟随 `BUILD_SHARED_LIBS`（显式
`-DDUILIB_DLL=ON/OFF` 仍可覆盖），因此外部构建系统只需设置标准变量。四个第三方
目标都是显式 `STATIC`、其共享库由各自开关控制（`ZLIB_BUILD_SHARED` / `PNG_SHARED`
默认 OFF），`BUILD_SHARED_LIBS` 不影响它们，因此根 CMakeLists 不需要任何额外干预。
portfile 删除了
`-DDUILIB_DLL` 与 `-DBUILD_SHARED_LIBS=OFF` 两处人工翻译，只保留
`-DDUILIB_MD`（由 `VCPKG_CRT_LINKAGE` 决定）与非 Windows 动态库的报错。
实测本地 `-DBUILD_SHARED_LIBS=ON`：产出 `bin/duilib.dll` + `lib/duilib.lib`，
PackageInfo 为 `IS_DLL=1`、`MSVC_RUNTIME=MD`、
`RUNTIME_DLLS="duilib.dll;WebView2Loader.dll"` 且与实际 `bin/` 一致，消费端
`dll=1`、`SDK_TEST_RESULT=ok`；vcpkg `x64-windows` 安装后包内同样为
`bin/duilib.dll` + 导入库，`test_package` 运行通过（vcpkg applocal 自动复制 DLL）；
静态配置仍为 `DUILIB_DLL=OFF`。

**P1（versions 基线）已完成**：新增 `build/vcpkg_versions.py`（`--check` /
`--update` / `--force`），由它计算端口目录的 `git-tree` 并生成
`packaging/vcpkg/versions/n-/nim-duilib.json` 与 `baseline.json`（目录布局与
vcpkg 主仓库一一对应，`git-tree` 为内容哈希、与位置无关，可在提交前算好）。
实测：`git rev-parse HEAD:ports/nim-duilib` 与脚本结果一致
（`e6984290…`，`skia-path.txt` 因 `.gitignore` 不计入）；把
`ports/nim-duilib` 与 `versions/` 镜像到一个 git 仓库根后，
`vcpkg install --dry-run` 正确解析出
`nim-duilib:x64-windows-static@1.0.2026.1225 -- git+<镜像>@e6984290…`；
`--update` 幂等、同版本内容变化时默认拒绝覆盖（提示递增 `port-version`）。
`build/testing/test_build.py::VcpkgVersionsTests` 守护文件格式、baseline 与
`git-tree` 一致性。Debug 布局修复改动了 portfile 内容，按 vcpkg 规则把
`port-version` 递增到 `1`（versions 文件新增一条同版本条目，旧条目保留）。

**Debug 回归（补充验证，Release 之外的另一半）**：Debug 的 Skia 变体、产物命名与
`RUNTIME_DLLS` 与 Release 完全不同，单独验证：

- 静态 Debug（`-DCMAKE_BUILD_TYPE=Debug` + `DUILIB_INSTALL=ON`）：`lib/` 为 5 个自有库 +
  10 个 `llvm.x64.debug` 的 Skia 库 + 2 个 WebView2 loader；PackageInfo 为
  `CONFIG=Debug`、`MSVC_RUNTIME=MT`、`IS_DLL=0`；`dumpbin /directives` 显示
  `duilib.lib`、`skia.lib`、`duilib-zlib.lib` 都是 `LIBCMTD`（未误取 `.debug.mdd`）；
  `sdk_test` 在 Debug 下编译、链接、运行通过。
- DLL Debug（`BUILD_SHARED_LIBS=ON`）：产出 `bin/duilib_d.dll`，PackageInfo 为
  `IS_DLL=1`、`RUNTIME_DLLS="duilib_d.dll;WebView2Loader.dll"`——`_d` 命名由
  `$<TARGET_FILE_NAME:duilib>` 自动带出（R-8 成立）；Skia 取 `.debug.mdd`
  （`msvcrtd`）与 `MSVCRTD` 一致；消费端 `dll=1`、`SDK_TEST_RESULT=ok`，运行期复制
  同时带上 `duilib_d.dll` 与 `WebView2Loader.dll`。
- 注意：`VCPKG_BUILD_TYPE` 是 triplet 变量，用环境变量设置**不生效**（实测仍构建
  Release）；要用 overlay triplet 写 `set(VCPKG_BUILD_TYPE debug)`。
- vcpkg 单配置 Debug 包（`VCPKG_BUILD_TYPE=debug`）初测失败，暴露两个真实缺陷，已修：
  1. `vcpkg_cmake_config_fixup` 以 `share/nim_duilib` 为权威副本，并会删除
     `debug/share/nim_duilib` 下的 `*Config.cmake` / `*ConfigVersion.cmake` /
     `*Targets.cmake`；debug-only 包的产物全在 `debug/` 下，结果包内一份 Config 都不剩
     （`find_package` 直接失败）。portfile 在 fixup 之前把 `include` / `bin` / `share`
     复制到包根，`lib` 仍留在 `debug/lib` 由 fixup 改写导入路径。
  2. 导入目标的 `INTERFACE_INCLUDE_DIRECTORIES` 是 `${_IMPORT_PREFIX}/include`，配置脚本
     又把 `nim_duilib_LIB_DIR` 固定为 `<root>/lib`；debug-only 布局下后者不存在。配置脚本
     已增加“`<root>/lib` 不存在且 `<root>/debug/lib` 存在则切换”的回退。
  修复后 Debug `test_package` 配置、链接、运行通过（`version`/`resources` 正常）；
  Release 侧用同一份配置脚本复跑 `test_package` 仍通过，确认回退逻辑不影响常规布局。

关于 S3 的收益要写清楚，避免被当成“可有可无”而跳过后又返工补：发布 SDK（`pack.py`
产物，无 `nim_duilibTargets.cmake`）的 `nim_duilib::duilib` 仍是
`INTERFACE IMPORTED`，没有 `IMPORTED_LOCATION`，因此
`$<TARGET_FILE:nim_duilib::duilib>`、`get_target_property(... TYPE)` 这类用法不可用，
下游只能拿到“名字”，拿不到“库文件”。`install(EXPORT)` 生成的静态/共享导入目标能提供
这些信息（安装树已具备，见实施进展），且不改变链接结果（依赖表仍由配置模板追加）。

---

## 6. 风险与缓解

| # | 风险 | 说明 | 缓解 |
| :--- | :--- | :--- | :--- |
| R-1 | Unix 导出图不干净 | Linux/FreeBSD 静态 `duilib` 的 PRIVATE 依赖会变成 `$<LINK_ONLY:...>`；`find_library` 得到绝对路径会被写进导出文件，不可搬运 | 先只做 Windows 导出（D-4）；Unix 后续改成名字或 `find_dependency`，或只 install 不 export |
| R-2 | install 模块误用根作用域变量 / 选错 Skia 变体 | `DUILIB_SKIA_LIBS`/`DUILIB_SDL_LIBS` 在关闭示例时未定义（1.4 第 5 条），静默得到空清单；Skia 变体再实现一次就会与 `/MT`、`/MD` 脱节 | 只用 `duilib_skia_variant_candidates()` / `duilib_sdl_lib_names()` / `duilib_sdl_lib_dir()`；显式 `DUILIB_SKIA_LIB_SUBPATH` 优先；缺库时报错而非告警；安装期做一次 CRT 一致性校验 |
| R-3 | 头文件双清单漂移 | CMake 与 `pack.py` 各一份裁剪规则 | S1 加清单 diff 测试；S6 已收敛到 `cmake/sdk_headers.json` 单一数据源 |
| R-4 | 配置脚本落位回归 | 固定层数推导必然在其中一种落位算错，且 `config_fixup` 会改写固定模式 | 2.4 的双候选探测；两份落位各跑一次 `sdk_test` |
| R-5 | 多配置生成器 | Skia/SDL 路径是生成器表达式，`install(FILES)` 无稳定路径 | D-1 直接报错，指向 `pack.py` |
| R-6 | 资源内容与 SDK 不一致 | `pack.py` 在非示例包里裁剪 `themes/default`（`:378-383`），install 装全量 | 文档写明差异；如需要，S1 加 `DUILIB_INSTALL_RESOURCES_MINIMAL` 复用同一裁剪规则 |
| R-7 | CEF 漏装但声明支持 | 配置脚本按 PackageInfo 写 `DUILIB_CEF`，宏默认开启 | D-2 强制 `CEF=OFF` + 安装期断言；`sdk_test` 用 `SDK_EXPECT_HAS_CEF=0` 兜底 |
| R-8 | DLL 命名与导入库位置 | 产物名带 `_d`（`RUNTIME_OUTPUT_NAME` 生成器表达式），`ARCHIVE_OUTPUT_NAME` 固定 `duilib` | S5 用目录清单 + `dumpbin /headers` 核对；`RUNTIME_DLLS` 显式列表而非回扫 |
| R-9 | 追加属性覆盖用户设置 | 配置脚本历史上用 `set_target_properties(... PROPERTIES)` 整体写入 | 统一改 `APPEND`；`INTERFACE_LINK_OPTIONS` 与 `INTERFACE_COMPILE_OPTIONS` 同样处理 |
| R-10 | 安装树被误当 Release SDK | 缺 `docs/`、`LICENSES/`、`msvc/`、`MANIFEST.txt` | 在 `docs/Getting-Started-CMake.*` 与 portfile `usage` 里写明边界（D-5） |

---

## 7. 已证实 / 未验证

已证实（本轮复核新增，实施时不必重复验证）：

- 全仓库无生效 `install()`/`export()`，`zlib`、`libpng` 的 install 已被开关屏蔽。
- Windows 静态 `duilib` 无链接依赖；SHARED 的 PRIVATE 依赖不进导出文件。
- 公共头文件不引用 SDL3，也不引用 Skia；WebView2 头通过仓库相对路径引用。
- `duilib_config.h` 在未定义 `DUILIB_CEF` 时默认开启 CEF。
- `pack.py` 原样输出配置脚本并拒绝 `@...@` 占位符。
- `vcpkg_cmake_config_fixup` 会把 `PACKAGE_PREFIX_DIR` 的层数改写成 `../../`，并删除 `lib/cmake`。
- vcpkg 按 triplet 自动传 `BUILD_SHARED_LIBS`。
- vcpkg 的 misplaced 检查接受 `share/nim_duilib`（`PACKAGE_NAME` ≠ `PORT`）：S4 去掉
  两个 SKIP 策略后静态 triplet 安装成功。
- 安装树的链接需求与 SDK 包等价：S4/S5 的 `test_package` 在三个 triplet 上完成
  配置、链接与运行。
- 安装树与 SDK 包的 `lib/` 在 Windows Release 上逐字节一致：同一份构建产物分别经
  `cmake --install` 与 `build/pack.py` 收集，17 个库文件（4 个第三方 + `duilib.lib`
  + 10 个 Skia + 2 个 WebView2）SHA256 全等。
- 安装期 CRT 一致性校验已生效：`cmake/duilib_install.cmake` 读取 Skia 变体目录里的
  `.duilib-crt` 标记并与当前工具链比对，标记不一致时配置阶段直接报错
  （用伪造标记 `md-release → msvc-mt` 实测触发）。

未验证（需实测）：

- 安装树与 SDK 包的 `lib/` 在 Unix（含 SDL3 动态库）上是否一致：Windows 安装树与
  SDK 的 Skia 复制路径同源，SDL3 只在 Unix 参与，本轮无 Linux 环境。

---

## 8. 验收用例矩阵

复用 `build/sdk_test`（已校验元数据、按特性编译头文件用例、复制运行期与资源）：

| 用例 | 输入 | 期望 |
| :--- | :--- | :--- |
| U-1 安装树定位 | `CMAKE_PREFIX_PATH=<install prefix>`，`find_package(nim_duilib CONFIG REQUIRED)` | `sdk_test` 已同时探测 `lib/cmake/nim_duilib` 与 `share/nim_duilib`（`build/sdk_test/CMakeLists.txt:79-88`，S2 已完成） |
| U-2 静态 /MT | `x64-windows-static` 安装树 | 编译、链接、运行通过；`SDK_EXPECT_MSVC_RUNTIME=MT` |
| U-3 静态 /MD | `x64-windows-static-md` 安装树 | 同上；`MT`→`MD` |
| U-4 动态 | `x64-windows` 安装树 | 运行期目录含 `duilib.dll`；启用 SDL 时另含 `SDL3.dll`；`SDK_EXPECT_IS_DLL=1` |
| U-5 宏一致性 | 消费者 TU 里 `#if defined(DUILIB_BUILD_FOR_CEF)` | 安装树为关闭状态（未定义或 0） |
| U-6 资源 | `nim_duilib_copy_runtime(... RESOURCES)` 后运行 | `resources/` 与 exe 同级，界面可加载 |

---

## 9. 结论

- **范围可控**：两种模式下导出集都只有 `duilib` 本身，成本集中在“把 Python 的
  材料清单搬到 CMake”和“配置脚本双落位兼容”。
- **两个先决条件已按预期落地**：单配置限制（D-1）与配置脚本“纯文件 + 双候选探测”
  的实现方式（2.4），两者都是本轮返工风险最高的点。
- **已全部实施**：S1–S6 与 P1 完成并实测（Windows 三个 triplet + 安装树消费端）；
  此后的收尾项也已完成——Debug 回归（本地静态 / DLL / vcpkg debug-only）、安装期 CRT
  一致性校验、vcpkg port 内自编译 Skia（四种 triplet 实测）、Conan recipe 对齐
  （含 `test_package`）。进度明细见第 0 节。
- **剩余都不是代码问题**：进 vcpkg 主仓库只差“先发一个含 `install()` 的新 tag”；
  Unix 导出（D-4）需要 Linux 环境；多配置生成器（D-1）仍是有意限制。
- **不建议**：`lib.exe /OUT` 合并静态库、用 `install()` 承接发布职责、
  在 CEF 未实现安装规则前打开 CEF、把多配置生成器纳入首期范围。

---

## 10. 待处理事项汇总（2026-12-28）

> 代码侧（S1–S6、P1、Debug 回归、CRT 校验、port 内自编译 Skia、Conan 对齐）已全部完成；
> 下表是仍需跟进的事项。
>
> **发版节奏（2026-12-28）**：暂不发布新 tag——仍有未完成工作（如
> `Build-Deps-Hardening-Plan.md` 的 S2）与测试缺口（非 Windows triplet、Unix 安装树
> 一致性、Release 全量回归等）。因此下表的第 1、2 项从“阻塞”改为“后续”，
> 等这些工作关闭后再启动发版与 PR。

| # | 事项 | 状态 | 前置 / 说明 |
| :--- | :--- | :--- | :--- |
| 1 | ~~发一个含 `install()` 的新 tag~~ | **已完成**（2026-12-29） | `v1.0.2026.1229` 已发布，含 `cmake/duilib_install.cmake` 与 `cmake/sdk_headers.json` |
| 2 | 更新 portfile `REF`/`SHA512` 与 `versions/` 并提 vcpkg PR | 配方已同步，PR 待提交 | `version-string`、`REF`、`SHA512`、`versions/` 已对齐 `v1.0.2026.1229`；剩 fork + PR |
| 3 | Unix 安装树与 SDK 包 `lib/` 一致性复核 | 待验证 | 需 Linux 环境（SDL3 只在 Unix 参与安装） |
| 4 | D-4 Unix 导出（`install(EXPORT)` 扩展到 Unix） | 未开始 | 需先解决 R-1（`$<LINK_ONLY>` 与绝对路径），需 Linux 环境 |
| 5 | D-1 多配置生成器支持 `install()` | **不做（有意限制）** | Conan 侧已改用单配置生成器 Ninja 走上 `cmake.install()` |
| 6 | CI 端到端（vcpkg 三 triplet + `test_package`） | **不做** | 2026-12-28 决定；六种 triplet 已本地实测 |
| 7 | 二进制缓存命中时的包体积与还原耗时 | **已完成**（2026-12-28） | `Vcpkg-Integration-Gaps.md` 第 6.1 节：还原 9~10 s（源构建 13~14 min），zip 约 116~120 MB |
