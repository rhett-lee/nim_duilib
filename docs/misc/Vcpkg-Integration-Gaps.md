# vcpkg 集成问题清单（构建系统不做修改时）

> 本文是开发过程文档（面向维护者，仅中文）。发版时的操作以
> [发布与打包](../Release.md) 与 [发布 checklist](../Release-Checklist.md) 第 8 节为准。

> 状态：分析记录（2026-12-27，含同日修订；2026-12-28 补入 L-1 ~ L-3 的落地与实测结论）
> 前提：`build/build.py` + `cmake/*.cmake` + `duilib/CMakeLists.txt` 一行都不改，
> 只用 `packaging/vcpkg/ports/nim-duilib` 现有 portfile 去接入 vcpkg
> 定位：**Skia 与 SDL3 是 nim_duilib 的私有依赖**——由 nim-duilib port 自己下载、
> 自己编译、产物并入本包，不对下游暴露 `find_package(Skia)` / `find_package(SDL3)`
> 进展：三项落地工作（L-1 ~ L-3）**已全部实施并实测**，见第 3、6 节；
> 剩余限制见第 4 节，上游 PR 的唯一前置是“先发含 `install()` 的新 tag”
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

状态：**L-1 ~ L-3 已实施**（`packaging/vcpkg/ports/nim-duilib/portfile.cmake`），
已在 `x64-windows-static` 上实测：port 内编译出 10 个 Skia 静态库、duilib 编译安装
通过、下游 `test_package` 链接运行通过。

| # | 事项 | 细节 |
| :--- | :--- | :--- |
| L-1 | 下载前移 | skia 源码在下载阶段用 `vcpkg_from_github`（提交号取自 `cmake/third_party_versions.json`）取回并校验 SHA512；补丁归档 `build/skia_patch/*.src.zip` 随 nim_duilib 源码一并发运（由 SOURCE_PATH 的 SHA512 覆盖，再按清单 sha256 复核一次）；构建阶段不联网 |
| L-2 | port 内编译 | 用归档自带的 `bin/gn.exe` + `bin/ninja.exe`（避开 CIPD 下载），gn 参数与 `duilib_deps_run.cmake` 一致；gn 的 `python3` 入口替换为 vcpkg 提供的 `PYTHON3`。**编译器用 MSVC（cl.exe）而非 clang**：`gn/BUILDCONFIG.gn` 的 `find_msvc.py` 会定位 VS，变体名沿用 `llvm.<arch>.<cfg>[.md|.mdd]` 以匹配上游候选规则 |
| L-3 | 链接传播 | 上游 `install()` 已把 Skia 整目录静态库装进 `lib/`，配置脚本按 `PackageInfo` 追加链接需求；`test_package` 实测可直接链接运行，无需 `lib.exe /OUT` 合并 |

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
| 2 | Skia 靠 `skia-path.txt` 绝对路径旁路 **已消解** | 改为 port 内下载并编译，`skia-path.txt` 与环境变量旁路已删除 |
| 5 | ~~CRT 由 `DUILIB_MD` 单控，变体与 triplet 必须匹配~~ **已解决**（`f8bd394a`） | portfile 按 `VCPKG_BUILD_TYPE` 与 `VCPKG_CRT_LINKAGE` 自动选择 Skia 变体（`<prefix>.release` / `.release.md` / `.debug` / `.debug.mdd`）；`dumpbin` 确认 `x64-windows-static` 与 `x64-windows-static-md` 两个包内 `duilib.lib`、`skia.lib` 的 CRT 均一致 |
| 12 | vcpkg 官方 skia 为 m148、本仓库 m142，路线已关闭 | 私有编译用本仓库自己的 m142 线，与官方 port 无关 |

### 4.2 进主仓库的阻断项（功能侧均已消解，只剩发版）

