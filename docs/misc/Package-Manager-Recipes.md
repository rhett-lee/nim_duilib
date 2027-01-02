# 包管理器 recipe 初稿（vcpkg / Conan）

> 本文是开发过程文档（面向维护者，仅中文）。发版时的操作以
> [发布与打包](../Release.md) 与 [发布 checklist](../Release-Checklist.md) 第 8 节为准。

> 文档日期：2026-12-26
> 关联文档：[GitHub 项目曝光与改进方案](GitHub-Project-Discovery-Plan.md)（4.4 生态分发）
>
> 本文件记录 vcpkg port 与 Conan recipe 的初稿位置、设计取舍、使用方式与尚未补齐的差距。
> 初稿只保证“可自维护的 overlay / 本地 recipe”，**尚未提交 vcpkg 主仓库与 ConanCenter**。

## 一、结论先行

| 项 | 位置 | 状态 |
| :--- | :--- | :--- |
| vcpkg port | `packaging/vcpkg/ports/nim-duilib/`（`vcpkg.json`、`portfile.cmake`、`usage`） | 初稿，可本地 overlay 验证 |
| Conan recipe | `packaging/conan/conanfile.py` | 初稿（Conan 2），可 `conan create` 自建 |
| 提交社区 | vcpkg 主仓库 PR、ConanCenter Index PR | `[你]`，需先补齐第三节的差距 |

recipe 复用了仓库已有的两套能力，不重复实现打包逻辑：

- 编译走根工程 CMake（`build.py` 同款入口，关闭预检与依赖自举）；
- 安装走上游 `cmake --install`（`DUILIB_INSTALL=ON`），`include/`、`lib/`、`bin/`
  与 `share/nim_duilib/`（配置 + 导出目标）一次装齐，下游
  `find_package(nim_duilib CONFIG REQUIRED)` 直接可用；GitHub Release 资产仍由
  `build/pack.py` 产出，两者布局相容（配置脚本按“候选 + 存在性探测”兼容
  `lib/cmake/nim_duilib` 与 `share/nim_duilib`）。

## 二、为什么不能照抄普通 recipe

这三点决定了 recipe 的形态，也是与常见 C++ 库最大的差异：

1. **Skia 是“源码树依赖”，不是“已安装库”**
   `duilib/CMakeLists.txt` 直接编译 Skia 源码树里的
   `tools/window/WindowContext.cpp`、`tools/ganesh/gl/win/SkWGL_win.cpp` 等文件，
   并从 `<skia>/out/<变体>/` 链接静态库。因此 vcpkg 已安装形态的 `skia` port
   无法满足要求，recipe 必须拿到 Skia 源码树 + 指定变体的构建产物。
2. **Skia 需要用项目自带参数构建**
   `cmake/duilib_deps_run.cmake` 里的 gn 参数（关闭 png/jpeg/webp/zlib/icu 等）
   与 `build/skia_patch/skia.2026-10-30.src.zip` 的覆盖文件是配套的，换一套
   Skia 产物会出现 ABI 或链接行为差异。
3. **SDK 是单配置的（上游已补 `install()` 规则）**
   库产物固定落在 `lib/<arch>/<Config>`，一个 SDK 包只对应一种配置与一种工具链；
   这与 vcpkg “一个 triplet 同时提供 Release/Debug 两套”的默认模型冲突，
   也与 Conan 的多配置模型冲突。上游 `install()` 规则因此明确拒绝多配置生成器
   （D-1），两个 recipe 都必须用单配置生成器：vcpkg 走 portfile 内的单配置
   逻辑（Release 默认，Debug 用 `DUILIB_VCPKG_DEBUG_ONLY=ON`），Conan 走 Ninja。

据此，portfile 采用的方案是：

> **Skia 私有依赖化：下载阶段取 Skia 源码，构建阶段在 port 内自编译。**
> portfile 用 `vcpkg_from_github` 拉取 `google/skia`（提交号取自
> `cmake/third_party_versions.json`），解压随 nim_duilib 源码分发的补丁归档
> `build/skia_patch/*.src.zip`（含 gn/ninja 可执行文件与 vendored expat），
> 再用归档自带的 `gn.exe` + `ninja.exe` 按同一套 gn 参数编译出变体目录
> （Unix 改用本机 `gn` + vcpkg 的 `ninja`），
> 最后把 Skia 静态库一并装进本包。下游只看到 `nim_duilib::duilib`。
>
> 早期用“预置 Skia 路径”的旁路（环境变量 / `skia-path.txt`）已全部删除。

## 三、已知差距（提交社区前必须补齐）

