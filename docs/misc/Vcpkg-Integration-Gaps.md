# vcpkg 集成问题清单（构建系统不做修改时）

> 状态：分析记录（2026-12-27，含同日修订）
> 前提：`build/build.py` + `cmake/*.cmake` + `duilib/CMakeLists.txt` 一行都不改，
> 只用 `packaging/vcpkg/ports/nim-duilib` 现有 portfile 去接入 vcpkg
> 定位：**Skia 与 SDL3 是 nim_duilib 的私有依赖**——由 nim-duilib port 自己下载、
> 自己编译、产物并入本包，不对下游暴露 `find_package(Skia)` / `find_package(SDL3)`
> 结论速览：在当前形态下「能装上但依赖全外置」；改成私有依赖后，问题从 14 条收敛为
> 3 项落地工作 + 4 项仍存限制（详见第 3、4 节）

**Executive summary** — vcpkg separates *download* from *build*: fetching is allowed
(via `vcpkg_from_*`, SHA512-checked and cached in `downloads/`), while the build phase
must run offline. Skia and SDL3 are **private dependencies** of nim-duilib, so the port
may fetch, compile and merge them into its own package; downstream only sees
`nim_duilib::duilib`. That removes the need for separate ports or exposing source trees,
and reduces the real work to three items: move fetching to the download phase, compile
inside the port, and propagate static-link dependencies (plus system libs) to consumers.

---

## 1. 根因

vcpkg 把依赖获取拆成两个阶段：

| 阶段 | 是否联网 | 行为 |
| :--- | :--- | :--- |
| 下载阶段 | 允许 | `vcpkg_from_github` / `vcpkg_download_distfile` / `vcpkg_from_git` 拉取源码包，按 SHA512 校验后缓存到 `<vcpkg>/downloads/`，可用 asset cache 与 `--only-downloads` 预取 |
| 构建阶段 | 要求零联网 | `vcpkg_cmake_configure` / `vcpkg_cmake_build` 只做编译，不得再触发下载 |

`nim_duilib` 自身源码正是走前者：portfile 第 26 行
`vcpkg_from_github(REF "v${VERSION}" SHA512 1260e44e… HEAD_REF develop)`。

冲突点在于：现有构建系统的中心任务是「在仓库外把 Skia / SDL3 拉下来并编译好」
（`cmake/duilib_deps_run.cmake`，53 KB），这件事发生在**构建阶段**。它既不满足
「下载与构建分离」，也无法在 `--only-downloads` 预取后离线构建、或复用二进制缓存
的环境里工作。

注意这里**不存在**“依赖必须由独立 port 提供”的约束：Skia/SDL3 作为私有依赖，
同样可以满足规范——只要它们的下载发生在下载阶段、编译发生在构建阶段（离线）。

## 2. 私有依赖形态的目标架构

```text
portfile 执行序（同一个脚本，两个阶段）
  ① 下载阶段
     vcpkg_from_github(google/skia, REF <commit>)        源码
     vcpkg_download_distfile(build/skia_patch/*.src.zip) 补丁 + bin/gn.exe + bin/ninja.exe
     vcpkg_from_github(libsdl-org/SDL, REF <tag>)        SDL3 源码
  ② 构建阶段（零联网）
     gn gen out/<variant> --args=…（与 duilib_deps_run.cmake 同一套参数）
     ninja -C out/<variant>
     cmake -S <SDL3 源码> -B …（用 vcpkg 传入的 triplet 工具链）
  ③ 安装
     duilib 本体（现有 SDK 布局）+ skia.lib + SDL3-static.lib
     nim_duilibConfig.cmake 里把两者与系统库写进 INTERFACE_LINK_LIBRARIES
```

可行性的核心依据（已核实）：duilib 编译 Skia 时把几乎所有可选外部依赖都关了
（`cmake/duilib_deps_run.cmake:236-253`）：

