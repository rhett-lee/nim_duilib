# build 目录说明

本目录保存统一构建入口、出包/发布工具、单元测试与 Visual Studio 解决方案。
完整的命令、参数、依赖与排障说明见 [docs/build-reference.md](docs/build-reference.md)。

## 我想… → 看这里

| 我想… | 看这里 |
| :--- | :--- |
| 构建项目 | `python3 build/build.py build`；全部参数见 [docs/build-reference.md](docs/build-reference.md) |
| 打包与发布 | `python3 build/pack.py`、`python3 build/release.py check`；下游接入见 [docs/Release.md](../docs/Release.md) |
| 查平台依赖 | Linux 见 [docs/linux-dependencies.md](docs/linux-dependencies.md)；macOS App Bundle 见 [docs/macos-app-bundle.md](docs/macos-app-bundle.md) |
| 核对编译产物 | SDL3 / Skia / 本项目 lib 的预期目录见 [docs/artifact-layout.md](docs/artifact-layout.md) |
| 查全部参数 | `python3 build/build.py --help`，或 [docs/build-reference.md](docs/build-reference.md) |
| 看测试报告与测试计划 | [testing/docs/test-matrix.md](testing/docs/test-matrix.md)、[testing/docs/sdk-package-test.md](testing/docs/sdk-package-test.md)、[testing/docs/arm64-test-plan.md](testing/docs/arm64-test-plan.md) |
| 提交前自测 | `python3 build/build.py test`（用例在 [testing/](testing/)） |

## 不需要阅读的文件

| 路径 | 作用（了解即可） |
| :--- | :--- |
| `testing/` | 单元测试与自动化脚本（`test_*.py`、`autotest.py`、`sdk_package_test.py`），由 `build.py test` 或 `testing/autotest.py` 调用；内部回归测试文档在 `testing/docs/` |
| `testing/tests/` | CMake 规则测试夹具 `skia_variants_check.cmake`，仅由 `testing/test_cmake_scripts.py` 以 `cmake -P` 执行 |
| `*.sln` | Visual Studio 解决方案，供 IDE 打开；命令行构建请用 `build.py` |
| `sdk_test/` | SDK 消费者用例工程，只被 `testing/sdk_package_test.py` 使用 |
| `skia_patch/` | Skia 补丁归档与清单，由 `build.py deps` 自动校验并使用 |
| `i18n.py` | 构建脚本共用的语言解析与文案目录，业务代码无需直接调用 |

## 目录文件概览

```text
build/
├── build.py                  # 唯一命令行入口（deps / build / test / pack / doctor / clean）
├── pack.py / release.py      # SDK 出包与发布编排
├── i18n.py                   # 构建脚本共用的语言解析与文案目录
├── README.md / README.en.md  # 本文件（导航）
├── docs/                     # 说明文档，中英成对
│   ├── build-reference.md / build-reference.en.md
│   ├── linux-dependencies.md / linux-dependencies.en.md
│   ├── macos-app-bundle.md / macos-app-bundle.en.md
│   ├── artifact-layout.md / artifact-layout.en.md
├── testing/                  # 单元测试、自动化与 SDK 包测试
│   ├── docs/                 # 内部回归测试文档（中文，不随用户文档发布）
│   │   ├── test-matrix.md
│   │   ├── sdk-package-test.md
│   │   └── arm64-test-plan.md
│   ├── test_*.py             # 单元测试（由 build.py test 发现）
│   ├── autotest.py           # 本地打包自动化
│   ├── sdk_package_test.py   # SDK 包结构与产物测试
│   └── tests/                # CMake 规则夹具 skia_variants_check.cmake
├── sdk_test/                 # SDK 消费者用例工程
├── skia_patch/               # Skia 补丁归档
└── *.sln                     # 4 个 Visual Studio 解决方案（路径未变）
```

各条目说明：