| # | 差距 | 影响 | 建议做法 |
| :-: | :--- | :--- | :--- |
| 1 | ~~`SHA512` 占位值~~ | 已解决 | 已填入当前版本 tag（`v1.0.2026.1230`）的真实校验值（早期为 `v1.0.2026.1225`） |
| 2 | ~~依赖靠预置路径（`skia-path.txt`）~~ | 已解决 | portfile 在 port 内下载并编译 Skia（`vcpkg_from_github` + 补丁归档 + gn/ninja），不再需要任何外部预置路径；`skia-path.txt` 与环境变量旁路已删除 |
| 3 | 只安装单一配置（按设计） | `x64-windows` 默认要 Release + Debug | portfile 已强制单配置（未指定时只构建 Release），Debug 需在 overlay triplet 里写 `DUILIB_VCPKG_DEBUG_ONLY=ON` 另装一次；`sdl3` 开启时依赖保持标准多配置安装（否则 sdl3 会删掉 debug/include），portfile 再合并 SDL3 Debug 前缀并补齐 Debug 包布局。Debug + sdl3 已实测通过 |
| 4 | CEF 未纳入 | 有 WebView 需求的用户拿不到 CEF 版本 | CEF 需要整包二进制发行版（约 300 MB）+ 编译 wrapper，建议先只在 SDK 发布包里提供，recipe 保持 `DUILIB_ENABLE_CEF=OFF` |
| 5 | ~~平台范围限于 Windows~~ 已解决 | 补丁归档里的 `gn.exe` / `ninja.exe` 是 Windows 可执行文件，Linux/macOS 无法在 port 内直接复用 | `vcpkg.json` 的 `supports` 已放开为 `"windows | linux | osx"`：Unix 分支改用本机 `gn` + `vcpkg_find_acquire_program(NINJA)`，Skia 变体为 `<llvm|gcc>.<arch>.release`；Linux 字体后端换 fontconfig/freetype（需 `gn`、`pkg-config`、freetype/fontconfig 开发包），macOS 走 CoreText（gn 参数不带 fontconfig/freetype，`brew install gn` 即可）。Windows 的 x64/x86/arm64、Linux 的 `x64-linux`、macOS 的 `x64-osx` 均已实测；`arm64-osx` 为交叉编译通过（真机运行待补） |
| 6 | ~~Conan 侧未提供 `test_package`~~ | 已解决 | `packaging/conan/test_package/` 已补：`find_package` + 链接 + 版本宏 + 资源检查，随 `conan create` 自动执行 |
| 7 | ~~上游 `install()` 规则缺失~~ | 已解决 | 上游已补 `install()`/`install(EXPORT)`（见 `docs/misc/Install-Export-Assessment.md` S1–S4）；portfile 改用 `vcpkg_cmake_install()` + `vcpkg_cmake_config_fixup(PACKAGE_NAME nim_duilib)`，不再经 `pack.py` 中转 |
| 8 | ~~运行库与 triplet 的匹配~~ | 已解决 | 按 `VCPKG_CRT_LINKAGE` 传 `DUILIB_MD`；库类型由 triplet 的 `BUILD_SHARED_LIBS` 驱动（上游 `DUILIB_DLL` 默认跟随它，仅 Windows MSVC 生效；非 Windows 始终静态），portfile 不再人工翻译；Skia 变体由 portfile 按 `VCPKG_CRT_LINKAGE` + 配置自行编译 |
| 9 | ~~vcpkg post-build 检查 6 项告警~~ | 已解决 | 安装 `usage`、声明 `VCPKG_POLICY_DLLS_IN_STATIC_LIBRARY` / `MISMATCHED_NUMBER_OF_BINARIES`；CMake 配置改落 `share/nim_duilib`，`vcpkg_cmake_config_fixup` 可正常处理，不再需要跳过 `lib/cmake` 位置检查 |
| 10 | ~~port 只能对上“含 install() 的发版”~~ | 已解决 | 当前 `v1.0.2026.1230`（port-version 3）已含 S1–S6 的 install/export 与 `cmake/sdk_headers.json`，portfile 的 `REF "v${VERSION}"`、`SHA512`、`vcpkg.json` 的 `version-string` 与 `versions/` 基线均已同步 |

状态汇总：1、2、6、7、8、9、10 已完成；3 按设计保留（单配置）；4（CEF）是有意限制；
5 已放开到 Linux 与 macOS（`x64-linux`、`x64-osx` 均于 2026-12-29 实测通过，arm64-osx
为交叉编译通过）。`v1.0.2026.1229` 起 port 直接引用远端 tag，不再需要 overlay 快照改造。
Conan recipe 的平台范围同为 Windows / Linux / macOS（FreeBSD 拒绝），非 Windows 的
SDL3 依赖声明已补齐，但实跑只覆盖 Windows x64（第六节有状态表）。

## 四、vcpkg 本地验证

portfile 自身完成 Skia 的下载与编译，本地验证不需要任何预置路径，也不需要
`skia-path.txt`（该旁路已删除）：

```powershell
E:\develop\vcpkg\vcpkg.exe install nim-duilib `
  --overlay-ports=<仓库>\packaging\vcpkg\ports --triplet x64-windows-static
```

port 内生成两个 Skia 变体目录，命名沿用 `cmake/duilib_skia_variants.cmake` 的候选规则
（`llvm` 前缀是上游对“MSVC ABI + Windows”变体的既有命名，与实际编译器无关）：

| triplet | 运行库 | Skia 变体（Release / Debug） | 实测（2026-12-28，2026-12-31 补充） |
| :--- | :--- | :--- | :--- |
| `x64-windows-static` | `/MT` | `llvm.x64.release` / `llvm.x64.debug` | 安装 + 消费端运行 |
| `x64-windows-static-md` | `/MD` | `llvm.x64.release.md` / `llvm.x64.debug.mdd` | 安装 + 消费端运行 |
| `x64-windows`（DLL） | `/MD` | `llvm.x64.release.md` / `llvm.x64.debug.mdd` | 安装 + 消费端运行 |
| `x64-windows-static-dbg`（overlay，`DUILIB_VCPKG_DEBUG_ONLY=ON`） | `/MTd` | `llvm.x64.debug` | 安装 + Debug 消费端运行（含 `sdl3`，SDL3 3.5.2，exit 0） |
| `x86-windows-static-rel`（overlay，`VCPKG_BUILD_TYPE=release`） | `/MT` | `llvm.x86.release` | 安装 + 消费端运行（exit 0） |
| `arm64-windows-static-rel`（同上） | `/MT` | `llvm.arm64.release` | 安装 + 消费端编译链接（无真机，未运行） |

`sdl3` 特性组合实测（2026-12-31）：`x64-windows-static-md`、`x64-windows`（DLL）、
`x86-windows-static-rel`、`arm64-windows-static-rel` 的 `nim-duilib[sdl3]` 均完成安装
与消费端 CMake 构建验证（消费端检测到 SDL3 3.5.2；arm64 仅编译链接，无真机运行）；
Debug 组合见上表 `x64-windows-static-dbg`。

`x86` / `arm64` 的 triplet 名带 `-rel` 后缀，是为了用 overlay triplet 固定
`set(VCPKG_BUILD_TYPE release)` 只构一个配置（portfile 里 Skia 与 duilib 都是单配置）。

动态库（DLL + /MD）把 triplet 换成 `x64-windows`。

Debug 需独立的安装根（vcpkg 对同 triplet 同 ABI 只装一次）：

```powershell
# overlay triplet（x64-windows-static-dbg.cmake）：
#   set(VCPKG_TARGET_ARCHITECTURE x64)
#   set(VCPKG_CRT_LINKAGE static)
#   set(VCPKG_LIBRARY_LINKAGE static)
#   set(DUILIB_VCPKG_DEBUG_ONLY ON)
# 不要写 set(VCPKG_BUILD_TYPE debug)：开启 sdl3 时依赖会变成单配置 Debug，
# vcpkg 的 sdl3 配方会删除 debug/include，下游拿不到 SDL3 头文件。
E:\develop\vcpkg\vcpkg.exe install 'nim-duilib[sdl3]' `
  --overlay-ports=<仓库>\packaging\vcpkg\ports --overlay-triplets=<triplet 目录> `
  --triplet x64-windows-static-dbg --x-install-root=E:\develop\vcpkg\installed-debug