| # | 问题 | 事实依据 |
| :--- | :--- | :--- |
| 1 | ~~上游无 `install()` / `export()`~~ **已消解**（`Install-Export-Assessment.md` S1–S4） | 原本 grep 不到 `install(` / `export(`，portfile 只能手工 `file(INSTALL)` 并用 4 个 POLICY 跳过检查。现由 `cmake/duilib_install.cmake` 提供标准安装与导出目标（`nim_duilib::duilib`），portfile 改为 `vcpkg_cmake_install()` + `config_fixup`，两个 POLICY 已移除 |
| 3 | ~~无 `versions` 基线~~ **已消解** | 已补 `packaging/vcpkg/versions/n-/nim-duilib.json` 与 `baseline.json`，由 `build/vcpkg_versions.py` 维护（`--check` / `--update`）；完整 registry 布局的 `x-ci-verify-versions` 与 git registry 的实际安装/消费端验证均通过（2026-12-31） |
| — | ~~已发布 tag 不含 `install()` 规则~~ **已消解**（2026-12-29） | `v1.0.2026.1229` 的 tarball 已含 `cmake/duilib_install.cmake` 与 `cmake/sdk_headers.json`；portfile 的 `REF "v${VERSION}"`、`SHA512`、`vcpkg.json` 的 `version-string` 与 `versions/` 均已同步到该 tag |

### 4.3 需 portfile 适配（可工作，但依赖现有绕行手段）

| # | 问题 | 说明 |
| :--- | :--- | :--- |
| 4 | ~~上游不原生支持 `BUILD_SHARED_LIBS=ON`~~ **已消解**（S5） | 原本 DLL 必须走 `-DDUILIB_DLL`，否则 275 个未解析符号；现 `DUILIB_DLL` 默认跟随 `BUILD_SHARED_LIBS`，portfile 不再传 `-DDUILIB_DLL` |
| 6 | 输出路径固定 `<源码>/lib/<arch>/<Config>` | 每轮配置前需 `REMOVE_RECURSE lib/`，否则 `/MT` 与 `/MD` 产物混用 |
| 7 | 包是单配置的 | Debug 与 Release 需两个安装根 |

### 4.4 功能限制

| # | 问题 |
| :--- | :--- |
| 8 | `sdl3` **已可用（可选特性，2026-12-28）**：vcpkg.json 增加 `sdl3` feature（依赖 vcpkg 的 `sdl3` port），portfile 传 `DUILIB_SDL_ROOT=<installed>/<triplet>`（单前缀）+ `DUILIB_SDL_INSTALL=OFF`；上游同步修好单前缀的 `DUILIB_SDL_PREFIX` 回落，包内 `NIM_DUILIB_PACKAGE_HAS_SDL` 为 1。实测：x86 安装 + 消费端调用 `SDL_GetVersion()` 运行 exit 0（`DUILIB_SDL=1`） |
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
| P0 | ~~portfile 落地 L-1 ~ L-3~~ **已完成** | 机制冲突、私有依赖闭环 |
| P0 | ~~上游补标准 `install()` + 导出目标 `nim_duilib::duilib`~~ **已完成**（S1–S6） | #1、#10，并去掉 4 个 POLICY 绕过 |
| P1 | ~~生成 `versions` 基线~~ **已完成** | #3 |

保留为 feature 级限制：`sdl3` 走可选特性、依赖 vcpkg 官方 port（#8，已可用）、CEF（#9）、
单配置（#7）、平台限于 Windows 与非 Windows 的静态 triplet（补丁归档里的 gn/ninja 是
Windows 宿主可执行文件；Linux 改用本机 gn + vcpkg 的 ninja）。三个 Windows 架构、
`x64-linux`、`x64-osx` 均已实测；`arm64-osx` 交叉编译通过，真机运行待补。

提交主仓库前只剩**推送与 PR**一项：

1. 需要把 `ports/nim-duilib` 与 `versions/` 合入 microsoft/vcpkg 的 fork 分支并开 PR。

另外两项已明确不排期：CI 端到端（vcpkg 三 triplet + `test_package`，2026-12-28 决定不做，
四种 triplet 已本地实测）、Unix 导出（D-4，需要 Linux 环境）。

## 6. 已实测 / 未验证

已实测（2026-12-28，portfile 自编译 Skia，各组合都跑了安装 + 消费端）：

