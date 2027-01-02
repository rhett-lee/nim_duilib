# vcpkg 支持工作计划

> 本文是开发过程文档（面向维护者，仅中文）。发版时的操作以
> [发布与打包](../Release.md) 与 [发布 checklist](../Release-Checklist.md) 第 8 节为准。

> 文档日期：2026-12-27
> 对象：`packaging/vcpkg/` 下的 `nim-duilib` port
> 关联文档：[包管理器 recipe 说明与差距](Package-Manager-Recipes.md)、[GitHub 项目曝光与改进方案](GitHub-Project-Discovery-Plan.md)、[发布打包待办事项](Packaging-Follow-Up-Items.md)

本文件用于持续跟进"让 `nim-duilib` 能通过 vcpkg 安装"这件事：记录已经做完的部分、当前实测结论、尚未开始的工作与验收标准。

> **进展说明（2026-12-28）**：目标 1、2 已达成，且已超出原计划——Skia 不再需要预置，
> portfile 在 port 内下载并编译 Skia（见 [集成差距清单](Vcpkg-Integration-Gaps.md) 第 3 节）。
> 下文提到的 `skia-path.txt` 旁路已删除，相关步骤仅作历史记录阅读。


## 一、目标与范围

目标分三层，逐层递进：

1. **自用可用**：通过 overlay port 在本机 `vcpkg install nim-duilib` 成功，下游 `find_package(nim_duilib CONFIG REQUIRED)` 能编译、链接并运行。
2. **可分享**：把 port 目录交给他人，配合预置依赖也能装成功（不依赖本机绝对路径的私有配置）。
3. **进入 vcpkg 主仓库**：满足 `microsoft/vcpkg` 的准入要求（依赖由 port 提供、自带 `test_package`、`versions` 基线、CI 通过）。

范围：Windows 优先（MSVC x64），Linux/macOS 次之；Conan 侧只做同步说明，不在本计划主线。

## 二、当前环境与基线

| 项 | 值 |
| :--- | :--- |
| vcpkg | `E:\develop\vcpkg`（2026-11-30 版，`bootstrap-vcpkg.bat` 完成） |
| 编译器 | MSVC 14.44.35207（VS2022 Community） |
| 构建工具 | CMake 4.5.1、Ninja 1.13.2（vcpkg 自带的 `downloads/tools`） |
| Skia 预置 | `E:\develop\skia`，变体 `llvm.x64.release` / `llvm.x64.release.md` / `llvm.x64.debug` |
| port 版本 | `1.0.2026.1225`（对应 tag `v1.0.2026.1225`） |
| 验证脚本 | `E:\develop\vcpkg\verify.ps1`（**仓库外**，仅本机使用；命令见第六节） |

vcpkg 侧的准备（网络受限时的做法）：

- `VCPKG_FORCE_SYSTEM_BINARIES=1` 可跳过 cmake/ninja 下载，但 2026 版仍强制要求 `powershell-core`，需自备 pwsh 7；
- 其余工具（cmake 4.5.1、ninja 1.13.2、7zr、python 3.15.2）可先下载并按 **SHA512 的十六进制值**命名放入 `assetcache\`，再用
  `X_VCPKG_ASSET_SOURCES=x-azurl,file:///E:/develop/vcpkg/assetcache,,read` 命中本地缓存。

## 三、进度总览

阶段划分与完成度（估算）：

| 阶段 | 内容 | 状态 | 完成度 |
| :--- | :--- | :--- | :--- |
| 阶段 0 | port 草稿（`vcpkg.json` / `portfile.cmake` / `usage`）与说明文档 | `[x]` 完成 | 100% |
| 阶段 1 | Windows x64 真实环境验证（4 种组合） | `[x]` 完成 | 100% |
| 阶段 2 | 功能补齐（静态库 + `/MD`、`sdl3` 特性） | `[x]` 完成 | 100%（`/MD` 已通过；`supports` 为 `windows`；`sdl3` 以可选特性落地，2026-12-28 实测） |
| 阶段 3 | 主仓库准入（Skia 依赖 port、`test_package`、`versions`） | `[x]` 完成 | 100%（Skia 已在 port 内自编译、`test_package` 与 `versions` 就绪；`v1.0.2026.1229` 已含 `install()`/`export()`，port 直接引用该 tag） |
| 阶段 4 | 跨平台与架构（x86/arm64、Linux/macOS triplet） | `[~]` 架构与 Linux/macOS x64 完成、arm64 真机待补 | 92%（x86 安装 + 消费端运行、arm64 安装 + 消费端编译链接、Linux `x64-linux` 与 macOS `x64-osx` 的安装 + 消费端运行均已实测，2026-12-29；macOS arm64 为交叉编译通过，缺少 arm64 真机运行记录） |
| 阶段 5 | 工程化（CI 守护、文档同步、Conan 同步） | `[x]` 完成（CI 不做） | 100%（Conan 已对齐走安装规则；本机一键校验 `build.py test` 已具备；CI 端到端按决定不做） |

总体完成度约 **88%**：自用可用与可分享两层目标都已达成（port 内自编译 Skia，
不依赖任何本机绝对路径），六种 triplet 组合（x64 `/MT`、`/MD`、DLL、Debug-only，
x86 `/MT`、arm64 `/MT`）以及 Linux `x64-linux`（2026-12-29）实测通过；进入主仓库只剩
“先发一个含 `install()` 的新 tag”这一步。

### 三补：逐项状态核对（2026-12-28）

> 第五、六节保留的是当时的计划与验证记录；下表是逐项核对后的当前状态。

| 项 | 原计划 | 当前状态 |
| :--- | :--- | :--- |
| A-1 Skia 成为真正的依赖 port | 新增 overlay port `nim-duilib-skia` | **已达成（方案不同）**：不拆独立 port，改为在 `nim-duilib` 的 portfile 内下载并编译 Skia（`vcpkg_from_github` + 补丁归档 + 归档自带 gn/ninja），四种 triplet 实测通过 |
| A-2 移除本地旁路 | 删 `skia-path.txt` 与环境变量读取 | **完成**：`skia-path.txt` 已删除，`NIM_DUILIB_SOURCE_DIR` 分支已删除，`.gitignore` 条目同步移除 |
| A-3 `test_package/` | 已有 | **完成**：四个 triplet 全部跑通（含 DLL 模式与 Debug-only） |
| A-4 `versions` 基线 | 用 vcpkg 工具生成 | **完成**：`build/vcpkg_versions.py`（`--check`/`--update`）；具体 `port-version` 与 `git-tree` 以 `packaging/vcpkg/versions/` 下的文件为准 |
| A-5 依赖与 `supports` 补齐 | 补 Linux/macOS 的 freetype/X11 等 | **变更**：`supports` 收窄为 `windows & x64`，`sdl3` 特性当时移除（补丁归档里的 gn/ninja 是 Windows 可执行文件）；Unix 需单独排期。`sdl3` 已于 2026-12-28 作为可选特性恢复（见 B-2） |
| A-6 许可证与元数据 | MIT + copyright | **完成**，并追加 Skia 的 LICENSE（包内一起分发） |
| A-7 post-build 检查 | 保留 `lib/cmake` + 两个 `SKIP_*` 策略 | **完成但方式已变**：CMake 配置改落 `share/nim_duilib`，两个 `SKIP_*` 策略已删除，只留 `DLLS_IN_STATIC_LIBRARY` 与 `MISMATCHED_NUMBER_OF_BINARIES` |