```

**验证未发版的改动**：portfile 从 `v${VERSION}` 对应的 GitHub tag 取源码，工作区的
改动在被发版前不会进入构建。若要在发版前验证 portfile 逻辑，可把端口目录临时复制一份，
把 `vcpkg_from_github(...)` 换成 `set(SOURCE_PATH "<工作区快照>")`（快照可用
`git archive` 导出 HEAD），再以该副本作为 `--overlay-ports`；仓库内的 portfile
保持干净，不保留任何本地旁路。

`v1.0.2026.1229` 起该旁路不再需要：tag 内已含 `cmake/duilib_install.cmake` 与
`cmake/sdk_headers.json`，直接 `vcpkg install --overlay-ports=...` 就是端到端验证
（portfile 拉的就是该 tag）。改动 portfile 后仍按上面的快照方式验证。

下游接入：

```cmake
find_package(nim_duilib CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE nim_duilib::duilib)
```

## 五、registry 基线（versions/）

提交 vcpkg 主仓库时，除了 `ports/nim-duilib/` 还需要两个版本文件；本仓库按同名
路径维护，`git-tree` 必须与端口目录内容一致（vcpkg 用它从 git 对象库取端口文件）：

```text
packaging/vcpkg/ports/nim-duilib/            -> ports/nim-duilib/
packaging/vcpkg/versions/n-/nim-duilib.json  -> versions/n-/nim-duilib.json
packaging/vcpkg/versions/baseline.json       -> versions/baseline.json
```

维护方式（`git-tree` 是内容哈希，与目录位置无关，可在提交前算好）：

```powershell
python build\vcpkg_versions.py --check    # 校验 versions 与端口目录是否一致
python build\vcpkg_versions.py --update   # 生成/更新两个文件
```

规则：**同一版本的内容有变化时，必须递增 `vcpkg.json` 的 `port-version`**，
而不是覆盖已有 `git-tree`；`--update` 默认会拒绝覆盖并提示，`--force` 仅用于
尚未发布的版本。

`--overlay-ports` 消费时不读 versions，所以本地安装不需要这两个文件；要验证
registry 模式，需把 `ports/nim-duilib` 与 `versions/` 镜像到一个 git 仓库根，
再用 manifest 声明（vcpkg 的 git registry 要求 `ports/` 与 `versions/` 位于仓库根）：

```json
{
  "default-registry": { "kind": "git", "repository": "<vcpkg 仓库>", "baseline": "<commit>" },
  "registries": [
    { "kind": "git", "repository": "<镜像仓库>", "baseline": "<commit>", "packages": [ "nim-duilib" ] }
  ]
}
```

`vcpkg install --dry-run` 能列出 `nim-duilib:x64-windows-static@<版本> -- git+<镜像仓库>@<git-tree>`
即表示两个文件正确。

验证结果（2026-12-31）：

- 完整 registry 布局（官方 vcpkg 的 `ports/`、`versions/`、`scripts/` + 本仓库端口与合并后的
  `baseline.json`）执行 `vcpkg x-ci-verify-versions --vcpkg-root=<完整 registry 根> --verbose`
  通过；
- 本地 git registry（`file://` 仓库 + manifest 配置，未使用 `--overlay-ports`）实际安装
  `nim-duilib:x64-windows-static@1.0.2026.1230#3`，并完成消费端 CMake 配置、编译与运行
  （exit 0）；
- 注意：`vcpkg-configuration.json` 的 `default-registry`（包括 `builtin`）与自定义 registry
  均要求 `baseline` 字段，自定义 registry 仓库根还需包含 `versions/baseline.json`。

以上流程已固化为回归脚本（需要 `VCPKG_ROOT` 或 `--vcpkg-root`）：

```powershell
python build\testing\vcpkg_registry_regression.py
python build\testing\vcpkg_registry_regression.py --dry-run          # 只做 versions/x-ci/dry-run
python build\testing\vcpkg_registry_regression.py --work-dir out --keep
```

脚本依次执行 `vcpkg_versions.py --check`、完整 registry 布局的 `x-ci-verify-versions`、
本地 git registry 的 `vcpkg install --dry-run`，再用 vcpkg CMake toolchain 配置、编译并运行消费端。

## 六、Conan 本地验证

一条命令即可，依赖由配方自动准备（没有任何手工编译步骤）：