```text
skia_use_icu=false            skia_use_libpng_decode/encode=false
skia_use_zlib=false           skia_use_libjpeg_turbo_decode/encode=false
skia_use_libwebp_decode/encode=false   skia_use_wuffs=false
skia_use_partition_alloc=false         skia_enable_pdf=false
skia_use_xps=false            skia_enable_fontmgr_win_gdi=false
skia_use_expat=true + skia_use_system_expat=false
```

因此下载阶段只需要 **skia 源码 + 补丁归档（expat 与 gn/ninja 都在归档内）** 两个包，
不需要 piex / dng / partition_alloc / wuffs 等 googlesource externals。

私有依赖成立的前提（已核实）：公开头不泄漏 skia/SDL 类型——`duilib/Render/*.h`
零 skia 头引用，`duilib_config.h` 里 SDL 仅出现在 `#if (DUILIB_SDL)` 宏分支。

## 3. 落地清单（3 项）

| # | 事项 | 细节 |
| :--- | :--- | :--- |
| L-1 | 下载前移 | skia 源码、补丁归档、SDL3 源码三者在下载阶段用 `vcpkg_from_github` / `vcpkg_download_distfile` 取齐并校验；构建阶段禁止任何联网 |
| L-2 | port 内编译 | Skia 用补丁归档自带的 `bin/gn.exe` + `bin/ninja.exe`（避开 `vcpkg-tool-gn` 的 CIPD 下载）；`gn args` 与 `duilib_deps_run.cmake` 保持一致，并把 triplet 的编译器与 CXX 标志通过 `extra_cflags_cc` 传入（与 vcpkg 官方 skia port 同一做法）；SDL3 直接 `vcpkg_cmake_configure/build` |
| L-3 | 链接传播 | 下游链接 `nim_duilib::duilib` 时必须连带 `skia.lib`、`SDL3-static.lib` 与系统库（`dwrite`、`d3d12`、`opengl32`、`windowscodecs` 等）。两种做法：装进包内并写入 `nim_duilibConfig.cmake` 的 `INTERFACE_LINK_LIBRARIES`（推荐）；或用 `lib.exe /OUT` 合并成单一 `duilib.lib` |

两个边界：

- **SDK include 裁剪**：portfile 安装 SDK 的 `include/lib/bin`。若 `include/` 内含
  `duilib/RenderSkia/*.h`，下游一旦包含就需要 skia 头 → 必须一并安装 skia 头；
  反之把这些内部头从安装集裁掉，包更干净。以 `pack.py` 产出的 SDK 目录为准。
- **DLL 模式的运行期**：`SDL3.dll` 需随包进 `bin/`，现有
  `nim_duilib_copy_runtime` 已覆盖该路径。

## 4. 问题清单（14 条的状态重排）

### 4.1 本形态下已消解

| # | 原问题 | 消解原因 |
| :--- | :--- | :--- |
| 2 | Skia 靠 `skia-path.txt` 绝对路径旁路 | 改为 port 内下载，不再需要用户预置路径 |
| 5 | ~~CRT 由 `DUILIB_MD` 单控，变体与 triplet 必须匹配~~ **已解决**（`f8bd394a`） | portfile 按 `VCPKG_BUILD_TYPE` 与 `VCPKG_CRT_LINKAGE` 自动选择 Skia 变体（`<prefix>.release` / `.release.md` / `.debug` / `.debug.mdd`）；`dumpbin` 确认 `x64-windows-static` 与 `x64-windows-static-md` 两个包内 `duilib.lib`、`skia.lib` 的 CRT 均一致 |
| 12 | vcpkg 官方 skia 为 m148、本仓库 m142，路线已关闭 | 私有编译用本仓库自己的 m142 线，与官方 port 无关 |

### 4.2 仍然阻断（进主仓库前必须解决）