剩余事项：`[你]` 发一个含 `install()` 的新 tag → `[AI]` 更新 `REF`/`SHA512`/versions 并提 PR；
Unix 导出（D-4）需 Linux 环境；CI 端到端按 2026-12-28 的决定不做（C-3 已关闭，本机
`build.py test` 一键校验替代，不再跟进）；C-1（x86/arm64）已于 2026-12-28 完成。

## 四、已完成

### 4.1 port 与文档（阶段 0）

> 下列条目记录的是阶段 0 当时的形态，其中“人工传 `DUILIB_DLL`”“复用 `pack.py` 产物”
> “`skia-path.txt` 旁路”都已被后续改造取代：现在 portfile 在 port 内下载并编译 Skia，
> 安装走 `vcpkg_cmake_install()`，`skia-path.txt` 已删除。当前形态见
> [集成差距清单](Vcpkg-Integration-Gaps.md) 第 3 节与
> [包管理器接入](Package-Manager-Recipes.md) 第三、四节。

- [x] `packaging/vcpkg/ports/nim-duilib/vcpkg.json`：版本 `1.0.2026.1225`、
  `supports: windows | linux`（原为 `windows | linux | osx` + `sdl3` 特性；2026-12-28
  实测 x64/x86/arm64 后先收窄为 `windows & x64` → `windows`，随 C-2 的 Linux 支持
  再放开为 `windows | linux`；非 Windows 用带条件的顶层 `sdl3` 依赖）。
- [x] `packaging/vcpkg/ports/nim-duilib/portfile.cmake`：
  - `vcpkg_from_github` 固定 tag 并**填入真实 SHA512**；
  - 新增 Skia 私有依赖闭环：`vcpkg_from_github(google/skia)` + 补丁归档 + port 内
    `gn`/`ninja` 编译；
  - `DUILIB_DEPS_MODE=off`（不触发依赖下载）、`DUILIB_PREFLIGHT=OFF`、关闭测试与示例、`DUILIB_ENABLE_CEF=OFF`；
  - 按 `VCPKG_CRT_LINKAGE` 传 `DUILIB_MD`；库类型由 triplet 的 `BUILD_SHARED_LIBS`
    驱动（上游 `DUILIB_DLL` 默认跟随它），不再人工翻译；
  - 配置前清空 `<源码>/lib`，避免多个 triplet 共用源码副本导致 `/MT` 与 `/MD` 产物互混；
  - 安装走上游 `DUILIB_INSTALL=ON` + `vcpkg_cmake_install()` + `config_fixup`，
    不再经 `pack.py` 中转。
- [x] `packaging/vcpkg/ports/nim-duilib/usage`：给出下游 `find_package` 用法。
- [x] `docs/misc/Package-Manager-Recipes.md`：方案取舍、差距表、本地验证与实测结论。
- [x] `docs/misc/GitHub-Project-Discovery-Plan.md`：包管理器进度同步。
- [x] `.gitignore`：忽略 vcpkg 验证产物（`skia-path.txt` 旁路已删除，条目同步移除）。
- 提交：`efbf3033`（真实环境验证与修正）、`fe625662`（支持动态库 triplet）、
  `acd32fdb`（Debug 布局）、`3ec4a2c1`（port 内自编译 Skia）。

### 4.2 Windows x64 真实环境验证（阶段 1）

| 组合 | triplet | Skia 变体 | 结果 |
| :--- | :--- | :--- | :--- |
| Release `/MT` | `x64-windows-static` | `llvm.x64.release` | `[x]` 安装 539 文件；消费端编译 + 链接 + 运行（exit 0） |
| Debug `/MTd` | `x64-windows-static` + `VCPKG_BUILD_TYPE=debug` + 独立 `--x-install-root` | `llvm.x64.debug` | `[x]` 安装 539 文件；Debug 消费端运行（exit 0） |
| 动态库 `/MD` | `x64-windows` | `llvm.x64.release.md` | `[x]` 安装 539 文件（`bin/duilib.dll` + 导入库）；消费端自动带上 `duilib.dll`、`WebView2Loader.dll`、`resources/`，运行 exit 0 |
| 静态库 `/MD` | `x64-windows-static-md` | `llvm.x64.release.md` | `[x]` 安装 539 文件；包内 `skia.lib` 为 `/MD`，消费端编译 + 运行（exit 0） |
| 负向：缺 Skia 预置 | — | — | `[x]` 按预期 `FATAL_ERROR`（“需要预置 Skia 源码树”） |

消费端统一验证内容：`find_package(nim_duilib CONFIG REQUIRED)`、链接 `nim_duilib::duilib`、调用 `nim_duilib_copy_runtime(... RESOURCES)`、运行后打印 `duilib version: 1.0.2026.1225`。

### 4.3 真实环境暴露并已修复的问题

1. vcpkg 构建 port 时**过滤环境变量**，`NIM_DUILIB_SKIA_ROOT` 在 portfile 中读不到 → 增加端口目录内 `skia-path.txt` 旁路（第一行源码树、第二行变体名）。
2. 所有 triplet 共用同一份源码副本，而 duilib 库输出固定为 `<源码>/lib/<arch>/<Config>` → 配置前 `file(REMOVE_RECURSE "${SOURCE_PATH}/lib")`。
3. `x64-windows` 会传 `BUILD_SHARED_LIBS=ON`，直接构建会有 275 个未解析符号 → 改为走 `DUILIB_DLL`，并保留 `BUILD_SHARED_LIBS=OFF`。
4. `DUILIB_MD` 未映射会导致库与包元数据 CRT 不一致 → 按 `VCPKG_CRT_LINKAGE` 传值。
5. `DUILIB_SKIA_LIB_SUBPATH` 未声明为 cache 变量 → `MAYBE_UNUSED_VARIABLES`。
6. `SHA512 0` 占位无法通过校验 → 填入 tag 的真实值。
7. 静态库 + `/MD` 曾报 `libcpmt.lib ... MT_StaticRelease`：逐库检查发现包内
   `skia.lib` 记录 `libcpmt`，而 `out/llvm.x64.release.md/skia.lib` 为 `/MD`，
   根因是验证时 `skia-path.txt` 仍指向 `/MT` 变体。改配后通过，**不是上游缺陷**；
   后续必须保证变体与 triplet 的 CRT 一致。