| 文件 | 说明 |
| :--- | :--- |
| `build.py` | **唯一命令行入口**：生成依赖、编译、测试、出包、清理 |
| `i18n.py` | 构建入口共用的语言解析与消息目录（唯一维护点 `cmake/i18n/messages.json`，判定顺序与 `cmake/duilib_i18n.cmake` 一致） |
| `pack.py` | 生成 SDK 包（只收集已构建产物，不参与编译） |
| `release.py` | 发布流程编排：预检、打包、校验（不做 commit/tag/push） |
| `docs/` | 面向用户的构建参考：编译参考、Linux 依赖、macOS App Bundle、编译产物目录 |
| `testing/docs/` | 库内部回归测试文档：测试矩阵、SDK 包测试、arm64 测试计划（不随用户文档发布） |
| `testing/` | 单元测试、自动化与 SDK 包测试脚本，以及 CMake 夹具 `testing/tests/` |
| `sdk_test/` | SDK 消费者用例工程（仅依赖解包后的 SDK） |
| `duilib.sln` / `duilib_no_cef.sln` | Visual Studio 解决方案（只含库） |
| `examples.sln` / `examples_no_cef.sln` | Visual Studio 解决方案（库 + 示例） |
| `README.md` / `README.en.md` | 本文件 |

旧的分平台构建脚本已于 2026-10-29 删除（四个平台均验证过新入口），统一使用
`python3 build/build.py`。

## 前置依赖

- CMake 3.24+、Python 3.8+（必需；命令统一使用 `python3`）、Git 2.44+、Ninja。
- Windows：Visual Studio 2022+（C++ 工作负载），或 MSYS2 / MinGW-w64。
- Windows + MSVC 默认启用 CEF：需要 **Windows 11 SDK 10.0.26100.0 或更新版本**（只装
  Windows 10 SDK 会导致 CEF 相关模块编译失败，不用 CEF 时加 `--no-cef`）；Skia 使用 clang，
  由 VS 自带的 LLVM 提供，或安装 LLVM 21.x 到 `C:\LLVM`（也可用 `LLVM_ROOT` 指定）。
- Windows 上必须能在命令行访问 `python3`：没有该命令时复制 `python.exe` 为 `python3.exe`，
  并关闭“设置 → 应用 → 高级应用设置 → 应用执行别名”中的 python 别名。仓库目录、
  `--deps-root`、`--build-dir` 与 LLVM 安装路径都不要包含空格。
- Linux/macOS/FreeBSD：gcc 10+/clang 12+，以及字体、GL、X11 等开发包；这些系统
  通常只提供 `python3`。
- 首次构建前执行 `python3 build/build.py deps` 准备 Skia/SDL3/CEF。Skia 构建脚本
  固定调用 `python3`，必须确保它在 PATH 中。
- 下文命令统一写作 `python3 build/build.py`，Windows 与 Unix 使用同一形式；Windows
  上没有 `python3` 命令时的替代写法见根 README 的「为什么统一使用
  `python3 build/build.py`」。

### 编译器与 CMake 版本要求

| 用途 | 最低版本 | 说明 |
| :--- | :--- | :--- |
| 主工程（Linux/macOS/FreeBSD） | gcc 10+ 或 clang 12+ | 配置阶段由 preflight 校验 |
| 编译 Skia（Linux/macOS/FreeBSD） | clang 12+ 或 gcc 11+ | Skia 的 `ml3`/`ml4` 目标固定使用 `-march=x86-64-v3` / `x86-64-v4`，只有 clang 12+ / gcc 11+ 认识这组取值；工具链优先用 clang，clang 低于 12 时回退 gcc，两者都过旧时配置阶段直接报错 |
| CMake | 3.24+（CMakePresets 为 version 6，需 3.25+） | 根工程由 `build.py` 通过 `cmake --preset` 配置 |