```bash
python3 -m pip install --user conan ninja      # ~/.local/bin 记得在 PATH 里
conan create packaging/conan -s build_type=Release -s compiler.cppstd=20
```

Windows 上运行库要与 Skia 变体一致（`llvm.x64.release` 是 `/MT`），再补一个设置：

```powershell
conan create packaging/conan -s build_type=Release -s compiler.runtime=static -s compiler.cppstd=20
```

依赖根的选择顺序（`recipe` 的 `_deps_root`）：`NIM_DUILIB_DEPS_ROOT` → `~/.nim_duilib/deps`
（跨多次 `conan create` 复用，避免重复构建 Skia）。复用本地检出里已准备好的 `../skia`
与 `../SDL3` 时，加 `export NIM_DUILIB_DEPS_ROOT=$(cd .. && pwd)`。

`build()` 的两步与 `build.py deps` → `build.py build` 等价，但复用同一个 Ninja 构建树：
先用上游 `DUILIB_DEPS_MODE=prepare` 配置（此时只生成 `duilib_deps` 目标），构建该目标
把 Skia 与 SDL3 装到依赖根，再用 `DUILIB_DEPS_MODE=off` 重新配置并正式构建。

recipe 使用单配置生成器 Ninja，需要 `ninja` 在 `PATH` 中（`pip install ninja`，或把
Visual Studio 自带的 `.../Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja` 加入
`PATH`）；缺少时 `validate()` 会直接给出提示，而不是在 configure 阶段报 `CMAKE_MAKE_PROGRAM`。

仍可显式指定依赖（复用已准备好的产物、跳过自动准备）：设置 `NIM_DUILIB_SKIA_ROOT` +
`NIM_DUILIB_SKIA_VARIANT`（非 Windows 还要 `NIM_DUILIB_SDL_ROOT`）后，recipe 进入显式
模式，只校验这些路径、不触发依赖构建。SDL3 前缀含 `include/SDL3/SDL.h` 与库即可：
静态 `libSDL3.a`，或非 Windows 默认的共享 `libSDL3.so`。

上游 install 规则会把 SDL3 头文件与库一并装进本包，下游不需要再单独找 SDL3。Windows 上
SDL3 是可选特性（`-o sdl3=True`）。

Conan 平台支持与实跑状态（2026-12-30）：

| 平台 | recipe 支持 | 实跑状态 |
| :--- | :--- | :--- |
| Windows x64 / MSVC（静态 `/MT`） | 是，需 `-s compiler.runtime=static -s compiler.cppstd=20` | **已实测**：`conan create` + `test_package` 通过 |
| Windows x86 / arm64 | 是（arch 映射 `x86` / `armv8`） | 未实测 |
| Linux x64 | 是（自动准备共享 SDL3；gcc 12 / Ninja / gn 齐备） | **已实测**：`conan create` + `test_package` 通过（含 `wl_*` 链接） |
| macOS x64 / arm64 | 是（frameworks，`brew install gn`） | 未实测 |
| FreeBSD | 否（`validate()` 直接抛 `ConanInvalidConfiguration`） | — |

与 vcpkg port 的关系：两者都从源码构建依赖（vcpkg 用 port 依赖，Conan 用上游
`duilib_deps` 目标），下游拿到的包布局与链接项一致。

`conan create` 会连带跑 `packaging/conan/test_package/`：`find_package(nim_duilib)`、
链接 `nim_duilib::duilib`、读取版本宏、检查 `resources/themes/default/global.xml`。

recipe 与 vcpkg port 的对齐点（2026-12-28）：

- 打包走同一套安装规则：`DUILIB_INSTALL=ON` + `cmake.install()`，产物布局
  （`include/`、`lib/`、`bin/`、`share/nim_duilib`）与安装树、vcpkg 包同源，
  recipe 不再自己收集头文件/库（原 `_sdk_headers()`、`_lib_dir()` 已删除）。
- 绕开 D-1 的方式：上游 install 规则拒绝多配置生成器，因此 `layout()` 与
  `CMakeToolchain` 都固定 `Ninja`（与仓库 `CMakePresets.json` 默认生成器一致），
  `cmake --install` 也就不再需要 `--config`。
- 头文件裁剪、Skia/SDL3/WebView2 落位只由 `cmake/duilib_install.cmake` 维护一份，
  与 `build/pack.py`、vcpkg port 共读 `cmake/sdk_headers.json`。
- Windows 上补上 WebView2：`DUILIB_WEBVIEW2=1`、转发
  `include/duilib/third_party/Microsoft.Web.WebView2/...`、链接 `WebView2LoaderStatic`、
  复制 loader DLL 到 `bin/`，并补 `WinInet`。此前 `DUILIB_WEBVIEW2=0` 与实际编译
  宏不一致，属于真实缺陷。
- 链接需求与 `packaging/cmake/nim_duilibConfig.cmake` 对齐（SDL 时的
  `Version/Winmm/Setupapi/Hid/Mincore/Dinput8`，MSVC 的 `/utf-8`）。

下游接入（`conanfile.txt`）：

```text
[requires]
nim-duilib/1.0.2026.1230

[generators]
CMakeDeps
CMakeToolchain
```

```cmake
find_package(nim_duilib CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE nim_duilib::duilib)
```

运行期资源（`resources/themes/default/global.xml`）随包放在 `bin/resources`，
需要调用方在程序启动前把该目录同步到可执行文件旁边。

## 七、如何测试验证

分三层，从便宜到贵；前两层不需要安装 vcpkg。

### 6.1 静态检查（秒级）

```powershell
python -m json.tool packaging/vcpkg/ports/nim-duilib/vcpkg.json   # vcpkg.json 合法性
python -m py_compile packaging/conan/conanfile.py                 # recipe 语法
```