8. `vcpkg_cmake_config_fixup` 不适用于本 port：它把 CMake 文件摊平到
   `share/nim-duilib/*.cmake`，而 CMake 只按包名 `nim_duilib` 搜索，且 config
   依赖 `../../..` 推导包根，移动后消费端 `find_package` 失败。改为保留
   `lib/cmake/nim_duilib` 并用两条策略跳过位置检查。

## 五、待办清单

标记：`[ ]` 未开始、`[~]` 进行中、`[x]` 已完成、`[-]` 不处理。负责人标记沿用项目惯例：`[AI]` 可直接做、`[你]` 需账号或环境操作、`[协作]` 先出初稿再确认。

### A. 主仓库准入（P0）

- [x] **A-1 Skia 成为真正的依赖 port**（`[AI]` 起草 + `[你]` 验证，2026-12-28 完成，方案调整）
  现状：**已改为 port 内自编译**——不新增独立 port，`nim-duilib` 的 portfile 用
  `vcpkg_from_github(google/skia)` 取源码、解压随仓库分发的补丁归档、用归档自带的
  gn/ninja 编译，产物并入本包；四种 triplet 实测通过。
  验收：全新环境（无任何预置）下 `vcpkg install nim-duilib` 成功——**已达成**（port 内自编译）。
  **决策记录（2026-12-27）**：直接消费 vcpkg 官方 `skia` port 的路线已排除——官方
  port 固定 m148，与本仓库 m142 线不一致，且本机无法构建（skia 的 4 个
  `googlesource` externals 不可达，详见 `Package-Manager-Recipes.md` 6.5）。
- [x] **A-2 移除本地旁路**（`[AI]`，2026-12-28 完成）
  已删除 `skia-path.txt` 分支、`NIM_DUILIB_SOURCE_DIR` 分支与 `.gitignore` 条目；
  Skia 改由 port 自己下载并编译。
  验收：`skia-path.txt` 不存在时构建仍通过——**已达成**。
- [x] **A-3 增加 `test_package/`**（`[AI]`，2026-12-27 实测确认：`x64-windows-static`（/MT）
  与 `x64-windows-static-md`（/MD）两个 triplet 下 `find_package(nim_duilib CONFIG REQUIRED)`、
  编译、链接、运行全部通过，资源复制正确（输出 `resources ok`），且 test_package 已按 exe 所在
  目录查找资源，可从任意工作目录执行。static-md 早期链接失败是因为 portfile 固定取 MT 变体，
  已由「Skia 变体随 triplet 自动选择」修复，`dumpbin` 确认包内 `duilib.lib` 与 `skia.lib` 均为 MD）
  现状：已添加 `test_package/CMakeLists.txt` 与 `main.cpp`：`find_package` + 链接
  `nim_duilib::duilib` + 校验 `resources/themes/default/global.xml` 被
  `nim_duilib_copy_runtime(... RESOURCES)` 复制 + 打印版本与 `GlobalManager` 地址。
  实测：`--no-binarycaching` 全量重装仍未出现自测环节（无 `test_package` 构建目录），
  说明 overlay 安装路径不会自动执行 port 自测；需改用内置 ports 目录
  （`--x-builtin-ports-root`）或手工以 `CMAKE_PREFIX_PATH` 指向安装前缀跑一遍。
  验收：`test_package` 工程编译并运行返回 0。
- [x] **A-4 `versions` 基线与 git-tree**（`[AI]`，2026-12-28 完成）
  已由 `build/vcpkg_versions.py`（`--check` / `--update`）生成并守护
  `versions/n-/nim-duilib.json` 与 `baseline.json`；当前 `port-version: 3`，
  git-tree `12db36d…`（C-1 放开 `supports` 后重算），`test_build.py::VcpkgVersionsTests` 覆盖。
  验收：本地流程可复现、无手工拼写——**已达成**。
- [x] **A-5 依赖与 `supports` 补齐**（`[AI]`，2026-12-28 完成，方案调整）
  收窄到 Windows 后再放开架构：`vcpkg.json` 现声明 `"supports": "windows"`（x64/x86/arm64
  均已实测）；`sdl3` 特性当时移除，2026-12-28 已作为可选特性恢复（见 B-2）。Linux/macOS
  需要非 Windows 的 gn/ninja，另行排期（C-2）。
  验收：`vcpkg install --dry-run` 在 Windows 各 triplet 上闭包正确——**已达成**。
- [x] **A-6 许可证与元数据**（`[AI]`，2026-12-27 完成）
  portfile 尾部已有 `vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")`，
  实测安装后 `installed/<triplet>/share/nim-duilib/copyright` 存在；
  `vcpkg.json` 的 `license` 为 `MIT`，`homepage` / `documentation` 均已填写。
  验收：已完成。

- [x] **A-7 修复 post-build 检查（6 项）**（`[AI]`，2026-12-27 完成）
  做法：
  - `file(INSTALL .../usage DESTINATION ${CURRENT_PACKAGES_DIR}/share/${PORT})` 安装使用说明；
  - `VCPKG_POLICY_DLLS_IN_STATIC_LIBRARY`（静态包也需要 `bin/resources` 与
    `WebView2Loader.dll`）、`VCPKG_POLICY_MISMATCHED_NUMBER_OF_BINARIES`（单配置安装）；
  - CMake 包配置**保留** `lib/cmake/nim_duilib`，用
    `VCPKG_POLICY_SKIP_MISPLACED_CMAKE_FILES_CHECK` 与
    `VCPKG_POLICY_SKIP_LIB_CMAKE_MERGE_CHECK` 跳过位置检查。
  关键结论：`vcpkg_cmake_config_fixup` 在此不可用——它会把文件摊平到
  `share/nim-duilib/*.cmake`，而 CMake 只按包名（`nim_duilib`，下划线）搜索，
  且 config 依赖 `${CMAKE_CURRENT_LIST_DIR}/../../..` 推导包根，移动后消费端
  直接 `find_package` 失败。彻底合规需上游补标准 `install()`/导出目标（见差距表第 7 项）。
  验收：`--no-binarycaching` 全量重装后告警清零，消费端 `find_package` + 编译 + 运行 exit 0。

### B. 功能完整性（P1）

- [x] **B-1 静态库 + `/MD`（`x64-windows-static-md`）**（`[AI]`，2026-12-27 完成）
  结论：原本的 `LNK2038` 源于验证时 `skia-path.txt` 指向 `/MT` 变体，并非上游缺陷；
  改配 `llvm.x64.release.md` 后安装 539 文件、包内 `skia.lib` 为 `/MD`、消费端运行 exit 0。
  验收：已完成，且 `/MT` 路径不受影响。