国产系统注意（中科方德 / 统信 UOS）：这两个系统**自带的编译器都不满足 Skia 的编译要求**（中科方德自带 clang 11.0.1、gcc 10.2.1；统信 UOS 自带 gcc 低于 11），必须由用户自行安装 **clang 12+（推荐）或 gcc 11+**。另外**这两个系统自带的 CMake 版本也低于 3.24**（中科方德为 3.18.4，统信 UOS 同样不满足 3.24+），**必须手工安装新版 CMake（建议 3.25 或更新版本），否则配置阶段会直接报 `CMake 3.24 or higher is required`，无法编译通过**。安装后请把新编译器和 CMake 的 `bin` 目录放到 `PATH` 最前面，`build.py doctor` 会显示实际使用的 CMake 版本与 Skia 工具链。

各平台系统包清单与版本要求见 [docs/build-reference.md](docs/build-reference.md) 第 1、8 节。

## Visual Studio 解决方案

解决方案不会自动准备依赖，打开前先运行：

```bash
python3 build/build.py deps
```

- `duilib.sln` / `examples.sln`：启用 CEF。
- `duilib_no_cef.sln` / `examples_no_cef.sln`：不编译 CEF，可缩短编译时间。
- 启用 SDL 时（`msvc/PropertySheets/SDLSettings.props` 中 `SDLEnabled=1`），
  对应配置的 SDL3 必须先安装：静态模式执行
  `python3 build/build.py deps --sdl --config Release`（Debug 换成 `Debug`）；
  DLL 模式执行 `deps --sdl --dll --config <配置>`，并确保 `duilib_dll.flag`
  存在（`build.py build --dll` 会生成）。安装缺失时，构建会在编译前报出期望
  的变体路径与准备命令，而不是 `C1083`/`LNK1104`。
- 解决方案的中间目录仍是 `build/build_temp` 与 `build/.vs`，与新入口的
  `out/<arch>/<Config>` 互不影响。
- 所有解决方案与工程均包含 `Debug|ARM64` / `Release|ARM64`，可在 VS 的配置管理器
  选择 `ARM64`，或命令行构建：

  ```bat
  msbuild build\duilib.sln /p:Configuration=Release /p:Platform=ARM64 /m
  msbuild build\examples.sln /p:Configuration=Release /p:Platform=ARM64 /m:2
  ```

  库输出到 `lib/arm64/<Configuration>`（与 CMake 侧同一目录）。需要 arm64 版
  Skia / CEF / WebView2 / libjpeg-turbo；SDL3 与 libpag 无 arm64 预编译库，
  ARM64 下自动关闭（libpag 的 ARM64 支持未测、不跟进）。示例解决方案建议 `/m:2`，
  避免 LTCG 链接时 C1060。
  4 个解决方案的 `Release|ARM64` / `Debug|ARM64` 均已实测编译（CEF 版各 23 个示例，
  `_no_cef` 版各 19 个示例），产物为 PE `AA64`。

## DLL 模式（Windows MSVC）

```bash
# duilib 编为 bin/duilib*.dll；自动准备 Skia .md/.mdd（SDL 默认关闭，需要时加 --sdl）
python3 build/build.py build --dll --config Release

# Debug DLL（bin/duilib_d.dll，Skia 用 .mdd）
python3 build/build.py build --dll --config Debug

# 只有库，不编示例
python3 build/build.py build --dll --target duilib
```

`--dll` 隐式开启 `--md`，并同步 `msvc/PropertySheets/duilib_dll.flag`；不加
`--dll` 的构建会删除该 flag 并回到静态模式。切换模式时构建目录会自动清理，
CEF wrapper 与所有目标按新的 CRT 重新编译，无需手工删除 `build_temp/`。
SDL 在 Windows 上默认关闭，DLL 模式也不会自动开启（Windows 下 SDL 的体验明显
不如原生实现）；关闭时 `deps` 不下载 SDL 源码、也不构建 SDL3，需要时显式加
`--sdl`。
DLL 模式包的 `pack.py` 会自动收集 `bin/duilib*.dll`，包名追加 `-dll`；
duilib DLL 实际引用 `turbojpeg.dll`（MSBuild 构建）时才随包该 DLL，且在 SDL
支持下打包必须带 `--with-sdl`。