再核对版本三处一致：`vcpkg.json` 的 `version-string`、`conanfile.py` 的 `version`、
`duilib/duilib_version.h` 推导出的版本号（当前均为 `1.0.2026.1230`）。

### 6.2 等价验证（不装 vcpkg，已实测通过）

原理：portfile 的安装阶段就是「按 SDK 参数出包 → 取 include/lib/bin → 装到前缀」，
把这三步手工跑一遍，即可验证最容易出错的部分（参数、布局、CMake 包配置）。

第一步，按 portfile 的参数出包（注意 `--lib-dir` 必须指到
`lib/<arch>/<Config>`，这是**直接包含** `duilib.lib` 的目录）：

```powershell
python build\pack.py --config Release --arch x64 `
  --lib-dir lib\x64\Release `
  --skia-lib-dir E:\develop\skia\out\llvm.x64.release `
  --out-dir E:\temp\vcpkg-verify\sdk
```

预期最后一行形如：

```text
产物      : E:\temp\vcpkg-verify\sdk\nim_duilib-1.0.2026.1225-win-x64.zip（37.1 MB）
```

第二步，解压 zip，把其中的 `include`、`lib`、`bin` 三个目录复制到 `<prefix>`，
检查五个关键文件全部存在：

```text
include\duilib\duilib.h
lib\duilib.lib
lib\cmake\nim_duilib\nim_duilibConfig.cmake
lib\cmake\nim_duilib\nim_duilibPackageInfo.cmake
bin\resources\themes\default\global.xml
```

第三步，用最小工程验证 `find_package` 与运行期资源复制：

```cmake
find_package(nim_duilib CONFIG REQUIRED)
add_executable(smoke main.cpp)
target_link_libraries(smoke PRIVATE nim_duilib::duilib)
nim_duilib_copy_runtime(smoke RESOURCES)
```

```powershell
cmake -S consumer -B consumer\build -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_PREFIX_PATH=E:\temp\vcpkg-verify\packages
cmake --build consumer\build --config Release
consumer\build\Release\smoke.exe
```

预期输出：

```text
-- nim_duilib 1.0.2026.1225 (win-x64, Release, msvc)
duilib version: 1.0.2026.1225
GlobalManager address: 00007FF...
```

多配置生成器会额外打印“发布包是单配置”的警告，属预期。实测记录（2026-12-26）：
604 个文件 / 37.1 MB 的 zip，配置、编译、链接与运行全部通过，
`nim_duilib_copy_runtime(... RESOURCES)` 正确复制了 `resources/` 与 `WebView2Loader.dll`。

### 6.3 真实 vcpkg 验证（2026-12-26 实测）

> 本节正文保留 2026-12-26 的早期验证记录（当时依赖 `skia-path.txt` 旁路）；
> 该旁路已删除，当前 portfile 自行下载并编译 Skia（见第四节）。

**环境**：`E:\develop\vcpkg`（vcpkg 2026-11-30）、MSVC 14.44、CMake 4.5.1、Ninja 1.13.2。

**准备 Skia**：vcpkg 构建 port 时会过滤环境变量，`NIM_DUILIB_SKIA_ROOT` 在 portfile 中
读不到，本地验证改用端口目录内的 `skia-path.txt`（第一行 Skia 源码树、第二行
`out/` 下的变体名，已写入 `.gitignore`）；提交到 vcpkg 主仓库前必须删除这条旁路。

```text
packaging\vcpkg\ports\nim-duilib\skia-path.txt
E:\develop\skia
llvm.x64.release
```

**安装**：

```powershell
E:\develop\vcpkg\vcpkg.exe install nim-duilib `
  --overlay-ports=<仓库>\packaging\vcpkg\ports `
  --triplet x64-windows-static
```

**实测结果**：

| 组合 | triplet | Skia 变体 | 结果 |
| :--- | :--- | :--- | :--- |
| Release /MT | `x64-windows-static` | `llvm.x64.release` | 通过：安装 539 文件，消费端编译 + 链接 + 运行通过 |
| Debug /MTd | `x64-windows-static-dbg`（overlay，`DUILIB_VCPKG_DEBUG_ONLY=ON`）+ 独立 `--x-install-root` | `llvm.x64.debug` | 通过：含 `sdl3` 特性时安装成功，消费端 Debug 编译 + 运行通过（SDL3 3.5.2，exit 0） |
| Release /MD | `x64-windows-static-md` | `llvm.x64.release.md` | 通过：安装 539 文件，消费端编译 + 链接 + 运行通过（exit 0） |
| 动态库 | `x64-windows` | `llvm.x64.release.md` | 通过：安装 539 文件（`bin/duilib.dll` + 导入库），消费端运行 exit 0 |
| 无 Skia 预置 | — | — | 历史：当时按预期报 “需要预置 Skia 源码树” 的 FATAL_ERROR；当前 portfile 已自行准备 Skia，见第四节 |

**踩坑与已修正项**：

1. vcpkg 2026 版会拉取 cmake 4.5.1 / ninja 1.13.2 / 7zr / python 3.15.2 / pwsh 7；
   网络受限时可把文件按 SHA512 放入 `assetcache\<sha512-hex>`，并设
   `X_VCPKG_ASSET_SOURCES=x-azurl,file:///.../assetcache,,read` 走本地缓存。
2. 所有 triplet 共用同一份源码副本，而上游库输出固定为 `<源码>/lib/<arch>/<Config>`，
   portfile 因此在配置前 `file(REMOVE_RECURSE "${SOURCE_PATH}/lib")`；否则 `/MT`
   与 `/MD` 的产物互混，下游出现 LNK4098 / LNK1169。