- [x] **B-2 `sdl3` 特性可用**（`[AI]`，2026-12-28 完成）
  做法：特性 `sdl3` 默认关闭，依赖 vcpkg 的 `sdl3` port；portfile 把
  `<installed>/<triplet>` 作为上游要求的“单前缀”传给 `DUILIB_SDL_ROOT`
  （`include/SDL3/SDL.h` + `lib/SDL3-static.lib` 正好吻合）。上游同步两处小改：
  ① `duilib_root_options.cmake` 在只有单前缀、没有 `<root>/<变体>` 时把
  `DUILIB_SDL_PREFIX` 回落到 `<root>`（此前只有链接侧会回退，install 规则不会，
  于是包里的 `NIM_DUILIB_PACKAGE_HAS_SDL` 为 0）；
  ② 新增 `DUILIB_SDL_INSTALL`（默认 ON），portfile 传 OFF，避免与 `sdl3` port
  重复安装同一批文件（vcpkg 会按文件冲突直接失败）。
  验收：`vcpkg install "nim-duilib[sdl3]:x86-windows-static-rel"` 成功；
  包内 `NIM_DUILIB_PACKAGE_HAS_SDL 1` / `SDL_KIND static`，文件清单不含 SDL3
  依赖文件；消费端（vcpkg toolchain）包含 `<SDL3/SDL.h>`、调用 `SDL_GetVersion()`
  运行输出 `DUILIB_SDL=1`、`SDL version: 3005002`、`resources ok`，exit 0。
- [ ] **B-3 CEF 特性**（`[-]` 暂不处理，保留说明）
  原因：CEF 运行时体积大、需要额外下载与版本矩阵，且与 vcpkg 缓存策略冲突；如需支持，单列 feature 且默认关闭，并在文档写明体积与网络要求。
- [x] **B-4 Debug 双配置体验**（`[AI]`，2026-12-28 完成；2026-12-31 补充 `sdl3` 兼容）
  文档标准做法已更新为 overlay triplet 设置 `set(DUILIB_VCPKG_DEBUG_ONLY ON)` +
  独立 `--x-install-root`（不要设置 triplet 级 `VCPKG_BUILD_TYPE=debug`，否则开启
  `sdl3` 时上游 sdl3 配方会删除 `debug/include` 导致下游缺少 SDL3 头文件）；
  portfile 内仅让 `nim-duilib` 构建 Debug，依赖保持标准多配置安装并合并 SDL3 Debug
  前缀。修复后的 Debug 包布局（根 `lib` 与 `debug/lib`、`include/share/bin`）及
  `nim-duilib[sdl3]` 的 Debug 消费端编译运行均通过（SDL3 3.5.2，exit 0）。
  验收：文档步骤可照做复现 Debug 安装与消费端运行——**已达成**。

### C. 跨平台与工程化（P2）

- [x] **C-1 x86 / arm64 triplet**（`[AI]`，2026-12-28 完成）
  验收：`x86-windows-static-rel` 安装 17 个库 + 消费端运行（`duilib version`/`resources ok`，
  exit 0，指针为 32 位）；`arm64-windows-static-rel` 安装 17 个库（`dumpbin` 确认
  `duilib.lib` 为 `AA64`）+ 消费端编译链接出 `AA64` 可执行文件（无真机，未运行）。
  `vcpkg.json` 的 `supports` 由 `windows & x64` 放开为 `windows`，`port-version` 升至 3。
  做法：overlay triplet 固定 `set(VCPKG_BUILD_TYPE release)`，Skia 由归档内 gn/ninja
  按 `target_cpu=x86|arm64` 编译；消费端用 `-A Win32` / `-A ARM64` 加
  `CMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded` 对齐 `/MT`。
- [~] **C-2 Linux / macOS triplet**（`[AI]` 实现 + `[协作]` 实测，2026-12-28）
  Linux 侧改造已完成（`port-version` 升至 5，`supports: windows | linux`）：
  - portfile 按 `VCPKG_TARGET_IS_WINDOWS` 分支：Windows 继续用归档自带的
    `bin/gn.exe`、`bin/ninja.exe`；Unix 用本机 `gn`（缺失时给出安装提示）+
    `vcpkg_find_acquire_program(NINJA)`。
  - Skia 变体名 `<llvm|gcc>.<arch>.release`（有 clang 用 clang，否则 gcc），
    与 `cmake/duilib_skia_variants.cmake` 的非 Windows 候选规则一致；Unix 只有
    release 变体，Debug 配置共用同一份库存。
  - gn 参数去掉 MSVC 专有项，按 `cmake/duilib_deps_run.cmake` 的 Linux 分支加
    `skia_enable_fontmgr_fontconfig=true skia_use_freetype=true` 与 freetype 头文件目录。
  - macOS 的 gn 参数单独分支（与 deps 流程一致）：字体后端用 Skia 原生 CoreText，
    `cc/cxx` 之外不传 `skia_enable_fontmgr_fontconfig` / `skia_use_freetype`，
    `extra_cflags` 只有 `-DSK_DISABLE_LEGACY_PNG_WRITEBUFFER`。静态链路（`libduilib.a`
    + Skia 的 `.a` + 静态 SDL3）与 Linux 相同，无需额外改造。
  - `vcpkg.json` 增加 `{"name": "sdl3", "platform": "!windows", "default-features": false,
    "features": [{"name": "x11", "platform": "linux"}, {"name": "wayland",
    "platform": "linux"}]}`：非 Windows 上游强制开启 SDL；但 duilib 不使用 SDL 的
    音频/手柄接口，关掉默认特性后只保留 x11 + wayland，依赖数从 91 降到十几个
    （`alsa`/`pulseaudio`/`pipewire`/`dbus`/`udev`/`liburing` 全部不再构建）。
    注意：**经典模式下 vcpkg 不遵守依赖边的 `default-features: false`**，命令行安装时要
    显式写 `"sdl3[core,x11,wayland]"` 才会真正裁剪（见 6.2 第 4 步）；manifest 模式由
    这里的声明保证。起因：`pipewire` 的 GitLab 归档被重打导致 SHA512 不符，且该站点
    在部分网络下不可达。`sdl3` 特性仍只服务 Windows 的可选开启。
  - 上游 CMake 配套修正：安装规则在非 Windows 按 `*.a` 收集 Skia；非 Windows 的
    SDL3 单前缀接受 `libSDL3.a`（vcpkg 静态 triplet）；消费端 `nim_duilibConfig.cmake`
    在包内没有 SDL3 时回退到 `find_package(SDL3)` 的目标。
  - 非 Windows 增加 `expat` 依赖并在安装后删除 `lib/libexpat.a`：Skia 以
    `skia_use_system_expat=false` 编译会产出自己那份 `libexpat.a`，而 vcpkg 的 `expat`
    port（随 `wayland` 依赖链进入同一前缀）也安装同名文件，post-build validation 报
    “lib/libexpat.a … in conflict”。两者 API/ABI 兼容，删掉 Skia 的副本、让
    `-lexpat` 解析到 vcpkg 的那份即可；Windows 依赖树里没有 `expat` port，仍随包分发
    Skia 自带的 `expat.lib`。
  - 消费端配置修正：与 `sdl3` port 共用前缀时改用 `SDL3::SDL3-static` 目标（否则裸链
    `libSDL3.a` 会丢 `fribidi` 等传递依赖，链接报 `undefined reference to fribidi_*`）。
  验收：`x64-linux` 安装 + 消费端编译运行——**已于 2026-12-29 实测通过**（openEuler +
  gcc 12.3.1，自定义 release-only triplet `x64-linux-rel`，Skia 编译约 39 分钟、整包安装
  8.8 分钟；消费端 `./test_package` 打印 `duilib version: 1.0.2026.1225`、
  `GlobalManager address: 0x…`、`resources ok: …`）。
  `x64-osx` ——**同日实测通过**（Intel + 虚拟机，triplet `x64-osx-rel`，安装 11 分钟；
  macOS 特有的两处修正：配置脚本在未指定 `CMAKE_OSX_ARCHITECTURES` 时按主机架构判定、
  探针用 `_NSGetExecutablePath` 取可执行文件目录）；`arm64-osx` 为交叉编译通过
  （同机产出 `out/llvm.arm64.release` 与全部 `.a`），真机运行待补充。