## 构建产物与清理

| 路径 | 内容 | 是否可清理 |
| :--- | :--- | :--- |
| `out/<arch>/<Config>/` | 新入口的 CMake 构建树 | 可随时删除 |
| `lib/<arch>/<Config>/` | 编译出的库 | 重新编译生成 |
| `bin/` | 示例程序、`resources/`、CEF 运行时 | 运行必需 |
| `build/build_temp/` | VS 解决方案的中间目录 | 可清理 |
| `build/.vs/` | Visual Studio 缓存 | 可清理 |
| `cef_cache/`、`webview2_cache/` | CEF / WebView2 运行时网络缓存 | 可清理 |

```bash
python3 build/build.py clean          # 删除整个 out/
python3 build/build.py clean --deps   # 同时清理依赖构建产物
```

## 发布打包

SDK 只由 `pack.py` 生成，根 CMake 工程不提供 `install()` 目标。正式发布用
`release.py` 编排：它调用 `pack.py` 并做版本与产物校验，但不执行 commit/tag/push。

```bash
# 只打 SDK（默认 Release）
python3 build/pack.py

# Debug SDK（包名带 -debug）
python3 build/pack.py --config Debug

# SDK + 示例程序
python3 build/pack.py --with-examples

# 只看会收集哪些文件，不实际打包
python3 build/pack.py --list

# 指定 MSVC 运行库（默认 auto：DLL 模式 MD，否则 MT）
python3 build/pack.py --msvc-runtime md

# 仅排查：关键产物缺失时仍继续出包（发布流程不要使用）
python3 build/pack.py --allow-missing

# 发布：预检、打包、校验
python3 build/release.py check
python3 build/release.py package --config Release --arch x64 --dry-run
python3 build/release.py finalize
python3 build/release.py clean --list
```

也可以统一走新入口：

```bash
python3 build/build.py pack --with-cef
python3 build/build.py pack --config Debug --out-dir dist
```

包名为 `nim_duilib-<版本>-<系统>-<架构>[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug]`，
内含 `include/duilib/`、`lib/`（平面结构，配置与架构由包名区分）、`bin/`（运行期
DLL 与 `bin/resources/`）、`msvc/`（Windows MSVC 接入层）、`lib/cmake/nim_duilib/`、
`LICENSES/`、`docs/`、`THIRD-PARTY-NOTICES*.md`、`VERSION`、`MANIFEST.txt` 与
`SHA256SUMS`。分发时必须保留 `LICENSES/` 与中英文两份 `THIRD-PARTY-NOTICES`
（`.md` / `.en.md`）。

### 打包自动化（本地）

`testing/autotest.py` 把「环境检测 →（可选）构建 → 打包 → 校验 → 结构断言 →（可选）冒烟」
串成可重复执行的任务，**不接入 CI**，默认不写仓库的 `bin/`、`lib/`、`dist/`，
输出与日志放在系统临时目录下的 `nim_duilib_autotest/<时间戳>/`（可用 `--out-dir` 覆盖）。

```bash
python3 build/testing/autotest.py --preset unit                    # 单元测试
python3 build/testing/autotest.py --preset pack-msvc-x64-release   # 用现有产物出包并体检
python3 build/testing/autotest.py --preset arm64-synthetic         # 无 arm64 真机时验证包结构
python3 build/testing/autotest.py --preset all-ready               # 全部前置条件满足的预设
python3 build/testing/autotest.py --preset pack-msvc-x64-release --build  # 先构建再打包
python3 build/testing/autotest.py --preset arm64-synthetic --dry-run      # 只打印命令
python3 build/testing/autotest.py --preset pack-msvc-x64-release --with-examples --smoke  # 解包后启动 basic.exe
```