3. `x64-windows` 会向 CMake 传 `BUILD_SHARED_LIBS=ON`，若直接构建会因导出符号不全产生
   275 个未解析符号；DLL 必须走上游的 `DUILIB_DLL` 开关（隐式 `/MD`）。portfile 因此按
   `VCPKG_LIBRARY_LINKAGE` 传 `-DDUILIB_DLL`，并保留 `-DBUILD_SHARED_LIBS=OFF`
   以免影响其它目标。
4. `DUILIB_SKIA_LIB_SUBPATH` 未声明为 cache 变量，需 `MAYBE_UNUSED_VARIABLES`，
   否则 vcpkg 报“未使用变量”警告。
5. 静态库 + `/MD` 曾出现 `libcpmt.lib ... MT_StaticRelease` 不匹配：根因是
   `skia-path.txt` 仍指向 `/MT` 的 `llvm.x64.release`，改配 `.md` 变体后即通过；
   这**不是**上游缺陷，务必保证变体与 triplet 的 CRT 一致（见第四节表格）。
6. `skia-path.txt` 是唯一可变入口：切换 triplet 时必须同步第二行的 Skia 变体
   （`/MT` 用 `llvm.x64.release`，`/MD` 与 DLL 用 `llvm.x64.release.md`，
   Debug 用 `llvm.x64.debug` / `llvm.x64.debug.mdd`），否则会出现 CRT 不匹配错误。

**当前限制**：

- `x64-windows`（DLL + `/MD`）、`x64-windows-static`（`/MT`）、
  `x64-windows-static-md`（静态库 + `/MD`）在 Release 下均可用；Debug 已验证
  `x64-windows-static`（含 `sdl3`，`DUILIB_VCPKG_DEBUG_ONLY=ON`），`sdl3` 其他
  Windows 组合见第四节；
- `sdl3` 在 Windows 是可选特性（默认关闭）：`nim-duilib[sdl3]` 会依赖 vcpkg 的
  `sdl3` port，portfile 把 `<installed>/<triplet>` 作为上游要求的单前缀传入，并关掉
  `DUILIB_SDL_INSTALL` 避免与 `sdl3` port 重复安装同一批文件；非 Windows 上上游强制
  开启 SDL，`sdl3` 由 `vcpkg.json` 里带 `"platform": "!windows"` 的顶层依赖自动引入，
  且关闭其默认特性、只启用 `x11` + `wayland`（Linux）——duilib 不使用 SDL 的音频/手柄
  接口，这样可以避开 alsa/pulseaudio/pipewire/dbus/udev 整条重依赖；
- `sdl3` 默认特性里的 `pipewire` 曾因 GitLab 归档被重打而哈希不符，这也是裁剪特性的
  直接起因；注意**经典模式不遵守依赖边的 `default-features: false`**，命令行安装需写成
  `vcpkg install "sdl3[core,x11,wayland]" nim-duilib ...` 才会真正裁剪（manifest 模式
  由 port 的 `vcpkg.json` 保证）；
- CEF 固定 `DUILIB_ENABLE_CEF=OFF`；
- Linux（`x64-linux`）只支持静态 triplet：Skia 变体 `<llvm|gcc>.<arch>.release`，
  需要构建机自备 `gn`、`pkg-config`、freetype/fontconfig 开发包；
- macOS（`x64-osx` / `arm64-osx`，同样只支持静态 triplet）：gn 参数走 Skia 原生
  CoreText（不设 fontconfig/freetype，也不需要这些开发包），静态链路与 Linux 相同；
  `supports` 已放开为 `windows | linux | osx`，`x64-osx` 实测通过，`arm64-osx`
  交叉编译通过、真机运行待补充。

### 6.4 尚未覆盖的部分

- CEF：portfile 固定关闭，接入方式见第三节差距表；
- 非 Windows triplet：Linux 与 macOS x64 均已实测通过（`supports: windows | linux | osx`，
  2026-12-29）；macOS arm64 为交叉编译通过、真机运行待补充；FreeBSD 仍未支持
  （Windows 的 x64/x86/arm64 均已实测）；
- ~~`conan create` 未实跑~~ **已覆盖**（2026-12-28）：`packaging/conan` 的 recipe 已按
  `conan create` 全流程实跑，见第六节；`test_package` 也随 `conan create` 自动执行。

### 6.5 Skia 版本兼容性探测：vcpkg m148 vs 本仓库 m142（2026-12-27 实测）

**Skip to conclusion**：m148 headers compile the whole `duilib/RenderSkia` clean (0 errors,
27/27 files); the blocking issue is not the API but the network — the vcpkg skia port cannot
be built here because its four `googlesource` externals are unreachable. Link-level probing
therefore remains unverified in this environment.

**为什么做这个探测**

vcpkg 官方 `skia` port 是 **148**（`ports/skia/vcpkg.json`，
`REF = e7c90ecca9444fe09598f1630ab7cee2c0ee027a`），本仓库跟踪的是 **m142** 线
（`cmake/third_party_versions.json` 的 `skia.default = e46ba84356043800523c401eaec9ecfd5cb67539`）。
两者相差 6 个里程碑。若 m148 的接口与 duilib 现有用法不兼容，则“vcpkg 直接装 skia、
duilib 复用官方包”这条路根本走不通，必须先得到这个结论再做其它设计。

**探测方法（离线、MSVC 直编，不依赖网络与 vcpkg）**

已解压 m148 源码树 `E:\develop\temp\skia148\skia-e7c90ecc...`（`include/` 453 个文件、
`src/` 2488 个、`tools/` 695 个，完整）。用与被探测两端一致的编译选项直接调 `cl.exe`：

```powershell
$env:INCLUDE = "$vc\include;$sdk\Include\$v\ucrt;$sdk\Include\$v\um;$sdk\Include\$v\shared"
$env:LIB     = "$vc\lib\x64;$sdk\Lib\$v\ucrt\x64;$sdk\Lib\$v\um\x64"
& cl.exe /c /nologo /std:c++20 /EHsc /UTF-8 /DSK_GANESH /DSK_GL /DSK_RELEASE /w `
         "/I<m148 源码树>" "/I<仓库根>" "/I<仓库根>\duilib" `
         "/Fo<输出目录>" "<待探测的 .cpp>"
```

