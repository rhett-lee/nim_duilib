简体中文 | [English](Release.en.md)

# 发布与打包

本文档是发布与打包的**参考手册**：说明打包规则、产物结构与校验判据、平台差异，
以及版本号与签名的约定；分步操作不在本文档，见下方的“发布资料一览”。

## 发布资料一览

发版相关资料按“规则 / 操作 / 网页”分工，彼此只做小节引用，不重复描述同一操作：

| 资料 | 定位 | 内容 |
| :--- | :--- | :--- |
| 本文档（发布与打包） | 参考手册 | 规则、判据、产物结构、平台差异；不写分步操作 |
| [发布 checklist](Release-Checklist.md) | 唯一的操作主线 | 第 1–11 节，从准备到归档的可执行清单 |
| [GitHub Release 操作指导](Release-Publishing.md) | 网页侧操作 | Release 的组成、资产与说明规范、网页点击顺序、发布后事项 |
| [SDK 使用说明](Release-Deployment.md) | 下游使用 | 随发布包给使用者的接入说明 |

编译与产物目录的细节见 [编译参考手册](../build/docs/build-reference.md) 与
[产物目录结构](../build/docs/artifact-layout.md)。

开发过程记录（可选阅读，不影响发版操作）：docs/misc/ 下的 Release-* 与 vcpkg 相关文档。

## 为什么不用 CPack

本仓库的 SDK 不是普通的安装布局：除了库与头文件，还要带下游接入层
（`msvc/*.props/.targets`、`lib/cmake/nim_duilib/`）、运行期 DLL、`bin/resources`、
`LICENSES/` 与中英文两份 `THIRD-PARTY-NOTICES`，并按单架构、单配置命名。这些内容由
`build/pack.py` 统一收集与校验，比维护一套 CPack 规则更可控，也便于对产物做五段校验。

根工程另有一套标准 `install()` 规则（`DUILIB_INSTALL=ON`），供包管理器（vcpkg / Conan）
与 `cmake --install` 使用，布局与 SDK 包相容但不含文档、许可证与 `msvc/` 接入文件；
两者关系见 [SDK 使用说明](Release-Deployment.md)（“安装树来源”一节），
安装规则本身由 `cmake/duilib_install.cmake` 维护。

构建统一走 `python3 build/build.py`（旧的 `msvc_build.bat`、`linux_build.sh` 等已废弃），
Windows 与 Unix 使用同一形式；Windows 上没有 `python3` 命令时，见根 README 的
「为什么统一使用 `python3 build/build.py`」。
`pack.py` 只读取 `--config` 选中的一个库目录，不再合并候选目录或按优先级猜测。

| 平台 | 库目录 |
| :--- | :--- |
| Windows | `lib/<x64\|x86\|arm64>/<Release\|Debug>/` |
| Linux / macOS / FreeBSD | `lib/<Release\|Debug>/` |

配置只由目录表达，库名不再带 `_d`。约定**同一个 `<arch>|<Config>` 一次只由
一套体系完整构建**，后构建者覆盖前者（含 `.pdb`）。

## 构建与打包

打包脚本（`build/pack.py` 与 `build/release.py package`）只收集已构建好的文件，
**不触发编译**：目标配置的库不存在或主库缺失时直接以退出码 1 失败，不会产出
半成品包。每次打包前必须先完成对应平台与配置的编译，完整顺序见
[发布 checklist](Release-Checklist.md) 第 5–6 节。

参数分“配置 / 架构 / 特性”三类：`--config` 选 Release 或 Debug（只由库目录表达，
库名不再带 `_d`），架构决定 Windows 的库目录与所有平台的包名，`--with-sdl`、
`--with-cef`、`--with-examples` 等特性开关只影响包内容与包名后缀；逐个参数的含义
见“命令行参数”。

直接运行 `pack.py` 时产物输出到 `dist/`；通过 `build/release.py package`
执行时固定输出到 `dist/<版本>/`。单独用 `pack.py` 出包不会做发布预检与产物校验，
发布时必须走 `release.py`。

**DLL 模式**支持两个入口，二者共用 `bin/`、`lib/`：

- **CMake / build.py**：`python3 build/build.py build --dll`。`--dll` 隐式开启
  `--md`，自动准备并构建所需 Skia（`.md`/`.mdd`），随后配置 `DUILIB_DLL=ON`
  （`add_library(... SHARED)`）。Windows 上 SDL 默认关闭，DLL 模式也不自动
  开启；关闭时 `deps` 不下载 SDL 源码、不构建 SDL3，需要时显式 `--sdl`。
  `build.py` 会同步 `msvc/PropertySheets/duilib_dll.flag`，避免两个入口模式不一致。
- **VS/MSBuild**：在 `msvc/PropertySheets/` 下新建文件 `duilib_dll.flag`
  后重新构建。

两种入口都会产出 `bin/duilib*.dll`（x86 为 `duilib32*.dll`，Debug 带 `_d`）与
`lib/<arch>/<Config>/duilib.lib` 导入库，其余库仍为静态库；删除 flag（或改用
不加 `--dll` 的 `build.py`）即回到静态模式。

DLL 模式的 duilib 使用 `/MD`，因此：

- Skia 使用 `skia/out/llvm.<arch>.release.md`（Debug 为
  `llvm.<arch>.debug.mdd`）；`build.py --dll` 会自动准备，直接使用 VS 工程时
  `SkiaSettings.props` 自动切换；
- libjpeg-turbo 改用动态 `turbojpeg.lib` 导入库（静态的
  `turbojpeg-static.lib` 按 `/MT` 构建，混入 `/MD` 会触发 LNK4098），运行期
  需要 `bin/turbojpeg.dll`。VS 工程默认启用 libjpeg-turbo，构建后由
  `JpegTurboSettings.props` 把它复制到 `bin/`；`build.py` 的 CMake 构建当前
  不启用 libjpeg-turbo，因此不产生该依赖。`pack.py` 只在 duilib DLL 实际
  引用了 `turbojpeg.dll` 时收集它，DLL 包不再随包 `turbojpeg-static.lib`；
- **切换模式会自动重编**：MSVC 的 `/MT` 与 `/MD` 目标文件、CEF wrapper
  静态库互不兼容。`CommonSettings.props` 会在每个工程的 `IntDir` 记录 CRT
  模式，模式变化时删除旧 `.obj/.pch`；`build.py` 也在构建目录记录模式，切换时
  清理构建树。因此不再需要手工删除 `build_temp/` 或单独重编
  `libcef_dll_wrapper`。

DLL 模式下 `pack.py` 会自动随包收集运行期 DLL（`duilib*.dll`、
`turbojpeg.dll`）、选用同一 Skia 变体，包名追加 `-dll`。
DLL 模式的下游程序依赖 MSVC 动态运行库（`msvcp140.dll`、`vcruntime140.dll` 等），
目标机器需安装与编译工具版本匹配的 Visual C++ 2015-2022 Redistributable；
静态模式（`/MT`）没有该依赖。系统自带运行库过旧时（例如 14.29 配 14.4x 编译器），
需随程序附带新版运行库，否则可能出现启动崩溃。

包名格式为
`nim_duilib-<版本>-<系统>-<架构>[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug]`，
同一版本的不同特性包可共存：

```
dist/<版本>/nim_duilib-<版本>-win-x64.zip
dist/<版本>/nim_duilib-<版本>-win-x64-debug.zip
dist/<版本>/nim_duilib-<版本>-win-x64-dll.zip
dist/<版本>/nim_duilib-<版本>-win-x64-mingw-gcc.zip
dist/<版本>/nim_duilib-<版本>-win-x64-mingw-llvm.zip
dist/<版本>/nim_duilib-<版本>-win-x64-cef109-examples-debug.zip
```

- `-mingw-gcc` / `-mingw-llvm`：库目录为 MinGW 产物时自动追加（也可用
  `--mingw-variant` 指定）；gcc 的静态库绑定 libstdc++，llvm-mingw 绑定 libc++，
  两者不可互换，Skia 目录也必须同源。MSYS2 的 MINGW64（msvcrt）与 UCRT64（ucrt）
  生成的包名同为 `-mingw-gcc`，但 C 运行库不同，两种包同样不可互换；
  两者不能同时归档到同一目录（同名覆盖），需要分目录保存；同一工具链下
  静态链接与 `DUILIB_MINGW_STATIC=OFF` 动态链接的包也同名，后打会覆盖前一个；