退出码：0 有预设通过且无失败；1 存在失败；2 全部跳过。`--list-presets` 可查看
预设与前置条件；报告写入 `report.json`，完整输出写入 `autotest.log`。
`--build` 的超时由 `--build-timeout` 控制（默认 3600 秒），`--with-sdl` /
`--with-examples` 原样传给 `pack.py`；`--smoke` 需要包内带示例，只对 Release 预设执行
（解包后启动 `bin/basic.exe` 观察 8 秒，示例架构与主机不一致时跳过）。

`build.py`、`pack.py`、`release.py`、`testing/autotest.py`、`testing/sdk_package_test.py`
都支持 `--lang auto|zh_CN|en`（默认跟随系统，也读取 `DUILIB_LANG`；重复给出时以最后一个为准），
控制台提示与 `--help` 文案随之切换，`testing/autotest.py` 还会把语言传给它启动的
`build.py` / `pack.py`，避免日志里中英文混排。

`arm64` 支持范围：接入文件与包结构已就绪，libjpeg-turbo 提供 arm64 预编译库，
Windows / Linux / macOS 的 arm64 都能按对应归档随包 CEF（Windows 156 与 109 均有
`windowsarm64` 预编译包，出包时从 `lib/arm64` 取导入库、从 `bin/libcef_win[_109]/arm64`
取运行时）。**本轮只验证 Windows**（macOS / Linux / FreeBSD 无真机，不安排测试；
Windows on ARM 真机启动验证无设备，未测、不跟进）。Windows arm64 已完成 Release/Debug
构建、DLL 模式，以及四个包的出包/包测试（Release 无 CEF、Release CEF、Release CEF 109、
Debug CEF；产物均为 PE `0xAA64`）。2026-12-03 已在默认 CEF 156 下复跑 Release/Debug、
CEF109 与无 CEF 出包（含 DLL 包），`--verify` 与 SDK 包测试均通过；步骤与结果见
[arm64 测试计划](testing/docs/arm64-test-plan.md)。

### 下游接入

包内自带下游接入层，不需要手动拼 include 路径、库列表和宏：

- `msvc/`（仅 Windows + MSVC）：`nim_duilib.props`、`nim_duilib.targets`、
  `nim_duilib.sdk.props` 与 `manifest/`。下游 `.vcxproj` 末尾导入一次
  `nim_duilib.targets` 即可完成编译、链接、manifest 与运行期 DLL 复制。
- `lib/cmake/nim_duilib/`（全平台）：`find_package(nim_duilib CONFIG REQUIRED)`
  得到 `nim_duilib::duilib`，并提供
  `nim_duilib_copy_runtime(<target> [RESOURCES] [FRAMEWORKS])`
  （`FRAMEWORKS` 仅 macOS App Bundle；bundle 目标上的 `RESOURCES` 复制到
  `Contents/Resources/duilib/resources/`）。可运行的 bundle 接入示例见
  `sdk_test/bundle_main.cpp` 与 `sdk_test/CMakeLists.txt`。
- 两套机制都会校验架构/配置/工具链；包是单架构、单配置的，Debug 与 Release
  必须各用各的包。MSVC 运行库默认按包元数据强制对齐（可关闭）。