| triplet | 运行库/库类型 | 结果 |
| :--- | :--- | :--- |
| `x64-windows-static` | `/MT` + 静态库 | Skia 10 个静态库 + duilib 安装通过，`test_package` 运行通过 |
| `x64-windows-static-md` | `/MD` + 静态库 | 同上（Skia 变体 `llvm.x64.release.md`） |
| `x64-windows` | `/MD` + DLL | 包内 `bin/duilib.dll` + `WebView2Loader.dll`，`test_package` 自动复制并运行通过 |
| `x64-windows-static-dbg`（overlay，`DUILIB_VCPKG_DEBUG_ONLY=ON`） | `/MTd` + 静态库 | 单配置 Debug 布局正确（`lib`/`debug/lib` 与 `include/share/bin` 齐备），含 `sdl3` 特性时 `test_package` 运行通过（SDL3 3.5.2，exit 0） |
| `x86-windows-static-rel`（`VCPKG_BUILD_TYPE=release`） | `/MT` + 静态库 | 安装 17 个库 + 265 个头文件；消费端 `-A Win32` 编译运行通过（exit 0） |
| `arm64-windows-static-rel`（同上） | `/MT` + 静态库 | 安装 17 个库；`dumpbin` 确认 `duilib.lib` 为 `AA64`；消费端 `-A ARM64` 编译链接出 `AA64` exe（无真机，未运行） |

其他实测结论：

- port 内用归档自带的 `gn.exe` + `ninja.exe`（MSVC 工具链）编译 Skia 可行：
  1084 个编译步骤全部通过，产出与 `build.py deps` 同名的 10 个静态库。
- gn 的 `script_executable = "python3"` 与 `gn/toolchain/BUILD.gn` 里的 `python3`
  调用都要替换成 vcpkg 的 `PYTHON3`；后者位于 gn 字符串常量内，必须带转义引号，
  否则 `gn gen` 报 `Invalid token`（实测）。
- 变体命名必须落在 `cmake/duilib_skia_variants.cmake` 的候选集合内
  （`llvm.<arch>.<cfg>[.md|.mdd]`），否则配置期的依赖检查直接报错（实测）。

补充实测（2026-12-31）：

- `nim-duilib[sdl3]` 的 `x64-windows-static-md`、`x64-windows`（DLL）、
  `x86-windows-static-rel`、`arm64-windows-static-rel` 均完成安装 + 消费端 CMake
  构建验证（消费端检测到 SDL3 3.5.2；arm64 仅编译链接，无真机运行）；Debug 组合
  见上表 `x64-windows-static-dbg`。
- 完整 registry 布局（官方 vcpkg 的 `ports/`、`versions/`、`scripts/` + 本仓库端口与
  合并后的 `baseline.json`）执行 `vcpkg x-ci-verify-versions --vcpkg-root=... --verbose`
  通过。
- toolchain + manifest 模式消费端与本地 git registry（`file://` 仓库 + manifest，
  未使用 `--overlay-ports`）实际安装 + 消费端编译运行通过（`nim-duilib` 1.0.2026.1230#3，
  exit 0）。

后续补充验证（原“未验证”清单，其中 Linux/macOS x64 已转为实测）：

- 上游发版后（含 `cmake/duilib_install.cmake`）用真实 tag 的端到端构建：`v1.0.2026.1229`
  已发布，port 的 `REF` 直接指向该 tag；本轮三平台验证仍是用 `git archive HEAD` 导出
  的快照（因为当时已发布 tag 早于 install/export 改造），建议在正式提 PR 前用该 tag
  再跑一次三平台安装 + `test_package`。
- `x64-linux` 的安装与消费端运行：**已实测通过**（2026-12-29，openEuler + gcc 12.3.1，
  port-version 7；本机 `gn` + `vcpkg_find_acquire_program(NINJA)`、
  `<llvm|gcc>.<arch>.release` 变体、fontconfig + freetype 字体后端），命令与记录见
  `Vcpkg-Support-Plan.md` 6.2。