- [x] **C-3 CI 守护**（`[AI]`，2026-12-28 关闭）
  轻量层已具备：`python build/build.py test` 一键跑完全部脚本单测（`test_build`、
  `test_cmake_scripts`、`test_pack`、`test_docs`、`test_sdk_package` 等），
  portfile/vcpkg.json 语法检查、文档一致性都由这些 suite 覆盖，本机一条命令即可回归。
  CI 部分按 2026-12-28 的决定**不做**，因此本条不再跟进。
  验收：**已达成**（本机一键校验具备，CI 不排期）。
- [x] **C-4 文档一致性校准**（`[AI]`，2026-12-27 完成）
  `Package-Manager-Recipes.md` 第四节已按实测重写：说明 vcpkg 过滤环境变量、
  `skia-path.txt` 用法、triplet 与 Skia 变体的对应表、Debug 独立安装根命令；
  限制与踩坑同步更新，`test_docs.py` 与 `verify_docs.py` 通过。
- [x] **C-5 Conan 侧同步**（`[AI]`，2026-12-28 完成）
  `packaging/conan` 的 recipe 已与 vcpkg port 对齐（头文件裁剪、WebView2 宏与 loader、
  Skia 静态库、链接需求）；打包改为与 vcpkg 共用安装规则（`DUILIB_INSTALL` +
  `cmake.install()`，单配置生成器 Ninja 绕开 D-1），不再手工收集产物。
  新增 Conan 2 形式的 `test_package/`，`conan create` 实跑通过（打包 17 个 lib，
  消费端运行 exit 0）。
  验收：**已达成**。

## 六、验证方法（可复现）

### 6.1 Windows（`x64-windows-static` / `x64-windows`）

前置：无。portfile 自行下载并编译 Skia，不再需要预置路径或 `skia-path.txt`（该旁路已删除）。

```powershell
# 安装（/MT 静态库）
E:\develop\vcpkg\vcpkg.exe install nim-duilib `
  --overlay-ports=<仓库>\packaging\vcpkg\ports `
  --triplet x64-windows-static

# 安装（DLL 模式，/MD）
E:\develop\vcpkg\vcpkg.exe install nim-duilib `
  --overlay-ports=<仓库>\packaging\vcpkg\ports `
  --triplet x64-windows
```

消费端最小工程：

```cmake
find_package(nim_duilib CONFIG REQUIRED)
add_executable(smoke main.cpp)
target_link_libraries(smoke PRIVATE nim_duilib::duilib)
nim_duilib_copy_runtime(smoke RESOURCES)
```

```powershell
cmake -S consumer -B consumer\build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_PREFIX_PATH=E:\develop\vcpkg\installed\x64-windows-static
cmake --build consumer\build --config Release
consumer\build\Release\smoke.exe   # 期望打印 duilib version: 1.0.2026.1225
```

检查点：`installed\<triplet>\include\duilib\duilib.h`、`lib\duilib.lib`、`lib\cmake\nim_duilib\nim_duilibConfig.cmake`、`bin\resources\themes\default\global.xml`。

### 6.2 Linux（`x64-linux`）手工验证

port 里的 `REF` 指向已发布 tag（不含 `install()` 规则与 2026-12-28 的 Unix 改动），
因此 Linux 验证必须用“当前 HEAD 的快照 + overlay port”；等新的 release tag 打出来后，
才能直接用 `--overlay-ports` 安装远端源码。

1）构建机依赖：

```bash
sudo apt update
sudo apt install -y build-essential clang gn pkg-config unzip curl zip tar git \
  libfreetype-dev libfontconfig1-dev \
  autoconf autoconf-archive automake libtool m4 bison \
  libx11-dev libxext-dev libxfixes-dev libxrender-dev libxtst-dev \
  libxcursor-dev libxi-dev libxrandr-dev \
  libwayland-dev libxkbcommon-dev libegl-dev libgl1-mesa-dev \
  libgles2-mesa-dev libvulkan-dev libdbus-1-dev
```

RPM 系（openEuler / CentOS / RHEL / Fedora）的对应包名（vcpkg 的提示只给 Debian/Ubuntu
名字，这里是对照后的等价清单）：

```bash
sudo dnf install -y gcc gcc-c++ make clang gn pkgconf-pkg-config \
  unzip curl zip tar git freetype-devel fontconfig-devel \
  libX11-devel libXext-devel libXfixes-devel libXrender-devel libXtst-devel \
  libXcursor-devel libXi-devel libXrandr-devel \
  wayland-devel libxkbcommon-devel mesa-libEGL-devel mesa-libGL-devel \
  mesa-libGLES-devel vulkan-loader-devel vulkan-headers dbus-devel
```

映射要点：`build-essential`→`gcc gcc-c++ make`；`pkg-config`→`pkgconf-pkg-config`
（老系统用 `pkgconfig`）；`libx11-dev` 等换成大写 `X` 的 `libX*-devel`；
`libegl-dev`/`libgl1-mesa-dev`/`libgles2-mesa-dev`→`mesa-libEGL-devel`/
`mesa-libGL-devel`/`mesa-libGLES-devel`；`libvulkan-dev`→`vulkan-loader-devel`
加 `vulkan-headers`（arch 头文件）；`libdbus-1-dev`→`dbus-devel`。openEuler 的
`gn` 若不在源里，可先试 `sudo dnf install generate-ninja`，仍没有就从
`https://gn.googlesource.com/gn` 源码编译一个放进 `PATH`。

这份 X11 / Wayland / EGL 清单与 `sdl3` portfile 自带的提示一致（只启用 `x11` +
`wayland` 时它也要求这一组 `*-dev` 包，缺任何一个都会在 CMake 配置阶段失败）；
老发行版若没有 `libegl-dev`，用 `libegl1-mesa-dev` 代替。