最小接入示例与属性说明见 [docs/Release.md](../docs/Release.md#下游接入机制)。
几个容易踩的点：

- 包内头文件必须保持 `include/duilib/xxx.h` 层级，下游写法是
  `#include "duilib/duilib.h"`；压平会导致下游全部编译失败。
- 图片解码实现头文件、内部实现头文件不打包；`third_party` 头文件只转发 WebView2，
  `zlib` / `libpng` / `giflib` / `libjpeg-turbo` 的头文件不再转发（静态库仍随包）。
- `Core/DragWindowFilter_SDL.h` 非 Windows 必带；Windows 仅在 `--with-sdl` 时打包。
- Windows 包在 `bin/WebView2Loader.dll` 自带动态 loader；
  `duilib` / `duilib-cximage` / `duilib-png` / `duilib-webp` / `duilib-zlib`
  任一缺失时打包直接失败。
- MinGW 库为 `libduilib*.a`（静态）或 `libduilib*.dll.a`（导入库）；打包脚本按
  库目录内容自动判断工具链（MSVC/MinGW），清单中的链接写法为 `-lxxx`。
- DLL 模式（`bin/` 中存在 `duilib*.dll`，来自 `build.py --dll` 或
  `duilib_dll.flag`）下 `bin/duilib*.dll` 随包，`lib/` 中为导入库；包名自动追加
  `-dll`。DLL 模式使用 `/MD`，Skia 必须同 CRT。duilib DLL 以 SDL 编译时打包
  必须加 `--with-sdl`（`pack.py` 从 DLL 导出表检测，缺失时直接报错）；JPEG 只在
  该 DLL 实际引用 `turbojpeg.dll` 时收集（MSBuild 产物才有，CMake 当前未启用）。
- `--with-sdl` 时按实际产物收集 SDL3；Windows 默认不打包 SDL3。
- CEF 需要 `--with-cef`：Windows 运行时按 `bin/libcef_win[/_109]/<架构>/` 随包，
  Linux 按扁平 `bin/libcef_linux/` 随包；`--cef-version 109` 仅 Windows。
- 归档权限与符号链接：tar 保留源权限；zip 用 `S_IFLNK` 保存符号链接，符号链接
  不计入 `SHA256SUMS`。
- 可复现构建：`SOURCE_DATE_EPOCH` 统一条目时间、gzip 头与 MANIFEST 时间。

完整说明见 [docs/Release.md](../docs/Release.md)。

## 排障索引

| 现象 | 处理 |
| :--- | :--- |
| `Visual Studio not found` | 安装 VS 2022+ 与 C++ 工作负载，或用 `--vs-version` |
| `Skia not found` | 先运行 `python3 build/build.py deps` |
| `gn/ninja not found` | Windows 使用 VS 自带目录，或先 `python3 build/build.py deps` 从补丁归档解压自带的 `bin/gn.exe` / `bin/ninja.exe`；其他平台安装 `ninja`、`gn`（详见 [docs/build-reference.md](docs/build-reference.md) 第 10 节） |
| CEF 示例无法运行 | 确认 `bin/libcef_win/<arch>` 或 `bin/libcef_linux` 含运行时 |
| Linux 文本不显示 | 安装 fontconfig 与中文字体，确认 `bin/resources/fonts` |
| 构建目录异常 | `python3 build/build.py clean` 后重试 |

## 维护注意事项

### 添加新的示例程序

1. 在 `examples/<名称>/` 下创建 `CMakeLists.txt` 与源码；
2. 在 `cmake/duilib_root_options.cmake` 的示例列表中登记名称；
3. 需要 CEF 的示例与 CEF 默认开关保持一致。

### Skia/SDL3 变体与运行库

Skia 变体目录由架构、工具链与运行库共同决定（如 `llvm.x64.release`、
`llvm.x64.debug`、`mingw64-gcc.x64.release`）。切换 `--md` 或工具链时 `deps`
会生成对应变体，`pack.py` 按目录内容自动识别。MinGW 的 Skia 只有 release
变体，Debug 与 Release 共用 `<前缀><gcc|llvm>.<arch>.release`。

SDL3 在 Windows 下按“架构 × 配置 × 运行库”安装到 `<deps-root>/SDL3/<变体>`
（`msvc.<arch>.<debug|release>[.mdd|.md]`；MinGW 复用 Skia 的 release 变体名），
规则统一在 `cmake/duilib_sdl_variants.cmake`；变体缺失时回退单前缀并告警。

### 支持的编译器版本

MSVC 19.30+（VS 2022）、gcc 10+、clang 12+；MSVC 2017/2019 仅在
`develop-cpp17` 分支支持，且 VS 2017 不支持 CEF。
编译 Skia 另需 clang 12+ 或 gcc 11+（见上表）。