- `x64-osx`：**已实测通过**（2026-12-29，Intel + 虚拟机，triplet `x64-osx-rel`，
  port-version 9）：CoreText 字体后端、静态链路、安装 + 消费端编译运行均正常；期间修掉
  两个 macOS 特有问题（配置脚本的架构判定、探针取可执行文件目录），记录见
  `Vcpkg-Support-Plan.md` 6.3。
- `arm64-osx`：cross-compile 通过（同机产出 `out/llvm.arm64.release` 与全部静态库），
  真机运行待补充。

### 6.1 二进制缓存收益实测（2026-12-28）

同一台机器、同一份 port 内容，先源构建（缓存未命中）再删包重装（命中缓存）：

| 指标 | x86 | arm64 |
| :--- | :--- | :--- |
| 源构建耗时 | 13 min | 14 min |
| 命中缓存安装耗时 | 9.9 s（其中解包 3.4 s） | 9.1 s（其中解包 4.0 s） |
| 加速比 | 约 80 倍 | 约 90 倍 |
| 缓存归档（zip，压缩后） | 115.7 MB | 120.2 MB |
| 安装后占用 | 528.4 MB / 782 文件 | 568 MB / 782 文件 |

x86 包的体积构成（安装后，未压缩）：`duilib` 系列 5 个库 + `WebView2Loader*`
共 467.5 MB、Skia 10 个库 49.8 MB、`include` 5.8 MB、`bin` 4.9 MB；整体压缩比约 4.6:1。

结论与后续：

- 缓存收益明确（分钟级降到十秒级），体积的主要来源是 duilib 静态库自带 `/Z7`
  调试信息（占 88%），不是 Skia。若后续要压缩包体，可考虑在打包时剥离静态库的
  调试信息（会改变 Release 调试能力，需单独评估，本轮不做）。
- 本地缓存目录按 ABI 哈希分片存放：`%LOCALAPPDATA%\vcpkg\archives\<前两位>\<ABI>.zip`。

## 7. 待处理事项汇总（2026-12-28）

> 本文的分析与落地工作已全部结束，下表是仍需跟进的事项。
>
> **发版节奏（2026-12-29 更新）**：`v1.0.2026.1229` 已发布，port 与 `versions/`
> 均已同步到该 tag；下表第 1、3 项关闭，只剩向 vcpkg 主仓库提 PR。

| # | 事项 | 状态 | 前置 / 说明 |
| :--- | :--- | :--- | :--- |
| 1 | ~~发一个含 `install()` 的新 tag~~ | **已完成**（2026-12-29） | `v1.0.2026.1229` 已打 tag 并推送，含 `cmake/duilib_install.cmake` 与 `cmake/sdk_headers.json` |
| 2 | 向 microsoft/vcpkg 提 PR（fork 分支 + `versions/`） | **后续** | 需 GitHub 账号；提 PR 前建议用该 tag 跑一次三平台 `test_package` |
| 3 | ~~真实 tag 的端到端构建/消费验证~~ | **部分完成**（2026-12-31） | Windows x64 已用当前 tag（`v1.0.2026.1230`）通过 git registry + manifest 实际安装并在消费端编译运行（exit 0）；提 PR 前建议补 Linux / macOS 真实 tag 验证 |
| 4 | 二进制缓存命中时的包体积与还原耗时 | **已完成**（2026-12-28） | 见第 6.1 节：x86 528 MB / zip 115.7 MB / 还原 9.9 s（源构建 13 min）；arm64 568 MB / 120.2 MB / 9.1 s（14 min） |
| 5 | CI 端到端（三 triplet + `test_package`） | **不做** | 2026-12-28 决定；六种 triplet 已本地实测 |
| 6 | 平台扩展（Unix） | Linux 与 macOS x64 已完成、arm64 真机待补 | x86 / arm64 已于 2026-12-28 实测完成（见第 6 节）；Linux `x64-linux` 于 2026-12-29 在 openEuler + gcc 12.3.1 上实测通过；macOS `x64-osx` 同日实测通过（Intel + 虚拟机），`arm64-osx` 交叉编译通过、真机运行待补充（port-version 9） |