- `-sdl`：仅 Windows 显式 `--with-sdl` 时追加；Unix 默认带 SDL，不加后缀；
- `-cef` / `-cef109`：`--with-cef` 时按 `--cef-version` 追加；
- `-examples`：`--with-examples` 时追加；
- `-dll`：`bin/` 下存在与目标架构/配置匹配的 `duilib*.dll`（DLL 模式）时
  自动追加，与静态包区分；其它架构/配置遗留的 DLL 不会触发；
- `-debug`：始终在最后，兼容既有 Debug 包命名。

## 产物结构

```
nim_duilib-<版本>-<系统>-<架构>[-特性]/
  VERSION               版本号，来自 duilib/duilib_version.h
  MANIFEST.txt          包内容说明与注意事项
  SHA256SUMS            包内普通文件的 SHA256（MANIFEST.txt、VERSION 与符号链接除外），
                        校验方式见“校验发布包”
  LICENSE               主许可证
  include/duilib/       对外头文件（使用 SDL 时含 include/SDL3/）
  lib/                  静态库（duilib 5 个库 + Skia 全部库 + 第三方链接库）
  LICENSES/             第三方许可证
  THIRD-PARTY-NOTICES.md     第三方组件声明（中文）
  THIRD-PARTY-NOTICES.en.md  第三方组件声明（English）
  docs/                 使用文档（仅顶层；链接已按包内布局重写）
  msvc/                 下游接入：props/targets/manifest（x64/x86/arm64 均随包）
  lib/cmake/nim_duilib/ 下游接入：CMake find_package 配置
  bin/                  运行期 DLL；--with-examples 时还含示例程序
  bin/resources/        主题、语言、字体资源（与示例程序同级）
```

### SDK 使用契约

为保证下游能完成**编译、链接、运行**，`MANIFEST.txt` 固化以下内容：

1. **包含路径**：`include/`（`#include "duilib/duilib.h"`）。
   使用 CEF 时追加 `include/duilib/third_party/libcef/<libcef_win|libcef_win_109|libcef_linux>`。
2. **库路径**：`lib/`（平面结构）。
3. **链接列表**（MSVC 为 `xxx.lib`；MinGW 产物为 `.a` / `.dll.a`，写作 `-lxxx`）：
   - 基础：`duilib`、`duilib-cximage`、`duilib-webp`、`duilib-png`、`duilib-zlib`
   - Skia：`skia`、`svg`、`skshaper`、`skottie`、`sksg`、`jsonreader`
     （`bentleyottmann`、`expat`、`skcms`、`skresources` 随包，出现未解析符号时补链）
   - WebView2：MSVC 包同时随包 `WebView2LoaderStatic`、`WebView2Loader.dll.lib`
     与 `bin/WebView2Loader.dll`；MinGW 只随包 `WebView2Loader.dll.lib`（写作
     `-lWebView2Loader.dll`）与 `bin/WebView2Loader.dll`。loader 方式由编译
     duilib 的构建体系决定（与 duilib 本身是静态库还是 DLL 无关）：CMake
     （`build.py` 默认流程）与 MinGW 使用动态 loader，运行期需要把
     `bin/WebView2Loader.dll` 放到可执行文件同级；原生 VS 解决方案（静态库
     或 DLL 模式）使用静态 loader，运行期不需要该 DLL
   - JPEG（Windows MSVC）：静态包为 `turbojpeg-static`（`/MT`）；DLL 包中
     duilib.dll 已链接 `turbojpeg.lib` 导入库，只随包 `bin/turbojpeg.dll`，
     不再提供静态库；MinGW 包不包含该 MSVC 库
   - SDL（可选）：非 DLL 模式保持静态库——MSVC 为 `SDL3-static`，MinGW 为
     `libSDL3.a`；DLL 模式改用共享库——MSVC 为 `SDL3` 导入库 + `bin/SDL3.dll`
     （MinGW 不支持 DLL 模式）；Unix 为 `SDL3`
   - CEF（可选）：Windows 为 `libcef.lib` + `libcef_dll_wrapper[_109].lib`；
     Linux 为 `-Lbin/libcef_linux -lcef -lcef_dll_wrapper`（`libcef.so` 随包在
     `bin/libcef_linux/`，不重复放入 `lib/`）；macOS 不在 SDK 包内，手动配置
4. **平台系统库**：Windows 启用 SDL 时补 `Version/Winmm/Imm32/Setupapi`
   （MinGW 写作 `-lversion -lwinmm -limm32 -lsetupapi`）；
   Unix 的 `X11`/`freetype`/`fontconfig` 由系统提供，不随包。
5. **运行期**：`bin/resources/` 与可执行文件同级（位于包内 `bin/` 下）；
   CEF 运行时在 `--with-cef` 时随包（Windows 保持 `bin/libcef_win[_109]/<架构>/`，
   Linux 为 `bin/libcef_linux/`），macOS 由下游手动部署；否则需自行配置；
   WebView2 只提供 loader，依赖系统安装的 Microsoft Edge WebView2 Evergreen
   Runtime；
   duilib 以 DLL 模式构建时 `bin/duilib*.dll` 需与可执行文件同级；
   DLL 模式还需要 `bin/turbojpeg.dll`（JPEG 随包时）；
   Windows 上 DLL 模式的包需要配合 `bin/SDL3.dll`（SDL3 为共享库，静态模式
   使用静态库、不依赖该 DLL）；
   Unix 的 `libSDL3.so*` 需可被找到（`LD_LIBRARY_PATH` 等）；
   macOS 的 App Bundle 由 `duilib_cef_macos.cmake` 自动复制到
   `Contents/Frameworks/` 并设置相对 rpath（见“macOS：下游手动配置 CEF”）。
6. **配置一致性**：Debug 包只给 Debug 下游，Release 包只给 Release 下游，
   两套不可混用。MSVC 运行库随包固定：静态模式为 `/MT`（Debug 为 `/MTd`），
   DLL 模式为 `/MD`（Debug 为 `/MDd`），下游默认由接入层强制对齐。

### 下游接入机制

SDK 附带两套接入层，读取同一份包元数据（架构、配置、工具链、DLL 模式、
SDL/WebView2/JPEG/CEF、MSVC 运行库、运行期 DLL），无需手工抄写库列表。
包是单架构、单配置的：Debug 工程必须用 `-debug` 包，Release 工程用正式包。

#### Visual Studio（MSVC）

**最简接入**：在 `.vcxproj` 末尾（`Microsoft.Cpp.targets` 之前）导入一次：

```xml
<Import Project="<SDK 解压目录>\msvc\nim_duilib.targets" />
```

属性表会自动完成：

- include：`include`（CEF 时再追加 wrapper 源码根）；
- 宏：`DUILIB_SDL/CEF/WEBVIEW2/JPEG_TURBO/LIB_PAG`、`UNICODE`、DLL 模式 `DUILIB_DLL`；
- 语言与编码：`stdcpp20`、`/utf-8`；
- 链接：静态库全套或 DLL 导入库 + 系统库；
- MSVC 运行库：按包元数据强制对齐；
- manifest：按工程 Platform 嵌入 `msvc/manifest/duilib.x64.manifest`、
  `duilib.x86.manifest` 或 `duilib.arm64.manifest`（三份均随包，x64 机器上也能
  开发 x86/arm64 程序；Windows arm64 Release 包已完成构建与出包验证，运行验证
  仍需 Windows on ARM 设备）；
- 构建后：复制 `bin/*.dll` 到 `$(OutDir)`。

**SDK 路径不固定时**，先定义属性再导入（属性必须在 Import 之前）：

```xml
<PropertyGroup>
  <NimDuilibDir><SDK 解压目录>\</NimDuilibDir>
  <NimDuilibCopyResources>1</NimDuilibCopyResources>
</PropertyGroup>
<Import Project="$(NimDuilibDir)msvc\nim_duilib.targets" />
```

`NimDuilibDir` 末尾必须带反斜杠；也可以放在 `Directory.Build.props` 或同名环境变量中。

**项目文件关键片段**（顺序很重要）：

```xml
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <!-- 常规的 ProjectConfigurations / Globals 等配置 -->

  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.props" />

  <!-- 自己的源文件与工程设置 -->
  <ItemGroup>
    <ClCompile Include="main.cpp" />
  </ItemGroup>

  <!-- nim_duilib 接入：放在 Microsoft.Cpp.targets 之前 -->
  <PropertyGroup>
    <NimDuilibDir><SDK 解压目录>\</NimDuilibDir>
  </PropertyGroup>
  <Import Project="$(NimDuilibDir)msvc\nim_duilib.targets" />

  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.targets" />
</Project>
```