| # | 问题 | 事实依据 |
| :--- | :--- | :--- |
| 1 | ~~上游无 `install()` / `export()`~~ **已消解**（`Install-Export-Assessment.md` S1–S4） | 原本 grep 不到 `install(` / `export(`，portfile 只能手工 `file(INSTALL)` 并用 4 个 POLICY 跳过检查。现由 `cmake/duilib_install.cmake` 提供标准安装与导出目标（`nim_duilib::duilib`），portfile 改为 `vcpkg_cmake_install()` + `config_fixup`，两个 POLICY 已移除 |
| 3 | ~~无 `versions` 基线~~ **已消解** | 已补 `packaging/vcpkg/versions/n-/nim-duilib.json` 与 `baseline.json`，由 `build/vcpkg_versions.py` 维护（`--check` / `--update`）；`git-tree` 已实测可被 vcpkg 从 git registry 解析 |

### 4.3 需 portfile 适配（可工作，但依赖现有绕行手段）

| # | 问题 | 说明 |
| :--- | :--- | :--- |
| 4 | ~~上游不原生支持 `BUILD_SHARED_LIBS=ON`~~ **已消解**（S5） | 原本 DLL 必须走 `-DDUILIB_DLL`，否则 275 个未解析符号；现 `DUILIB_DLL` 默认跟随 `BUILD_SHARED_LIBS`，portfile 不再传 `-DDUILIB_DLL` |
| 6 | 输出路径固定 `<源码>/lib/<arch>/<Config>` | 每轮配置前需 `REMOVE_RECURSE lib/`，否则 `/MT` 与 `/MD` 产物混用 |
| 7 | 包是单配置的 | Debug 与 Release 需两个安装根 |

### 4.4 功能限制

| # | 问题 |
| :--- | :--- |
| 8 | `sdl3` 特性不可用：上游从 `<deps>/SDL3/<variant>` 取库，不走 `find_package(SDL3)`（私有编译后可作为内部实现绕开，但“用 vcpkg 的 sdl3 port”仍不可行） |
| 9 | CEF 固定关闭 |
| 10 | `nim_duilib_copy_runtime(... RESOURCES)` 不在任何导出目标内，下游可用性取决于手工 config |

### 4.5 机制与可观测性

| # | 问题 |
| :--- | :--- |
| 11 | `DUILIB_DEPS_MODE` 必须固定 `off`：`duilib_deps_run.cmake` 在构建阶段联网，与“下载/构建分离”冲突；私有依赖形态下，这段逻辑由 portfile 重跑，不再由上游 CMake 执行 |
| 13 | `build.py doctor` / `deps --dry-run` 对下游不可见 |
| 14 | CI 无 vcpkg 端到端验证 |

## 5. 结论与最小必要修改

私有依赖形态下，vcpkg 支持的上限从「除 Skia 外全自动」提升为「**开箱即用**」，代价是
portfile 要承担 Skia 的编译。要真正成立，最小必要修改是：

| 优先级 | 改动 | 解决问题 |
| :--- | :--- | :--- |
| P0 | portfile 落地 L-1 ~ L-3（下载前移 / port 内编译 / 链接传播） | 机制冲突、私有依赖闭环 |
| P0 | 上游补标准 `install()` + 导出目标 `nim_duilib::duilib` | #1、#10，并去掉 4 个 POLICY 绕过 |
| P1 | 生成 `versions` 基线（已完成） | #3 |

保留为 feature 级限制：`sdl3` 用 vcpkg 官方 port（#8）、CEF（#9）、单配置（#7）。

## 6. 未验证项（实施前需实测）

- port 内用 `gn` + `ninja` 编译 Skia 在 vcpkg 环境下的可行性（本地 `build.py deps`
  已验证同一套参数与补丁可用，但未在 portfile 环境跑过）
- `lib.exe /OUT` 合并 `duilib.lib` + `skia.lib` + `SDL3-static.lib` 后，下游渲染
  路径是否全部正常（需跑 4 条渲染路径回归）
- 二进制缓存命中时，含 `skia.lib` 的包体积与还原耗时