`/DSK_GANESH /DSK_GL /DSK_RELEASE` 与 `duilib/CMakeLists.txt` 第 48 行的
`add_definitions` 完全一致；include 根同时给仓库根与 `duilib/`，因为 duilib 源码里
既有 `duilib/Render/IRender.h` 这种带前缀的写法，也有相对 `duilib/` 的写法。

**结果一：duilib 全部渲染源文件在 m148 头下编译**

对 `duilib/RenderSkia/*.cpp` 全量 27 个文件逐个编译：

```text
TOTAL_ERRORS=0        （27/27 文件 exit=0）
```

其中包含三个高风险目标：

| 文件 | 规模 | 风险点 |
| :--- | :--- | :--- |
| `Render_Skia.cpp` | 117 KB | 密集调用 Skia 公开 API（Canvas / Paint / Font / TextBlob / Image） |
| `Render_Skia_Windows.cpp` | — | 直接 include `tools/window/DisplayParams.h` |
| `SkGLWindowContext_Windows.cpp` | 23 KB | 直接 include `tools/window/GLWindowContext.h`，并使用 `GrDirectContextPriv` 等私有 API |

**结果二：m148 自带的 tools 源码用 MSVC 可编译**

```text
tools/window/WindowContext.cpp            exit=0 errors=0
tools/window/GLWindowContext.cpp          exit=0 errors=0
tools/ganesh/gl/win/SkWGL_win.cpp         exit=0 errors=0
```

Skia 上游用 clang-cl 构建 tools，这里验证了 MSVC 14.44 + `/std:c++20` 也能过，
是“把 tools 源码 vendored 进 duilib”这条路的必要前提。

**结果三：头文件逐字节比对**

duilib 实际引用的 Skia 公开头共 42 个：

| 维度 | 数量 |
| :--- | :--- |
| m142 与 m148 逐字节相同 | 10 |
| 内容有改动但编译通过 | 32 |
| 在 m148 中被删除 | **0** |

32 个“有改动”的头全部仍能从 m148 编译通过，说明改动属于增补/内部实现调整，
没有破坏 duilib 用到的任何签名。

`tools/window` 的 4 个头：

| 头文件 | 差异 |
| :--- | :--- |
| `WindowContext.h` | 逐字节相同 |
| `GLWindowContext.h` | 逐字节相同 |
| `RasterWindowContext.h` | 逐字节相同 |
| `DisplayParams.h` | 仅一行：`src/core/SkMathPriv.h` → `src/base/SkMathPriv.h` |

**结果四：duilib 自身对 Skia 私有头的依赖只有一处**

`duilib` 源码中引用的 Skia 私有头仅
`SkRasterWindowContext_SDL.h:12` 的 `#include "src/core/SkAutoMalloc.h"`。
m148 已把它从 `src/core/` 移到 `src/base/`。该头只在 SDL 渲染路径生效
（Windows 下 `DUILIB_BUILD_FOR_SDL` 未定义，不参与编译），所以上述 27 文件零错误
并不覆盖它；将来做跨平台时需要同步改这一行。

**结果五：vcpkg skia 的安装布局（读 portfile 得到，非实测）**

```cmake
file(COPY "${SOURCE_PATH}/include" "${SOURCE_PATH}/modules" "${SOURCE_PATH}/src"
     DESTINATION "${CURRENT_PACKAGES_DIR}/include/skia"
     FILES_MATCHING PATTERN "*.h")
```

即安装后 `<prefix>/include/skia/{include,modules,src}/**.h` 都在，
**唯独不含 `tools/`**。这一点很关键：私有头由 vcpkg 提供，不需要 duilib 复制；
需要 vendored 的只有 `tools/window` 的 6 个文件（Windows 再加
`tools/ganesh/gl/win/SkWGL.h` + `SkWGL_win.cpp`），与 543 行的评估结论吻合。

**安装探测：依赖链通了，skia 本体卡在网络**

`vcpkg install skia:x64-windows-static-md` 的推进情况：

| 环节 | 结果 |
| :--- | :--- |
| 依赖 tarball（abseil / bzip2 / zlib / libpng / freetype / harfbuzz / libwebp / icu / libjpeg-turbo / egl-registry / opengl-registry 等） | 18 个下载件预置进 `assetcache\<sha512-hex>`，全部命中；前 7 个包构建成功 |
| `vcpkg-tool-gn`（从 `chrome-infra-packages.appspot.com` 拉 gn） | 用 overlay port 指向本机 `E:\develop\skia\bin\gn.exe`，安装成功 |
| `skia` 本体 `get_externals` | **失败**：`android.googlesource.com/platform/external/piex.git` fetch 报 error code 128 |

skia port 的 `get_externals` 需要 4 个非 GitHub 仓库（`piex`、`jinja2`、`markupsafe`、
`partition_alloc`），全部位于 `googlesource`。本机连通性实测：
`chrome-infra-packages.appspot.com` / `storage.googleapis.com` /
`android.googlesource.com` 均返回 HTTP 000（不可达），本机
`skia\third_party\externals` 也是空的，无本地副本可顶替。

因此 **链接级与运行级探测在当前网络下无法完成**：m148 的 `skia.lib` 构建不出来。
`installed\x64-windows-static-md\lib\skia.lib` 里那份 21.7 MB 是早前遗留的旧产物，
不代表本次安装结果。