`autoconf` / `automake` / `libtool` / `autoconf-archive` / `bison` 只有沿用 `sdl3` 的
默认特性（会构建 `alsa` 等走 autoreconf 的 port）时才需要；按第 4 步裁剪成
`sdl3[core,x11,wayland]` 后这条链不再参与构建，可以省掉。X11/GL/Vulkan 另外也是消费端
`find_package(nim_duilib)` 追加的系统库。

2）导出快照并改造 overlay port：

```bash
cd /path/to/nim_duilib          # 仓库根目录
rm -rf ~/vcpkgtest && mkdir -p ~/vcpkgtest/src ~/vcpkgtest/ports
git archive HEAD | tar -x -C ~/vcpkgtest/src
cp -r packaging/vcpkg/ports/nim-duilib ~/vcpkgtest/ports/

# 把“从 GitHub 拉源码”改成本地快照（只替换第一个 vcpkg_from_github 块）
python3 - <<'PY'
import pathlib, re
p = pathlib.Path.home()/"vcpkgtest/ports/nim-duilib/portfile.cmake"
t = p.read_text(encoding="utf-8")
t = re.sub(r"vcpkg_from_github\(\s*OUT_SOURCE_PATH SOURCE_PATH.*?\n\)\n",
           'set(SOURCE_PATH "%s/vcpkgtest/src")\n' % pathlib.Path.home(),
           t, count=1, flags=re.S)
p.write_text(t, encoding="utf-8")
PY
grep -n '^set(SOURCE_PATH' ~/vcpkgtest/ports/nim-duilib/portfile.cmake
```

3）建议先只跑 Release（首次验证可显著缩短时间）：

```bash
mkdir -p ~/vcpkgtest/triplets
cat > ~/vcpkgtest/triplets/x64-linux-rel.cmake <<'EOF'
set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_BUILD_TYPE release)
# 必需：vcpkg 靠这一行判定目标平台（内置 x64-linux.cmake 里同样有这一行）。
# 缺省时 vcpkg 按 Windows 处理，在非 Windows 主机上直接报
# “Use of Visual Studio's Developer Prompt is unsupported on non-Windows hosts”。
set(VCPKG_CMAKE_SYSTEM_NAME Linux)
EOF
```

4）安装（`sdl3` 由 `vcpkg.json` 的 `!windows` 依赖自动引入，且只启用 `x11` +
`wayland` 两个特性——`sdl3` 的默认特性会拉入 alsa/pulseaudio/pipewire/dbus/udev，
依赖数从十几个涨到 90+；vcpkg 会自动跑 port 自带的 `test_package`）：

```bash
[ -d ~/vcpkg ] || git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh

~/vcpkg/vcpkg install "sdl3[core,x11,wayland]" nim-duilib \
  --overlay-ports=$HOME/vcpkgtest/ports \
  --overlay-triplets=$HOME/vcpkgtest/triplets \
  --triplet x64-linux-rel \
  --x-install-root=$HOME/vcpkgtest/installed
```

为什么要显式写 `"sdl3[core,x11,wayland]"`：**经典模式下 vcpkg 不遵守依赖边上的
`default-features: false`**（实测：只写 `nim-duilib` 时计划里仍是
`sdl3[alsa,core,dbus,liburing,pipewire,pulseaudio,udev,wayland,x11]`；带上显式特性后
变成 `sdl3[core,wayland,x11]`）。命令行的 `[core,...]` 会覆盖默认特性，manifest 模式
则由 port 的 `vcpkg.json` 负责。

期望顺序：Skia 的 `gn gen` + `ninja` 通过（变体目录 `out/llvm.x64.release`，
无 clang 时为 `out/gcc.x64.release`）→ duilib 配置/编译 → 安装 → `test_package`
编译运行并打印 `duilib version: 1.0.2026.1225`、`GlobalManager address: 0x...`、
`resources ok: ...`。

5）安装树检查点（注意 triplet 目录名是第 3 步自定义的 `x64-linux-rel`，不是内置的
`x64-linux`；buildtrees 在 vcpkg 根目录下，不在 `~/vcpkgtest` 里）：

```bash
prefix=~/vcpkgtest/installed/x64-linux-rel
ls "$prefix/lib" | grep -E 'duilib|skia'
ls "$prefix/include/duilib/duilib.h"
ls "$prefix/share/nim_duilib"            # Config/Helpers/PackageInfo/ConfigVersion/usage
ls "$prefix/lib/libSDL3.a"               # sdl3 port 提供（动态 triplet 为 .so）
ls "$prefix/share/sdl3"
ls -l "$prefix/lib/libexpat.a"           # 只该有一份（来自 vcpkg 的 expat）
find ~/vcpkg/buildtrees -maxdepth 6 -name 'llvm.x64.release'   # Skia 变体目录
```

6）手工消费端（`test_package` 未执行或需单独验证时）：

```bash
mkdir -p ~/consumer && cd ~/consumer
cp /path/to/nim_duilib/packaging/vcpkg/ports/nim-duilib/test_package/{CMakeLists.txt,main.cpp} .
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=$HOME/vcpkg/scripts/buildsystems/vcpkg.cmake \
  -DVCPKG_INSTALLED_DIR=$HOME/vcpkgtest/installed \
  -DVCPKG_TARGET_TRIPLET=x64-linux-rel
cmake --build build
./build/test_package      # 期望退出码 0
```

由于安装根是自定义的 `--x-install-root`，必须同时传 `VCPKG_INSTALLED_DIR` 与
`VCPKG_TARGET_TRIPLET`（toolchain 默认安装根是 `~/vcpkg/installed`）；也可以用
`-DCMAKE_PREFIX_PATH=$HOME/vcpkgtest/installed/x64-linux-rel` 绕过 toolchain。

7）常见失败对照：

| 现象 | 处理 |
| :--- | :--- |
| `未找到 gn` | 安装 `gn`（或 `generate-ninja`），确认 `which gn` 有输出 |
| `undefined reference to fribidi_*`（下游链接 `libSDL3.a` 时） | 配置脚本已改为在“前缀里有 `share/sdl3/SDL3Config.cmake`”时使用 `SDL3::SDL3-static` 目标（port-version 7 之后）；旧包可直接覆盖安装树里的 `share/nim_duilib/nim_duilibConfig.cmake` |
| `Use of Visual Studio's Developer Prompt is unsupported on non-Windows hosts` | overlay triplet 少了 `set(VCPKG_CMAKE_SYSTEM_NAME Linux)`（见第 3 步） |
| `alsa currently requires ... autoconf automake libtoolize` 等宿主工具缺失 | 依赖链里的 port 走 autoreconf，装 `sudo apt install autoconf autoconf-archive automake libtool m4 bison` 后重跑 |
| `pipewire … had an unexpected hash`（gitlab.freedesktop.org 归档被重打） | 本 port 已通过关闭 `sdl3` 默认特性规避；若被其他 port 触发，可 overlay 该 port 更新 SHA512，或把 `REF` 改成提交哈希 |
| `gn gen` 报 freetype/fontconfig | `pkg-config --exists freetype2 fontconfig; echo $?` 应为 0，补 `libfreetype-dev`、`libfontconfig1-dev` |
| `unknown target CPU 'x86-64-v3'` | clang < 12 或 gcc < 11：升级编译器，或装上 clang 走 `llvm.x64.release` |
| 配置期报 SDL3 前缀缺失 | 确认 `installed/x64-linux-rel/include/SDL3/SDL.h` 与 `lib/libSDL3.a`（或 `.so`）存在 |
| 安装期报 Skia 库缺失 | `out/<variant>` 未产出 `.a`，看 `buildtrees/nim-duilib/` 下 `skia-gn-*` / `skia-build-*` 日志 |
| `lib/libexpat.a ... in conflict with nim-duilib` | Skia 自带的 vendored expat 与 vcpkg 的 `expat` port 同名；本 port 已在非 Windows 删除该副本并声明 `expat` 依赖（port-version 7 起），重新安装即可 |
| 消费端链接 undefined reference | 多为 SDL3/X11 的传递依赖，收集完整链接命令行与错误 |