**只要编译/链接设置、不要构建后复制**时，改为导入 `nim_duilib.props`：

```xml
<Import Project="$(NimDuilibDir)msvc\nim_duilib.props" />
```

可用属性：

| 属性 | 默认 | 说明 |
| :--- | :--- | :--- |
| `NimDuilibDir` | `<SDK根>` | SDK 根目录，末尾带 `\` |
| `NimDuilibCopyRuntime` | `1` | 构建后复制 `bin/*.dll` |
| `NimDuilibCopyResources` | `0` | 构建后复制 `bin/resources/` 到输出目录 `resources/` |
| `NimDuilibForceRuntimeLibrary` | `1` | 对齐 MSVC 运行库；`0` 可退出 |
| `NimDuilibUseManifest` | `1` | 按工程 Platform 嵌入 `msvc/manifest/duilib.<arch>.manifest`；`0` 不嵌入 |
| `NimDuilibSkipValidation` | `0` | 跳过工具链/架构/配置/库存在性校验 |

属性表还会按包元数据自动补齐链接项。这些是**属性表内部赋值**，在 Import 之前设置同名的
`NimDuilibSystemLibs` / `NimDuilibLinkLibs` 会被覆盖（要额外链接的库请在自己工程里追加
`AdditionalDependencies`）：

- 系统库：`Comctl32`、`Imm32`、`Opengl32`、`User32`、`shlwapi`；SDL 包再加
  `Version`/`Winmm`/`Setupapi`/`Hid`/`Mincore`/`Dinput8`，WebView2 包再加 `WinInet`；
- 静态包：Skia 全套（`skia`/`svg`/`skshaper`/`skottie`/`sksg`/`jsonreader`，包内存在时
  再补 `bentleyottmann`/`expat`/`skcms`/`skresources`）、可选的 `SDL3-static`（静态包）/
  `turbojpeg-static` / `WebView2LoaderStatic` / `libcef` + `libcef_dll_wrapper[_109]`，
  以及 `duilib`/`duilib-cximage`/`duilib-png`/`duilib-webp`/`duilib-zlib`；
- DLL 包：只链导入库 `duilib.lib` + 系统库，其余依赖已在 `duilib.dll` 内；SDL3 为共享库时
  再补 `SDL3` 导入库，让应用代码可直接调用 SDL API（与 `duilib.dll` 共用同一份
  `SDL3.dll`）；
- 静态 + CEF 包自动加 `/DELAYLOAD:libcef.dll`；静态 Debug 包自动加
  `/NODEFAULTLIB:"libcmt.lib"`，避免第三方预编译库触发 LNK4098。

常见报错：

| 报错 | 原因 | 处理 |
| :--- | :--- | :--- |
| 找不到 `duilib\duilib.h` | `NimDuilibDir` 未指向包根目录，或末尾缺 `\` | 指向解压后的 `nim_duilib-...` 目录 |
| SDK 架构 / 配置不匹配 | 用了另一架构或另一配置的包 | 换对应包；Debug 用 `-debug` |
| 该 SDK 是 MinGW 产物 | MSVC 工程导入了 MinGW 包 | 换 MSVC 包 |
| LNK2038 / 运行库不匹配 | 工程自己覆盖了 `RuntimeLibrary` | 保留默认对齐，或 `NimDuilibForceRuntimeLibrary=0` 后自行保证一致 |

#### CMake（全平台）

**最简 CMakeLists.txt**：

```cmake
cmake_minimum_required(VERSION 3.25)
project(my_app LANGUAGES CXX)

# SDK 解压目录（包根，不是 lib/cmake 子目录）
list(APPEND CMAKE_PREFIX_PATH "<SDK 解压目录>")
find_package(nim_duilib CONFIG REQUIRED)

add_executable(my_app main.cpp)
target_link_libraries(my_app PRIVATE nim_duilib::duilib)

# 构建后把 bin/*.dll 复制到可执行文件同级
nim_duilib_copy_runtime(my_app)
```

**配置与构建**：

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug ^
      -DCMAKE_PREFIX_PATH=<SDK 解压目录>
cmake --build build
```

也可以直接指定配置文件所在目录：

```
cmake -S . -B build -Dnim_duilib_DIR=C:/SDK/nim_duilib-...-debug/lib/cmake/nim_duilib
```

**按需复制资源 / 指定输出目录**：

```cmake
# 同时复制 bin/resources/ 到输出目录的 resources/
# （会覆盖目标目录下已有的 resources/）
nim_duilib_copy_runtime(my_app RESOURCES)

# 多目标共享输出目录时，显式指定 DESTINATION
nim_duilib_copy_runtime(my_app DESTINATION "${CMAKE_BINARY_DIR}/bin")
nim_duilib_copy_runtime(my_tool RESOURCES DESTINATION "${CMAKE_BINARY_DIR}/bin")
```

**macOS App Bundle（SDL3 动态库）**：macOS 包内的 SDL3 是动态库，构建 `.app` 时
加 `FRAMEWORKS`，脚本会把 SDK 的 `lib/libSDL3*.dylib` 复制到
`.app/Contents/Frameworks`，并把可执行文件的 rpath 设为
`@executable_path/../Frameworks`（`BUILD_WITH_INSTALL_RPATH`，优先使用 bundle
内的库；消费者已显式设置的 rpath 条目会保留在其后，因此消费者自己的 rpath
属性应在调用 `nim_duilib_copy_runtime` 之前设置）：

```cmake
add_executable(my_app MACOSX_BUNDLE main.cpp)
target_link_libraries(my_app PRIVATE nim_duilib::duilib)
nim_duilib_copy_runtime(my_app RESOURCES FRAMEWORKS)
```

目标为 `MACOSX_BUNDLE` 且未指定 `DESTINATION` 时，`RESOURCES` 复制到
`my_app.app/Contents/Resources/duilib/resources/`（与普通程序的 `resources/` 同构），
不会落到 `Contents/MacOS/resources`；`GlobalManager::GetResourceRootPath(true)`
（默认参数）在 macOS 下返回该目录，因此无需修改调用代码。
可直接参考 `build/sdk_test/bundle_main.cpp` 与 `build/sdk_test/CMakeLists.txt`
（发布包测试的 C11 场景）获取完整可运行的 bundle 接入示例。

Helper 可执行文件位于 `Contents/Frameworks/<Helper>.app/Contents/MacOS`，需要
自行设置 rpath `@executable_path/../../..`（脚本只处理主可执行文件）。若包内是
静态 SDL（`libSDL3.a`），`FRAMEWORKS` 只给出警告、不复制文件。

**校验与开关**：`find_package` 会校验平台、工具链、架构、配置与 MSVC 运行库，
不匹配默认直接 `FATAL_ERROR`：

| 变量 | 默认 | 说明 |
| :--- | :--- | :--- |
| `NIM_DUILIB_SET_MSVC_RUNTIME` | `ON` | 按包设置 `CMAKE_MSVC_RUNTIME_LIBRARY` |
| `NIM_DUILIB_ALLOW_ARCH_MISMATCH` | `OFF` | 架构不匹配只告警（不推荐） |
| `NIM_DUILIB_ALLOW_CONFIG_MISMATCH` | `OFF` | 配置不匹配只告警（不推荐） |

**多配置生成器（VS）注意**：发布包是单配置的。用 VS 生成器时 `CMAKE_BUILD_TYPE`
不生效，构建非包配置（例如 Release 包构建 Debug）会链接到不匹配的运行库。
建议每个配置使用独立的构建目录和对应的包（生成器名按本机安装的 VS 版本，
如 `Visual Studio 17 2022`、`Visual Studio 18 2026`）：

```
cmake -S . -B build-debug   -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=C:/SDK/nim_duilib-...-debug
cmake -S . -B build-release -G "Visual Studio 17 2022" -A x64 ^
      -DCMAKE_PREFIX_PATH=C:/SDK/nim_duilib-...
```

CEF 运行时（`libcef.dll`、`*.pak`、`icudtl.dat`）仍需自行放到程序目录；
`nim_duilib_copy_runtime` 只复制 SDK 的 `bin/*.dll` 与 `bin/resources/`
（macOS 的 `FRAMEWORKS` 额外复制 `lib/libSDL3*.dylib` 到 App Bundle；bundle 目标上
`RESOURCES` 的目标目录为 `Contents/Resources/duilib/resources/`）。
CEF 包的运行时位于 `bin/libcef_win[_109]/<架构>/`，不在 `bin/` 根目录，因此不会被
摊平复制；请把该子目录整体复制到可执行文件同级，保持原有层级。

### 头文件路径不可改动

包内头文件保持 `include/duilib/xxx.h` 的层级，与仓库根的相对路径一致。
下游的引用写法是：

```cpp
#include "duilib/duilib.h"
```

因此 `include/` 下面必须还有一层 `duilib/`。若压平成 `include/duilib.h`，
下游全部编译失败。

`RenderSkia/` 不对外暴露 —— 渲染后端是实现细节，`duilib.h` 不引用它。

### third_party 头文件只转发必需项

> 头文件清单（内部实现、图片解码实现、整目录排除、平台相关目录）的唯一数据源是
> `cmake/sdk_headers.json`：`build/pack.py` 与 `cmake/duilib_install.cmake`（安装树）
> 都从这里读取，增删条目只改这一处；下面的分类用于说明“为什么剔除”。

包内 `Image/` 只保留对外的基础接口头文件（`Image.h`、`ImageAttribute.h`、
`ImageInfo.h`、`ImageLoadParam.h`、`ImageDecoder.h`、`ImageDecoderFactory.h`、
`ImageUtil.h`、`StateImage.h`、`StateImageMap.h`、`ImagePlayer.h`）。

具体图片解码实现头文件**不随包**，因为它们只被库内 `.cpp` 使用，
`duilib.h` 的包含链不引用：

* `Image/ImageDecoder_*.h`（PNG / GIF / JPEG / WEBP / SVG / ICO / Icon /
  LOTTIE / PAG / Common）
* `Image/Image_*.h`（PNG / GIF / JPEG / WEBP / SVG / ICO / LOTTIE / PAG /
  Bitmap / Animation）
* `Image/APngDecoder.h`、`Image/FrameSequence_gif.h`、`Image/ImageDecoderUtil.h`

`Core/ZipStreamIO.h` 同样只在库内部使用（只被 `ZipManager.cpp` 包含，
`duilib.h` 与 `ZipManager.h` 都不引用），因此也不随包。

下列平台实现头文件只被库内 `.cpp` / `.mm` 包含，也不随包：

* `Core/ControlDropTargetImpl_SDL.h`
* `Core/ControlDropTargetImpl_Windows.h`
* `Core/ControlDropTargetUtils.h`
* `Core/SDL_MacOS.h`
* `Core/WindowDropTarget_SDL.h`
* `Core/WindowDropTarget_Windows.h`
* `Core/SDL_Linux.h`、`Core/MessageLoop_SDL.h`、`Core/MessageLoop_Windows.h`
* `Utils/ProcessSingleton_Linux.h`、`Utils/ProcessSingleton_MacOS.h`、`Utils/ProcessSingleton_Windows.h`
* `Utils/BitmapHelper_SDL.h`、`Utils/BitmapHelper_Windows.h`
* `Utils/ApiWrapper_Windows.h`、`Utils/Macros_Windows.h`
* `Utils/DiskUtils_Windows.h`、`Utils/DllManager_Windows.h`、`Utils/InlineHook_Windows.h`
* `Control/RichEditHost_Windows.h`、`Control/RichEditDragSource_Windows.h`、
  `Control/RichEditDropTarget_Windows.h`、`Control/RichEditDropTarget_SDL.h`

例外：`Core/DragWindowFilter_SDL.h` 被 `Core/ControlDragable.h` 在
`DUILIB_BUILD_FOR_SDL` 下条件包含。非 Windows 平台该宏始终开启，Unix 包会保留该头文件；
Windows 包未启用 `--with-sdl` 时不打包。

对外头文件真正依赖的 `third_party` 头文件只有一处，随包转发：

| 对外头文件 | 依赖 | 说明 |
| :--- | :--- | :--- |
| `WebView2/WebView2Control.h`、`WebView2/WebView2EnvironmentOptions.h` | `Microsoft.Web.WebView2` | 仅 Windows 转发 |

相应地，`zlib`、`libpng`、`giflib`、`libjpeg-turbo` 的头文件都不再转发。
其中静态包的 `duilib-zlib` 与 `turbojpeg-static` 静态库仍随包（链接需要），
只是不提供头文件；DLL 包则只随 `bin/turbojpeg.dll`（duilib.dll 链接
`turbojpeg.lib` 导入库）。

上述包含关系已逐个核对：包内 `duilib/` 头文件的 `#include "duilib/..."`
全部可以解析，下游只需 `#include "duilib/duilib.h"` 即可编译。

## --with-examples 的资源范围差异

这是打包时最容易搞错的一点。`bin/resources/themes/default/` 下同时放着
公共资源和各示例的私有主题目录，两种模式收录范围不同：

| 模式 | `bin/resources/` 收录范围 |
| :--- | :--- |
| 默认（SDK） | 仅 `themes/default/public/` 与 `themes/default/global.xml` |
| `--with-examples` | 整个 `bin/resources/`，无排除项 |

`global.xml` 在 SDK 模式下**必须保留**。它是框架启动的必需文件，
`GlobalManager.cpp` 在本地文件模式下找不到它会直接 `return false`，
初始化直接失败。

SDK 模式下被排除的是各示例的私有主题目录，共 22 个：
`MultiLang`、`basic`、`cef`、`cef_browser`、`chat`、`child_window`、
`color_theme`、`controls`、`dpi_aware`、`layout`、`list_box`、`list_ctrl`、
`move_control`、`panel`、`render`、`rich_edit`、`threads`、`tree_view`、
`virtual_list_box`、`webview2`、`webview2_browser`、`xml_preview`。

`bin/resources.zip` 一律不打包 —— 它只有 748 字节，是个空壳文件。

## 命令行参数

| 参数 | 说明 |
| :--- | :--- |
| `--config Release\|Debug` | 选择库配置，默认 `Release`（大小写不敏感） |
| `--arch x64\|x86\|arm64` | 库架构；Windows 决定库目录，所有平台影响包名 |
| `--lib-dir <路径>` | 完全显式指定库目录，覆盖 `--arch`/`--config` 的路径计算；相对路径按**仓库根目录**解析 |
| `--deps-root <路径>` | 依赖根目录（其下为 `skia/` 与 `SDL3/`，与 `build.py --deps-root` 相同）；默认仓库同级目录，相对路径按当前目录解析。`build.py pack` 会自动转发 |
| `--skia-lib-dir <路径>` | Skia 静态库目录，默认按平台/工具链探测（MSVC `../skia/out/llvm.<arch>.<config>`，`--md`/DLL 模式追加 `.md`（Debug 为 `.mdd`）；MinGW 为 `mingw64-gcc\|llvm.<arch>.release`（独立 MinGW-w64）或 `gcc\|llvm.<arch>.release`（MSYS2），MSYS2 MINGW64 另备 `gcc.msvcrt.<arch>.release`，并按目录内是否存在 `.a` 校验）；相对路径按**仓库根目录**解析 |
| `--sdl-dir <路径>` | 显式指定 SDL3 安装前缀（不派生变体）；默认取 `../SDL3` 根目录，按 `--arch`/`--config`/运行库（MT、MD、DLL）选择 `<根>/<变体>`，变体缺失时回退 `<根>`；相对路径按**仓库根目录**解析 |
| `--with-sdl` | Windows 下额外打包 SDL3（Unix 始终打包） |
| `--with-cef` | 打包 CEF：头文件 + 链接库（Windows 为 `libcef.lib`）+ wrapper + 运行时（体积大）；macOS 只决定 CEF 示例 App Bundle 是否随包（SDK 不含 macOS CEF 开发文件），FreeBSD 不支持 |
| `--cef-version latest\|109` | 配合 `--with-cef` 选择版本，默认 `latest`；`109` 仅 Windows 提供 |
| `--msvc-runtime auto\|mt\|md` | 写入包元数据的 MSVC 运行库；默认 `auto`（DLL 模式 MD，否则 MT） |
| `--mingw-variant auto\|gcc\|llvm` | MinGW 包的 C++ 运行时变体；默认 `auto`（按静态库符号判断：gcc 绑定 libstdc++，llvm-mingw 绑定 libc++），判断不出时显式指定；包名追加 `-mingw-<变体>`，Skia 只选同源目录 |
| `--with-examples` | 包含示例程序与全部示例私有资源 |
| `--format zip\|tgz\|tarbz2` | 压缩格式，默认 Windows 用 `zip`、其它用 `tgz` |
| `--out-dir <路径>` | 输出目录，默认 `dist/` |
| `--list` | 只打印将收集的文件清单，不实际打包 |
| `--allow-missing` | 关键产物缺失时仍继续出包（仅用于排查，发布流程不要使用） |
| `--verify <包路径>` | 只校验已有包：单根目录、`MANIFEST.txt`/`SHA256SUMS` 存在性、头文件与静态库布局、全部 SHA256、SDK 文档相对链接；通过返回 0，出错返回 1 |
| `--lang auto\|zh_CN\|en` | 提示语言，默认 `auto`（按 `DUILIB_LANG` → `LC_ALL`/`LC_MESSAGES`/`LANG` → 系统区域 → 英文的顺序判定，重复给出时以最后一个为准）；`release.py` 各子命令同样支持，写在子命令之后也生效，并会把它转发给调用的 `pack.py`。全部文案见 [cmake/i18n/messages.json](../cmake/i18n/messages.json) |

### `release.py flow`：Windows 一条命令发版

Windows 上可用一条命令跑完 [发布 checklist](Release-Checklist.md) 第 4–9 节的主线
（构建 → 打包×2 → 校验 → 转 7z → 生成说明 → 打 tag → 配方同步）：

```
python3 build/release.py flow --yes
```

打包范围固定为 **Release** 的 SDK 包与 `--with-examples` 体验包；Debug 包、`--with-sdl`
与 `--with-cef`/`--cef109` 等特性包不在 flow 内，仍需按 checklist 第 6、7 节手工打包
与校验。

顺序固定：预检（`check` 的四项校验）→ 构建 → 打包 ×2（SDK 包与 `--with-examples`
体验包，逐个调用 `pack.verify_package`）→ 对每个归档跑
`build/testing/sdk_package_test.py` → 转为 7z 固实压缩（发布资产）→ 生成
`SHA256SUMS.txt` 与中英 `RELEASE-NOTES` → 打 tag 并推送 → 同步 vcpkg / conan 配方并
快进合并回 `main`。

前置条件：当前分支为 `main`、工作区干净（`dist/` 除外）、`git fetch` 后 `main` 与
`origin/main` 指向同一提交（只多出配方同步提交时放行，第 7 步会补推）。已存在的
`v<版本>` tag 若恰好指向当前提交，视为上次已打过 tag 而放行。
不加 `--yes` 时构建、打包与校验照做，`tag`/`push`/切分支/提交配方只打印不执行；
`--dry-run` 只打印全部计划命令；`--skip-build` 跳过构建；`--arch` 选架构；
`--scenarios` 透传给包测试；`--skip-recipe-test` 跳过配方安装验证。

**发布资产是 7z 固实压缩**：打包出的 zip 只用于校验（`pack.verify_package` 与 SDK
包测试），随后逐个解包、用 `7z a -t7z -m0=lzma2 -mx=9 -ms=on` 重新压缩成
`dist/<版本>/<包名>.7z`，校验 `7z t` 通过后删除对应 zip；`SHA256SUMS.txt` 与上传都
以 7z 为准（与历史发版一致，体积约为 zip 的一半）。7z 可执行文件按 `7Z_PATH` →
`PATH` → `C:\Program Files\7-Zip\7z.exe` 的顺序查找，找不到时直接失败并提示安装
7-Zip 或加 `--skip-7z`（改用 zip 发布）。重跑时 zip 已被删除而 7z 存在，则直接复用。
后续 `finalize` 会解包每个 7z 并校验包内 `SHA256SUMS`，因此 7z 的内容完整性也在
流程内被覆盖。

**配方安装验证（第 7 步末尾，默认执行）**：配方同步并推送完成后，`flow` 会在
`dist/<版本>/recipe-test/` 下依次做四件事，等价于清单第 9 节的安装与验证：

| 顺序 | 动作 | 说明 |
| --- | --- | --- |
| ① | 选 triplet | `x64`/`x86`/`arm64` → `<arch>-windows-static`（flow 只出 Release 静态 `/MT` 包） |
| ② | `vcpkg remove` 后 `vcpkg install --no-binarycaching` | 先卸载再装、并关掉二进制缓存，否则缓存命中时只解包、端口的 `test_package` 不会重跑；安装根用 `--x-install-root=dist/<版本>/recipe-test/installed`，不污染日常 vcpkg 环境 |
| ③ | 独立消费端 | 用 vcpkg 工具链单独配置 `packaging/vcpkg/ports/nim-duilib/test_package`（传 `VCPKG_INSTALLED_DIR` 与 `VCPKG_TARGET_TRIPLET`），构建后运行，要求退出码 0 |
| ④ | Conan | `conan create packaging/conan --version=<版本> -s build_type=Release -s arch=<映射值>`，同时跑 Conan 配方自带的 `test_package` |

②③ 是硬性检查：缺 `vcpkg` 或 `cmake` 直接失败，提示加 `--skip-recipe-test`。④ 依赖
用户自备的 `NIM_DUILIB_SKIA_ROOT` / `NIM_DUILIB_SKIA_VARIANT`、`ninja` 与 MSVC
环境（`cl.exe` 在 PATH 中），条件不满足时打印 `[提示]` 跳过而不是失败。`vcpkg install`
会重建 Skia，耗时较长，这也是该步骤默认放在流程最后的原因。

**可重复执行（幂等）**：`flow` 每一步都是“确保状态”而不是“执行动作”，每次运行都会
先探测当前状态，已完成的部分打印“已存在，跳过”。因此某个网络操作失败后，修好网络
重跑同一条命令即可从断点继续，不必从头再来：

| 当前状态 | flow 的行为 |
| --- | --- |
| 本地无 `v<版本>` tag | 创建（需要 `--yes`）；若远端已有则先取回再按提交比较，不静默新建 |
| 本地已有 tag 且指向 HEAD | 跳过创建 |
| 本地已有 tag 却指向别的提交 | 失败并提示手工 `git tag -d` 后重打（不会自动删） |
| 远端已有 `v<版本>` tag | 跳过推送 |
| 配方文件的版本 / SHA512 已是目标值 | 逐项打印“已是目标值，跳过” |
| `packaging/vcpkg/versions/` 已是目标状态 | 跳过 `vcpkg_versions.py --update` |
| 当前已在 `develop` / `main` | 跳过切分支 |
| `git status` 无改动 | 跳过提交 |
| 本地分支与远端一致 | 跳过推送 |
| `main` 已包含 `develop` | 跳过合并 |
| `dist/<版本>/src/` 下已有校验通过的源码归档 | 直接复用，不再下载 |

任一 git 步骤失败时会打印恢复命令（`python3 build/release.py flow --yes`）与该步的
手工等价命令。

网络操作的失败分两类处理：

| 失败类型 | 判定依据 | flow 的行为 |
| --- | --- | --- |
| 网络错误 | 连接不上、超时、TLS、断流、HTTP 5xx、代理等 | **一直重试**，不按次数放弃；退避 5/15/45/120 秒后固定 120 秒（`--retry-delay` 调基数，`MAX_RETRY_DELAY` 调上限），按 Ctrl+C 可中断 |
| 服务器拒绝 | 受保护分支（`GH006`/`branch protection`）、钩子拒绝、无写权限或凭据失效（`Permission to … denied`、`Authentication failed`）、非快进（`non-fast-forward`/`fetch first`）、引用锁定冲突 | **立即终止**，打印原因与常见处理办法，不再重试 |

之所以这样分：网络抖动重试几次就会恢复，放弃只会让人工从头再来；而受保护分支、
非快进这类错误重试一万次结果也不变，只会掩盖真正的原因。发版时 `main` 通常受保护，
需要先在 GitHub 的 Branch protection 中临时放开直接推送，完成后恢复。

`--retries N` 用来限制次数：默认 0 表示一直重试，1 表示只尝试一次，2 以上为总尝试
次数上限；`--retry-delay SEC` 调整退避基数（默认 5 秒）。

源码归档（`v<版本>.tar.gz`，用于算 vcpkg portfile 的 `SHA512`）缓存在
`dist/<版本>/src/`，支持断点续传：下载中写到 `.part`，中断后下次以 `Range` 续传；
下载完会校验 gzip 可解且顶层目录为 `nim_duilib-<版本>`，校验通过才落盘复用。
下载同样默认一直重试（网络错误），但 HTTP 401/403/404 这类“请求本身无效”的错误
立即放弃并提示确认 tag 是否已推送。
GitHub 不可用时可先手工下载，再用下列两种方式之一跳过下载：

```
python3 build/release.py flow --yes --source-archive dist/<版本>/src/v<版本>.tar.gz
python3 build/release.py flow --yes --sha512 <128 位十六进制>
```

`--source-archive <路径>` 就地读取本地归档算 SHA512（不下载、不复制），与 `--sha512`
互斥；文件不存在或不是 gzip 时直接报错。

## Debug 包

配置只由目录决定（`lib/<arch>/Debug` 或 `lib/Debug`），不再靠 `_d` 后缀判断。

- `--config Debug` 时包名追加 `-debug`，`MANIFEST.txt` 标注 `配置 : Debug`。
- Debug 库带调试 CRT（静态 `/MTd`，DLL 模式 `/MDd`），只能用于 Debug 下游，
  **不可混进 Release SDK**。
- `--with-examples` 时：Release 包跳过 `*_d.exe`；Debug 包因 CMake 的 Debug
  exe 与 Release 同名，无法区分，脚本会告警提示可能混有 Release 版本。
- 库目录不存在或主库 `duilib` 缺失时，脚本直接以退出码 1 失败，不会打出
  没有可链接库的半成品包。

## 归档语义

- 普通文件：tar 使用源文件权限（去掉组/其他可写位，保留可执行与 setuid 等特殊位），
  Windows 源没有 POSIX 权限位，按扩展名给 `0755`/`0644`；zip 通过 `external_attr`
  记录相同的权限，解包后同样可执行。
- 符号链接：zip 写成 `S_IFLNK` 条目（内容为链接目标），tar 写成 `SYMTYPE`，
  解包后还原 `libSDL3.so -> libSDL3.so.0 -> libSDL3.so.0.5.0` 这类链接链；
  目录型链接（如 macOS Framework 的 `Versions/Current`）也会保留。
- `SHA256SUMS` 覆盖除 `MANIFEST.txt`、`VERSION` 与符号链接外的普通文件；符号链接
  不计入，避免 `sha256sum -c` 跟随链接后校验失败。

## 校验发布包

发布包的校验分两层，判据都是“全量、可复算”：

- 包内 `SHA256SUMS` 覆盖除 `MANIFEST.txt`、`VERSION` 与符号链接外的**每个普通文件**
  （后两者由打包脚本单独生成/校验，符号链接不计入以避免 `sha256sum -c` 跟随链接后
  校验失败），解压后在包根目录逐文件复算必须全部一致；
- 压缩包级 `SHA256SUMS.txt` 由 `release.py finalize` 生成在 `dist/<版本>/`，
  格式与包内相同，覆盖该目录下的每个压缩包。

`finalize` 同时检查每个压缩包的必备文件（`MANIFEST.txt`、`VERSION`、
`include/duilib/duilib.h`）、`VERSION` 与当前版本的一致性，以及包内文档的
相对链接；任一项不通过即以非零退出码结束，且不生成发布说明。

逐项执行方式与勾选项见 [发布 checklist](Release-Checklist.md) 第 7 节。

## 可复现构建

设置 `SOURCE_DATE_EPOCH`（Unix 秒）后，所有归档条目、gzip 头与 `MANIFEST.txt`
里的“打包时间”统一使用该时间（按 UTC 渲染），同样的输入在不同机器上也能得到
一致的包：

```powershell
$env:SOURCE_DATE_EPOCH = 1700000000
python3 build/release.py package --config Release --arch x64
```

```bash
SOURCE_DATE_EPOCH=1700000000 python3 build/release.py package --config Release --arch x64
```

未设置时：普通条目取源文件 mtime，生成文件与 gzip 头取收集产物中的最新 mtime，
条目按包内路径排序——输入不变时连续两次打包的字节仍然完全一致。
环境变量不是整数秒时脚本直接以退出码 1 失败。

## CEF 打包

CEF 开发文件（头文件、`libcef.lib`/wrapper）仅在 `--with-cef` 时随包；
`--cef-version 109` 仅适用于 Windows。同一开关还会收集 CEF 运行时：

- Windows：从仓库 `bin/libcef_win[/_109]/{x64,Win32,arm64}/` 收集
  `libcef.dll`、`*.pak`、`icudtl.dat`、`v8_context_snapshot.bin`、`locales/` 等，
  包内保持 `bin/libcef_win[/_109]/<架构>/` 相对结构；
- Linux：从 `bin/libcef_linux/` 收集全部运行期文件（`libcef.so`、`*.pak`、
  `icudtl.dat`、`locales/`、`chrome-sandbox` 等），包内保持
  `bin/libcef_linux/` 扁平结构；`libcef.so` 不重复放进 `lib/`，链接时使用
  `-L<SDK>/bin/libcef_linux -lcef -lcef_dll_wrapper`
  （`find_package(nim_duilib)` 会按绝对路径自动链接），运行期把该目录内容
  复制到可执行文件同级；
- 运行时目录中的 `libcef.lib` 与 `cef_sandbox.lib` 不随包（前者已在 `lib/` 提供，
  后者本项目不使用沙箱且体积很大）；
- macOS 的 CEF 开发文件与运行时都不随包（运行时以 `.app` 内嵌 Framework
  提供），下游按下一节手动配置。

包内运行时按“可执行文件目录 + `libcef_win[/_109]/<架构>`”被加载
（`CefManager::AddCefDllToPath`），因此 `--with-examples` 时 `bin` 下的
`cef`、`CefBrowser` 可直接运行；下游程序需把该子目录整体复制到可执行文件同级。
Linux 程序把 `bin/libcef_linux/` 的内容复制到可执行文件同级，并确保
`libcef.so` 可被动态加载（同目录或 `LD_LIBRARY_PATH`）。

仓库中缺少对应运行时目录时脚本只告警、不阻断出包，`MANIFEST.txt` 会注明
CEF 运行时未随包、相关示例不能直接运行。

### macOS：下游手动配置 CEF

macOS 的 CEF 运行时以 `.app` 内嵌 Framework 的形式提供，无法像 Windows/Linux 那样
放进 `bin/`，因此 SDK 包不包含 macOS 的 CEF 开发文件与运行时（macOS 的
`--with-cef` 只控制 CEF 示例 Bundle 是否随包，不收集开发文件/运行时）。macOS 使用
CEF 请**从源码树构建**，`cmake/duilib_cef_macos.cmake` 已封装 wrapper、Framework、
Helper 与资源复制；SDK 的 CMake 接入层在 macOS 上不链接 CEF，仅使用 SDK 包无法
启用 CEF。

示例程序随包同样由 `--with-cef` 控制：`pack.py --with-examples --with-cef` 时
`bin/cef.app` 与 `bin/CefBrowser.app` 作为 App Bundle 整体随包（含
`Contents/Frameworks` 内的 CEF Framework 与 Helper），解包后可直接运行；只给
`--with-examples` 时这两个 Bundle 会被跳过并告警。

#### 1. 准备 CEF 二进制分发包

- 下载与目标架构一致的 CEF 二进制分发包（x64 或 arm64，不能混用），
  版本需与 `duilib/third_party/libcef/libcef_macos` 的 wrapper 源码匹配；
- `CEF_ROOT` 指向分发包根目录（其中含 `Release/Chromium Embedded
  Framework.framework`、`Resources/`、`cmake/FindCEF.cmake`、`include/`、
  `libcef_dll/`）。解析顺序：`-DCEF_ROOT=...` > 环境变量 `CEF_ROOT` >
  源码树同级的 `cef_binary/`；
- 注意与 `duilib/third_party/libcef/libcef_macos` 区分：后者只含
  `cmake/include/libcef_dll`，用于编译 `libcef_dll_wrapper`，不含运行期
  Framework 与 `Resources/`。

#### 2. 构建命令

```
# 仓库内构建（以 examples/cef 为例）
cd examples/cef
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
      -DCEF_ROOT=<cef_binary 根目录>
cmake --build build
```

`DUILIB_ENABLE_CEF` 在 CEF 支持的平台默认 `ON`，`examples/cef` 与
`examples/CefBrowser` 会显式设置；下游工程需要在自己的 `CMakeLists.txt`
中于 `include(.../cmake/duilib_common.cmake)` 之前设置，并沿用同一套
`cmake/duilib_bin_macos.cmake` → `duilib_cef_macos.cmake` 路径。

#### 3. 必需的目标配置

1. 主程序必须是 `MACOSX_BUNDLE`，并提供 `Info.plist`（`CFBundleIdentifier`
   全局唯一，`CFBundleExecutable` 与目标名一致）；
2. 用 `COPY_MAC_FRAMEWORK(<target> <CEF_BINARY_DIR> <app>)` 把
   `Chromium Embedded Framework.framework` 复制进
   `<app>/Contents/Frameworks/`，并生成 Framework 内的版本符号链接；
3. 子进程 Helper 不能省略：`<App>_Helper` 目标编译
   `mac/process_helper_mac.cc`（其中 `CefScopedLibraryLoader::LoadInHelper()`
   与可选的 `CefScopedSandboxContext`），产物为 `<App> Helper.app`、
   `Helper (GPU)`、`Helper (Renderer)`、`Helper (Plugin)`，统一放在
   `Contents/Frameworks/`；
4. 主进程初始化前调用 `CefScopedLibraryLoader::LoadInMain()`
   （沙箱构建不允许直接链接 libcef），Helper 名单与 `CEF_HELPER_APP_SUFFIXES`
   保持一致，否则 CEF 子进程无法启动；
5. 默认启用沙箱（`CEF_USE_SANDBOX`）；确实不需要时在配置阶段加
   `-DUSE_SANDBOX=OFF`，并同步调整 Helper 与 entitlements。
6. macOS 的 SDL3 是动态库（`cmake/duilib_deps_run.cmake` 使用
   `SDL_SHARED=ON`），`duilib_cef_macos.cmake` 会在构建后把它复制进
   `<app>/Contents/Frameworks/`，并为主程序设置 rpath
   `@executable_path/../Frameworks`、为各 Helper 设置
   `@executable_path/../../..`（Helper 的 exe 位于
   `Contents/Frameworks/<Helper>.app/Contents/MacOS`，向上三级回到外层
   `Frameworks`）。不要手工把 dylib 放到 `Contents/MacOS/`：既不符合 bundle
   约定，打包与签名也要额外处理。

#### 4. 资源目录

CEF 应用的资源根由 `GlobalManager::GetResourceRootPath(true)` 决定（`false` 时回退
到可执行文件同级的 `resources/`）：`<app>/Contents/Resources/duilib/resources/`
为根，主题目录为 `themes/default/<DUILIB_THEME_DIR_NAME>`，语言与字体分别在
`lang/`、`fonts/`。
`duilib_cef_macos.cmake` 已按此复制：

```
MyApp.app/Contents/Resources/duilib/resources/
  themes/default/public/
  themes/default/<主题目录名>/
  themes/default/global.xml
  themes/color_light/global.xml
  themes/color_dark/global.xml
  lang/
  fonts/
```

普通示例的 `.app` 同样使用上述标准布局（见 [build/docs/macos-app-bundle.md](../build/docs/macos-app-bundle.md)）。
非 Bundle 的 macOS 程序（或传 `false`）使用可执行文件同级的 `resources/`。

#### 5. 成品结构（缺一不可）

```
MyApp.app/Contents/
  MacOS/MyApp
  Frameworks/Chromium Embedded Framework.framework/   # libcef + Resources（icudtl.dat、*.pak）
  Frameworks/libSDL3*.dylib                           # SDL3 动态库（libSDL3 -> libSDL3.<abi>）
  Frameworks/MyApp Helper.app/
  Frameworks/MyApp Helper (GPU).app/
  Frameworks/MyApp Helper (Renderer).app/
  Frameworks/MyApp Helper (Plugin).app/
  Resources/duilib/resources/                         # 主题、语言、字体
```

运行期不要拆散 Framework，也不要把它移到 `Contents/MacOS/`；`@rpath` 与
Framework 的相对位置由 `COPY_MAC_FRAMEWORK` 保证，手工移动后需重新签名。

#### 6. 签名、公证与验证

1. 由内到外签名并启用 hardened runtime：Helper → Framework（含嵌套二进制）
   → 主 app；需要 JIT 或第三方框架时补
   `com.apple.security.cs.allow-jit`、`com.apple.security.cs.disable-library-validation`
   等 entitlements（见“签名与公证 / macOS”）；
2. 未签名或签名不完整的 `.app` 会被 Gatekeeper 拒绝启动；本地自测可用
   `codesign --deep --force --sign - MyApp.app` 做临时签名；
3. 分发前自检：

   ```
   codesign --verify --deep --strict --verbose=2 MyApp.app
   codesign -dv --verbose=4 MyApp.app          # 查看签名、entitlements、runtime
   spctl -a -vv MyApp.app                      # Gatekeeper 评估（需已公证）
   otool -L "MyApp.app/Contents/MacOS/MyApp"   # 确认未残留绝对路径依赖
   otool -L "MyApp.app/Contents/MacOS/MyApp" | grep SDL3   # 期望 @rpath/libSDL3*.dylib
   otool -l "MyApp.app/Contents/MacOS/MyApp" | grep -A2 LC_RPATH
                                               # 期望 @executable_path/../Frameworks
   otool -D "MyApp.app/Contents/Frameworks/libSDL3.0.dylib"
                                               # 期望 @rpath/libSDL3.0.dylib（不是绝对路径）
   DYLD_PRINT_LIBRARIES=1 "MyApp.app/Contents/MacOS/MyApp"
                                               # 加载路径应指向 Contents/Frameworks
   ```

   复制进 bundle 的 `libSDL3*.dylib` 与 CEF Framework 一样属于嵌套二进制，
   对外发布时必须逐个签名（`codesign --force --sign <身份> .../libSDL3*.dylib`），
   再由内到外签 Helper、Framework 与主 app。

#### 7. 常见问题

| 现象 | 原因 | 处理 |
| :--- | :--- | :--- |
| 启动即退出，无窗口 | Helper 缺失或名称与主程序不匹配 | 检查 `Contents/Frameworks/* Helper*.app`，且 `CFBundleExecutable` 用 `"<App> Helper"` 形式 |
| 白屏 / 页面不加载 | Framework 未随包或被移动 | 用 `COPY_MAC_FRAMEWORK` 复制，保持 `Contents/Frameworks/` 位置 |
| `Library not loaded: @rpath/libSDL3*.dylib` | SDL3 dylib 未放进 `Contents/Frameworks`，或 rpath 仍指向构建机 | 重新构建（脚本会自动复制并设置 rpath）；用 `otool -L`/`otool -l` 检查，必要时重新签名 |
| `libcef.dylib` 加载失败 | 主进程直接链接了 libcef，或 bundle id 不一致 | 主进程用 `CefScopedLibraryLoader::LoadInMain()`；Framework 与 Helper 的 bundle id 同一前缀 |
| 只显示空窗口或崩溃在 `CefInitialize` | 未初始化 sandbox / Helper 参数不全 | 保留 `process_helper_mac.cc` 的 sandbox 初始化，或统一改为 `USE_SANDBOX=OFF` |
| 找不到主题、字体 | 资源未按 `Contents/Resources/duilib/resources/` 布局 | 检查 `DUILIB_THEME_DIR_NAME` 与复制目标路径 |
| 提示“无法打开，因为无法验证开发者” | 未签名 / 未公证 | 按第 6 节签名并公证，或本地临时签名自测 |
| Apple Silicon 上闪退 | CEF 分发包与目标架构不一致 | 换用 arm64 分发包（或改用 x64 分发包 + Rosetta 全链路） |

## WebView2 运行时

WebView2 仅在 Windows 提供。loader 的使用方式由**编译 duilib 时的构建体系**决定，
而不是由下游链接哪个库决定：

- CMake 构建（`build.py` 默认流程，以及 MinGW 包）定义
  `DUILIB_USE_WEBVIEW2_LOADER_DLL`：运行期通过 `LoadLibraryW` 从可执行文件同级目录
  加载 `WebView2Loader.dll`，因此运行期必须带上该 DLL。包内已提供
  `bin/WebView2Loader.dll`，接入层（`nim_duilib.targets` 与
  `nim_duilib_copy_runtime(...)`）会自动复制到输出目录；CMake 的静态库模式与
  DLL 模式（`DUILIB_DLL=ON`）行为相同；
- 原生 VS 解决方案构建（`msvc/PropertySheets/WebView2Settings.props`）链接
  `WebView2LoaderStatic.lib`：静态 loader 编入 `duilib` / `duilib.dll`，运行期
  不需要 `WebView2Loader.dll`。VS 的静态库模式与 DLL 模式
  （`duilib_dll.flag` / `EnableDuilibDll=1`）行为相同；loader 方式与 duilib
  本身是静态库还是 DLL 无关。

| 构建方式 | duilib 形态 | WebView2 loader | 运行期是否需要 `WebView2Loader.dll` |
| :--- | :--- | :--- | :--- |
| 原生 VS 解决方案（`EnableDuilibDll=0`） | 静态库 `duilib.lib` | 静态 loader | 不需要 |
| 原生 VS 解决方案（`EnableDuilibDll=1` / `duilib_dll.flag`） | 动态库 `duilib.dll` | 静态 loader | 不需要 |
| CMake（`DUILIB_DLL=OFF`） | 静态库 | 动态 loader | 需要，放在可执行文件同级 |
| CMake（`DUILIB_DLL=ON`） | 动态库 | 动态 loader | 需要，放在可执行文件同级 |
| MinGW 构建 | 静态库或 DLL | 动态 loader | 需要，放在可执行文件同级 |

> 注：用 CMake 生成的 VS 工程（如 `cmake -G "Visual Studio 17 2022"`）仍属于
> CMake 构建，使用动态 loader；原生 VS 工程如手工定义
> `DUILIB_USE_WEBVIEW2_LOADER_DLL=1` 也会改用动态 loader，但现有
> `msvc/PropertySheets` 未提供该开关，也不会自动复制 `WebView2Loader.dll`。

发布包（MSVC）同时携带 `lib/WebView2LoaderStatic.lib`、
`lib/WebView2Loader.dll.lib` 与 `bin/WebView2Loader.dll`，兼容上述两种构建方式
（CMake 构建的 duilib 使用动态 loader，不引用静态 loader，但保留该库不影响链接）；
MinGW 包只带 `lib/WebView2Loader.dll.lib` 与 `bin/WebView2Loader.dll`
（`WebView2LoaderStatic.lib` 是 MSVC 静态库，MinGW 无法链接）。但 **loader 不是
浏览器内核**：WebView2 依赖系统中已安装的 Microsoft Edge WebView2 Evergreen
Runtime（安装了 Microsoft Edge 的 Windows 10/11 通常已具备）。

- 需要离线或固定版本时，可使用 WebView2 Fixed Version Runtime，并通过
  `WebView2Manager::Initialize(..., browserExecutableFolder)` 指向其目录。

常见问题：

- 控件空白、初始化失败、错误码 `0x80070002`：系统未安装 Evergreen Runtime，
  从 <https://developer.microsoft.com/microsoft-edge/webview2/> 安装；
- 提示找不到 `WebView2Loader.dll`：duilib 以动态 loader 方式构建（CMake/MinGW），
  但未把包内 `bin/WebView2Loader.dll` 放到可执行文件同级；使用接入层或手工复制；
- 加载失败并返回 `0x8007000B`：loader 与进程架构不匹配，需使用同架构的 SDK 包。

`MANIFEST.txt` 的运行期章节会同步标注该依赖。

## 版本号

版本号的单一事实源是 `duilib/duilib_version.h` 中的四个数字宏：
`DUILIB_VER_MAJOR`、`DUILIB_VER_MINOR`、`DUILIB_VER_PATCH`、`DUILIB_VER_BUILD`，
例如 `1.0.2026.1210`。

`pack.py` 逐行解析该头文件，用于包名、包内 `VERSION` 与 `MANIFEST.txt`；
只匹配这四个宏，忽略注释、`#undef` 与其它宏，并校验每段范围 `0..65535`。
缺失、重复定义或越界时脚本报错退出，不会打出半成品包。

`DUILIB_VER_BUILD` 按 `MMDD` 书写，但**不要写前导零**：`0105` 在 C/RC 中
是八进制，`0108`、`0109` 会直接编译失败。1 月 5 日写 `105`，版本显示为
`1.0.2026.105`，全链路保持一致。

`msvc/dllRes/version.h` 只是 Windows 资源编译的适配层，引用该头文件并补充
字符串与产品信息宏，不再保存版本数字；CMake 构建不编译 RC，不受影响。

git tag 建议用 `v<版本号>` 格式，便于与包名对应。
仓库现有 tag（`2026-06-08(main)` 等）是历史格式，含括号，
不能直接用作包名或 CPack 版本号。

发版时更新这四个宏并同步 CHANGELOG 的顺序见 [发布 checklist](Release-Checklist.md) 第 2 节。

## 执行顺序总览

一次发版按下表的顺序推进，维护者全程只跟 [发布 checklist](Release-Checklist.md)；
本表只用于定位“某一步该看哪一节”，不重复其中的命令。自动化部分由
`build/release.py` 提供：`check/package/finalize` 只做预检、打包与产物校验；
`flow --yes` 还会创建并 push tag、同步包管理器配方并提交配方变更（仍不会自动
commit 源码改动，版本号与 CHANGELOG 需先手工提交）。

| 顺序 | 步骤 | 去向（发布 checklist） |
| :--- | :--- | :--- |
| 1 | 准备：目标平台、依赖产物、库目录、许可合规（`develop`） | [§1](Release-Checklist.md) |
| 2 | 更新版本与变更记录（`develop`） | [§2](Release-Checklist.md) |
| 3 | 合并到 main | [§3](Release-Checklist.md) |
| 4 | 预检（`release.py check`，在 `main` 上） | [§4](Release-Checklist.md) |
| 5 | 构建（在 `main` 上） | [§5](Release-Checklist.md) |
| 6 | 打包（在 `main` 上） | [§6](Release-Checklist.md) |
| 7 | 产物校验（`release.py finalize`） | [§7](Release-Checklist.md) |
| 8 | 打 tag（在 `main` 上） | [§8](Release-Checklist.md) |
| 9 | 同步包管理器配方（tag 之后） | [§9](Release-Checklist.md) |
| 10 | 上传与发布（GitHub 网页） | [§10](Release-Checklist.md) |
| 11 | 归档与清理 | [§11](Release-Checklist.md) |

GitHub 网页侧（Release 的组成、资产与说明规范、点击顺序）见
[GitHub Release 操作指导](Release-Publishing.md)。

## 签名与公证

当前**未自动化**，以下为手工流程说明。

### Windows

只有 exe 与 dll 能签名，静态库 `.lib` 不需要。静态库模式的 SDK 包（仅 `.lib`）本身
无需签名；DLL 模式（`--dll`）会随包提供 `bin/duilib*.dll`（以及运行期
`SDL3.dll`、`turbojpeg.dll`、`WebView2Loader.dll` 等），若发布 DLL 包，请对
`bin\*.dll` 一并签名。示例程序的 exe 同样可签名：

```
signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 ^
    /f <证书文件>.pfx /p <密码> dist\extracted\bin\*.exe dist\extracted\bin\*.dll
```

注：静态库模式的示例程序包只有 exe；DLL 模式包请确认 `bin\*.dll` 与 exe 使用同一
证书签名。

### macOS

对 `.app` 与 `.dylib` 做签名与公证：

```
codesign --force --deep --sign "Developer ID Application: <团队名>" <产物>
xcrun notarytool submit <产物.zip> --keychain-profile <profile> --wait
xcrun stapler staple <产物.zip>
```

### Linux / FreeBSD

通常不做签名。若需 GPG 签名：

```
gpg --detach-sign --armor dist/<版本>/nim_duilib-<版本>-<系统>-<架构>[-特性].tgz
```

发布后可用 `gpg --verify` 校验。

## 四平台差异

| 平台 | 默认格式 | 状态 |
| :--- | :--- | :--- |
| Windows | `zip` | 已实测 |
| Linux | `tgz` | 已实测（x64 Debug/Release；默认 SDK、`--with-cef`、`--with-examples`；含示例启动） |
| macOS | `tgz` | 已实测（x64 Debug/Release；默认 SDK、`--with-cef`、`--with-examples`；含示例启动） |
| FreeBSD | `tgz` | 已实测（x64 Debug/Release；默认 SDK、`--with-examples`；含示例启动；不支持 CEF） |

打包脚本本身跨平台（纯标准库，无外部依赖），四平台共用同一份代码。
Windows 的 `.lib` 与 Unix 的 `.a` 均按目录白名单收集；Unix 的 `lib` 前缀
会自动归一化（如 `libduilib-zlib.a` → `duilib-zlib`）。目前 Windows（各工具链
组合）以及 Linux、macOS、FreeBSD（x64，Debug/Release）的产物均已实测，三者也都
覆盖了解包后示例启动运行。FreeBSD 不支持 CEF，`--with-cef` 会直接报错（属预期）。

## 相关文档

* [发布 checklist](Release-Checklist.md)
* [GitHub Release 操作指导](Release-Publishing.md)
* [SDK 使用说明（安装、升级、迁移与常见问题）](Release-Deployment.md)
* [编译参考手册](../build/docs/build-reference.md)
* [产物目录结构](../build/docs/artifact-layout.md)
* [快速上手](Getting-Started.md)
* [示例程序](Examples.md)
* [CEF 控件](CEF.md)