```powershell
# 复现命令（网络可达时直接可用）
$env:VCPKG_FORCE_SYSTEM_BINARIES = '1'
E:\develop\vcpkg\vcpkg.exe install skia:x64-windows-static-md `
  --x-asset-sources="clear;x-azurl,file://E:/develop/vcpkg/assetcache,,readwrite" `
  --overlay-ports=E:/develop/temp/overlay `
  --clean-after-build
```

**结论**

1. **接口层面兼容**：m148 头能把 duilib 的全部 Skia 渲染代码编译通过，零错误、
   零头文件缺失，判据（“少于 10 处且都是 API 重命名”）被 0 处命中超额满足。
2. **链接层面未验证**：受 `googlesource` 不可达限制，无法产出 m148 的 `skia.lib`；
   需在能访问 googlesource 的环境补做“链接 + 运行 4 条渲染路径”的验证。
3. **方案 C 的边界进一步收窄**：私有头由 vcpkg 的 `include/skia/src/**.h` 提供，
   duilib 只需 vendored `tools/window` 6 个文件 + `SkWGL` 2 个文件，
   外加 `DisplayParams.h` 与 SDL 路径各一行 include 路径的适配。
4. **路线决策（2026-12-27）：不采用 vcpkg 官方 skia port**。原因此前已实测：其一接口虽兼容，
   但本机无法完成构建（4 个 `googlesource` externals 不可达），而 `skia.lib` 出不来就无法
   做链接与运行验证；其二是版本线对不上——官方 port 固定在 m148，本仓库跟踪 m142，
   长期绑定上游 port 的版本节奏会持续引入这类差异。因此 `nim-duilib` port 继续走
   `skia-path.txt` 旁路复用本地 Skia 产物，自备 Skia 是既定设计而非临时权宜。
   m148 相关的探测结论仅作技术档案保留，除非启用该路线，否则不再跟进。


## 八、版本维护约定

- `vcpkg.json` 的 `version-string` 与 `packaging/conan/conanfile.py` 的 `version`
  都必须等于 `duilib/duilib_version.h` 推导出的版本号（当前 `1.0.2026.1230`）；
- vcpkg portfile 的 `REF` 使用 `v${VERSION}`，与 GitHub Release 的 tag 一致；
  发新 tag 时必须同步更新 portfile 的 `SHA512` 与 `versions/`（`build/vcpkg_versions.py --update`）；
- Skia 版本以 `cmake/third_party_versions.json` 的 `skia.default` 为准：
  portfile 里的 `_duilib_skia_commit` 与补丁归档的 sha256 都从该清单取值/复核，禁止另写一份。

## 九、待处理事项汇总（2026-12-28）

> 本节只列尚未完成项；已完成项见第三节差距表的状态汇总。
>
> **发版节奏（2026-12-28）**：暂不发布新 tag——仍有未完成工作（`Build-Deps-Hardening-Plan.md`
> 的 S2）与测试缺口（非 Windows triplet、Release 全量回归）。下表第 1、2 项从“阻塞”
> 改为“后续”：发版后按第八节约定同步 `SHA512`、`version-string` 与 `versions/`，再提 PR。

| # | 事项 | 状态 | 前置 / 说明 |
| :--- | :--- | :--- | :--- |
| 1 | 发一个含 `install()` 的新 tag | **后续（发版节奏未定）** | 发版后按第八节约定同步 `SHA512`、`version-string` 与 `versions/` |
| 2 | 向 microsoft/vcpkg 提 PR | **后续** | 依赖第 1 项；需 fork 与推送权限 |
| 3 | 非 Windows triplet（Linux/macOS/FreeBSD）实测 | Linux 与 macOS x64 已完成、arm64 真机待补、FreeBSD 待跟进 | port 已放开为 `supports: windows \| linux \| osx`（x64/x86/arm64 Windows 均已实测）；`x64-linux`（openEuler + gcc 12.3.1）与 `x64-osx`（Intel + 虚拟机）均于 2026-12-29 实测通过；macOS arm64 交叉编译通过，真机运行待补充 |
| 4 | `x86` / `arm64` Windows triplet | **已完成**（2026-12-28） | `x86-windows-static-rel` 安装 + 消费端运行 exit 0；`arm64-windows-static-rel` 安装 + 消费端编译链接（arm64 无真机，未运行）；`vcpkg.json` 的 `supports` 放开为 `windows`，`port-version` 升到 3 |
| 5 | CEF 纳入 | **不做（有意限制）** | 需整包二进制发行版（约 300 MB），只建议随 SDK 发布包提供 |
| 6 | Conan 侧改走 `DUILIB_INSTALL` + `cmake.install()` | **已完成**（2026-12-28） | 用单配置生成器 Ninja 绕开 D-1（与 `CMakePresets.json` 默认生成器一致），`package()` 只保留许可证复制；本地 `conan create` + `test_package` 已验证 |
| 7 | 二进制缓存命中时的包体积与还原耗时 | **已完成**（2026-12-28） | 见 `Vcpkg-Integration-Gaps.md` 第 6.1 节：x86 528 MB / zip 115.7 MB / 还原 9.9 s（源构建 13 min）；arm64 568 MB / 120.2 MB / 9.1 s（14 min） |
| 8 | vcpkg / Conan 的 recipe 差异复核（新增 feature 时） | **已加守护**（2026-12-28） | `test_pack.py::ConanRecipeConsistencyTests` 比对 recipe 的静态库清单、`skia` 链接顺序、是否走 `DUILIB_INSTALL` + `cmake.install()`、`DUILIB_*` 宏键名；新增依赖时测试会直接失败 |
| 9 | vcpkg 完整 registry 校验与 git registry 消费 | **已完成**（2026-12-31） | 完整 registry 布局执行 `vcpkg x-ci-verify-versions` 通过；本地 git registry（非 overlay）manifest 安装 + 消费端 CMake 编译运行通过（exit 0），详见第五节 |