**实测记录（2026-12-29，openEuler + gcc 12.3.1，triplet `x64-linux-rel`、port-version 7）**：
Skia 编译约 39 分钟、整包安装 8.8 分钟，`post-build validation` 通过；安装树里
`libduilib.a`、4 个第三方静态库、Skia 全部 `.a`、`libSDL3.a`、`share/nim_duilib` 四件套
齐全，`libexpat.a` 只有 vcpkg 的 expat 一份；消费端 `test_package` 配置/链接/运行全部
通过，输出 `duilib version: 1.0.2026.1225`、`GlobalManager address: 0x…`、
`resources ok: …`。

### 6.3 macOS（`x64-osx` / `arm64-osx`）手工验证

`vcpkg.json` 的 `supports` 已放开到 `osx`（port-version 8，本节的 `x64-osx` 实测后
port-version 收尾为 9）。静态链路与 Linux 完全相同（`libduilib.a` + Skia 的
`.a` + 静态 `libSDL3.a`），差异只有 Skia 的字体后端：macOS 用原生 CoreText，**不设**
`skia_enable_fontmgr_fontconfig` / `skia_use_freetype`，也不需要 freetype/fontconfig
开发包。`x64-osx` 已实测通过，`arm64-osx` 为交叉编译通过、真机运行待补。

1）构建机依赖：

```bash
xcode-select --install                     # clang / clang++ 与 macOS SDK
brew install gn cmake ninja pkg-config     # gn 必须自备（补丁归档只带 bin/gn.exe）
```

消费端需要的 `AppKit/Foundation/Metal/Cocoa/Accelerate/CoreText/CoreGraphics`
由 `nim_duilibConfig.cmake` 的 APPLE 分支自动追加，不需要额外安装。

2）导出快照并改造 overlay port（与 Linux 相同；`supports` 已含 `osx`，无需再改）：

```bash
cd /path/to/nim_duilib          # 仓库根目录
rm -rf ~/vcpkgtest && mkdir -p ~/vcpkgtest/src ~/vcpkgtest/ports
git archive HEAD | tar -x -C ~/vcpkgtest/src
cp -r packaging/vcpkg/ports/nim-duilib ~/vcpkgtest/ports/

# 把“从 GitHub 拉源码”改成本地快照（只替换第一个 vcpkg_from_github 块）
python3 - <<'PY'
import pathlib, re
p = pathlib.Path.home()/"vcpkgtest/ports/nim-duilib/portfile.cmake"
t = p.read_text(encoding="utf-8")
t = re.sub(r"vcpkg_from_github\(\s*OUT_SOURCE_PATH SOURCE_PATH.*?\n\)\n",
           'set(SOURCE_PATH "%s/vcpkgtest/src")\n' % pathlib.Path.home(),
           t, count=1, flags=re.S)
p.write_text(t, encoding="utf-8")
PY

grep '"supports"' ~/vcpkgtest/ports/nim-duilib/vcpkg.json   # 应为 windows | linux | osx
```

3）只跑 Release 的 overlay triplet（内置 `x64-osx`/`arm64-osx` 也是静态，但会同时编
Debug 与 Release，首次验证只跑一份即可）：

```bash
mkdir -p ~/vcpkgtest/triplets
cat > ~/vcpkgtest/triplets/arm64-osx-rel.cmake <<'EOF'
set(VCPKG_TARGET_ARCHITECTURE arm64)     # Intel Mac 改成 x64
set(VCPKG_CRT_LINKAGE dynamic)
set(VCPKG_LIBRARY_LINKAGE static)
set(VCPKG_BUILD_TYPE release)
# 必需：缺了这两行 vcpkg 会按 Windows 处理（内置 arm64-osx.cmake 里同样有）
set(VCPKG_CMAKE_SYSTEM_NAME Darwin)
set(VCPKG_OSX_ARCHITECTURES arm64)       # Intel Mac 改成 x86_64
EOF
```

4）安装（vcpkg 会自动跑 port 自带的 `test_package`）：

```bash
[ -d ~/vcpkg ] || git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh

~/vcpkg/vcpkg install nim-duilib \
  --overlay-ports=$HOME/vcpkgtest/ports \
  --overlay-triplets=$HOME/vcpkgtest/triplets \
  --triplet arm64-osx-rel \
  --x-install-root=$HOME/vcpkgtest/installed
```

期望：Skia 的 `gn gen` / `ninja` 通过且日志里**不出现** fontconfig/freetype，产物目录
为 `out/llvm.arm64.release`（Intel Mac 为 `out/llvm.x64.release`）；duilib 编出
`libduilib.a`；`test_package` 打印 `duilib version: ...`、`resources ok: ...`
（它是控制台程序，不涉及 `.app` 打包）。

5）安装树检查点：

```bash
ls ~/vcpkgtest/installed/arm64-osx-rel/lib | grep -E 'duilib|skia|SDL3'
ls ~/vcpkgtest/installed/arm64-osx-rel/include/duilib/duilib.h
ls ~/vcpkgtest/installed/arm64-osx-rel/share/nim_duilib   # Config/Helpers/PackageInfo/...
ls ~/vcpkgtest/installed/arm64-osx-rel/lib/libduilib*     # 只应有 .a，没有 .dylib
lipo -info ~/vcpkgtest/installed/arm64-osx-rel/lib/libskia.a   # 应为单一架构
```

6）手工消费端（`test_package` 未执行或需单独验证时）：

```bash
mkdir -p ~/consumer && cd ~/consumer
cp /path/to/nim_duilib/packaging/vcpkg/ports/nim-duilib/test_package/{CMakeLists.txt,main.cpp} .
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=$HOME/vcpkg/scripts/buildsystems/vcpkg.cmake \
  -DVCPKG_INSTALLED_DIR=$HOME/vcpkgtest/installed \
  -DVCPKG_TARGET_TRIPLET=arm64-osx-rel
cmake --build build
./build/test_package      # 期望退出码 0
```

7）常见失败对照：

| 现象 | 处理 |
| :--- | :--- |
| `未找到 gn` | `brew install gn`，确认 `which gn` 有输出（补丁归档只带 Windows 版） |
| `Use of Visual Studio's Developer Prompt is unsupported on non-Windows hosts` | overlay triplet 少了 `set(VCPKG_CMAKE_SYSTEM_NAME Darwin)`（见第 3 步） |
| `gn gen` 报 fontconfig / pkg-config 失败 | 走了 Linux 分支：确认 triplet 是 `*-osx*`，且 portfile 里 `if(VCPKG_TARGET_IS_OSX)` 分支存在 |
| 找不到 SDK / `isysroot` | `xcode-select -p` 指向 Command Line Tools 或 Xcode，必要时 `sudo xcode-select --switch` |
| `building for macOS 11.0, but linking object built for 10.13` | 多为告警，可忽略；若报错则显式指定 `VCPKG_OSX_DEPLOYMENT_TARGET`（≥ 11）后重装 |
| arm64 上 `unknown target CPU` / clang 过旧 | 升级 Xcode Command Line Tools，确认 `clang --version` ≥ 14 |
| 安装期报 Skia 库缺失 | 看 `buildtrees/nim-duilib/` 下 `skia-gn-*` / `skia-build-*` 日志 |
| `VCPKG_OSX_ARCHITECTURES="arm64;x86_64"`（universal）失败 | 预期：port 只支持单架构 Skia，不做 universal |

8）**实测记录（2026-12-29，macOS x64 + 虚拟机，triplet `x64-osx-rel`，port-version 9）**：
已安装 `expat` / `sdl3` / `nim-duilib` 三包（`sdl3` 约 1.4 分钟，整包 11 分钟），
`post-build validation` 通过；安装树只有 `.a`
（无 `.dylib`），`libskia.a` 仅 `x86_64`，Skia 变体 `out/llvm.x64.release` 且 gn 参数无
fontconfig/freetype；消费端打印 `- nim_duilib 1.0.2026.1225 (macos-x64, Release, llvm)` 与
`duilib version` / `GlobalManager address` / `resources ok` 三行。同机用 `arm64-osx-rel`
可交叉编译出 arm64 全部静态库（`out/llvm.arm64.release`），但没有 arm64 真机运行记录。

验证过程中修掉的两个 macOS 特有问题（已随代码提交）：配置脚本在未指定
`CMAKE_OSX_ARCHITECTURES` 时被 `CMAKE_SYSTEM_PROCESSOR` 误导而误报架构不匹配；探针
`ExecutableDir()` 只认 `/proc/self/exe`，macOS 上资源校验找错目录。

## 七、已知限制与决策记录

| 项 | 结论 | 原因 |
| :--- | :--- | :--- |
| `sdl3` 特性 | Windows 上可用（可选，默认关闭）；非 Windows 强制依赖 | 依赖 vcpkg 的 `sdl3` port；portfile 传单前缀 + `DUILIB_SDL_INSTALL=OFF`；上游在非 Windows 强制开启 SDL，故 `vcpkg.json` 用 `platform: "!windows"` 的顶层依赖引入 |
| Linux | 已实测通过（2026-12-29，`x64-linux`） | 需要本机 `gn`（补丁归档只带 `bin/gn.exe`）+ freetype/fontconfig/X11 开发包；只支持静态 triplet（动态库模式仍限 Windows MSVC） |
| macOS | `x64-osx` 已实测通过（2026-12-29）；`arm64-osx` 仅交叉编译通过 | 静态链路与 Linux 相同（`libduilib.a` + Skia `.a`），gn 参数走 CoreText（不设 fontconfig/freetype）；需 `brew install gn`；配置脚本在未指定 `CMAKE_OSX_ARCHITECTURES` 时按主机架构判定，避免误报架构不匹配 |
| CEF | 明确不做 | 体积、网络与版本矩阵成本过高 |
| FreeBSD | 不在 `supports` 内 | vcpkg 官方不支持该 target |
| 上游 `install()` 规则 | 保持现状（用 `pack.py` 绕行） | 给 5 个库补 `install()`/导出目标改动大，需单独评估 |

## 八、里程碑与跟进节奏

1. **M1 自用可用**：已完成（阶段 1）。
2. **M2 可分享**：已完成（A-1 方案改为 port 内自编译、A-2 旁路已删、B-4 Debug 体验、C-4 文档校准）。
3. **M3 主仓库准入**：A-1/A-3/A-4/A-5/A-6 均已完成，功能侧就绪；**暂不发版**——
   发版还取决于其它未完成工作（`Build-Deps-Hardening-Plan.md` 的 S2）与测试缺口，
   关闭后再发含 `install()` 的新 tag 并提 PR。
4. **M4 跨平台**：部分完成（C-1 x86/arm64、B-2 `sdl3` 特性、C-2 的 Linux 实现已完成；
   Linux 实测与 macOS 待跟进）。

每完成一项，更新本文件第三节的完成度与对应条目的标记，并在 `Package-Manager-Recipes.md` 同步实测结论。

## 九、待处理事项汇总（2026-12-28）

> 只列**尚未完成**的项；已完成项见第五节的勾选状态。
>
> **发版节奏（2026-12-29 更新）**：`v1.0.2026.1229` 已发布，port 的 `version-string`、
> `REF`、`SHA512` 与 `versions/` 基线已同步到该 tag，原“缺一个含 `install()` 的 tag”
> 这一前置已关闭；剩余事项只有向 vcpkg 主仓库提交 PR（第 2 项）。

| # | 事项 | 状态 | 前置 / 说明 |
| :--- | :--- | :--- | :--- |
| 1 | ~~发一个新 tag（内容含 S1–S6 的 `install()` / `export()`）~~ | **已完成**（2026-12-29） | `v1.0.2026.1229` 已打 tag 并推送；`SHA512`、`version-string`、`versions/` 均已同步 |
| 2 | 把 `ports/nim-duilib` 与 `versions/` 提到 microsoft/vcpkg（fork 分支 + PR） | **后续** | 依赖第 1 项；需要 GitHub 账号权限 |
| 3 | C-2 Linux 实测 / macOS triplet | 已完成 | Linux 已于 2026-12-29 实测通过（openEuler + gcc 12.3.1）；macOS `x64-osx` 同日实测通过（Intel + 虚拟机），`arm64-osx` 交叉编译通过、真机运行待补充（port-version 9） |
| 4 | 二进制缓存命中时的包体积与还原耗时 | **已完成**（2026-12-28） | 见 `Vcpkg-Integration-Gaps.md` 第 6.1 节：x86 528 MB / zip 115.7 MB / 还原 9.9 s（源构建 13 min）；arm64 568 MB / 120.2 MB / 9.1 s（14 min）。体积主因是 duilib 静态库的 `/Z7` 调试信息 |
