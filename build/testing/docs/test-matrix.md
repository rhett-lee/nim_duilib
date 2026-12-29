# 构建与打包测试矩阵

> 导航：[build 文档索引](../../README.md)

本文档汇总 nim_duilib 统一构建入口（`build/build.py`）与打包脚本（`build/pack.py`）的
全部测试组合，供后续版本回归测试直接参照。矩阵按平台、工具链、架构、配置和功能开关
划分，并记录当前验证状态。

- 更新日期：2026-12-03
- 适用版本：新构建系统（`out/<arch>/<Config>` + `lib/<arch>/<Config>` + `bin/`）
- 命令示例统一使用 `python3 build/build.py`
- 每个组合出包后都必须执行 `pack.py --verify <包>` 校验条目数、文件 SHA 与文档链接

## 状态标记

| 标记 | 含义 |
| :--- | :--- |
| 通过 | 2026-10-26 ~ 30 或 2026-12-02 ~ 03 实际执行并通过 |
| 历史通过 | 新构建系统验证阶段（2026-10-23 ~ 25）执行并通过，本轮未复测 |
| 部分 | 已执行但存在已知限制，或仅完成构建/打包中的一项 |
| 未测 | 尚未验证 |
| 不安排 | 明确不纳入本轮测试（如无对应真机环境），保留编号备查 |
| 不适用 | 项目不支持该组合 |

## 0. 测试环境基线

| 项目 | 本轮环境 |
| :--- | :--- |
| 操作系统 | Windows 10/11 x64 |
| Visual Studio | 2022 17.14.37710.0（MSVC 14.44.35207：x64/x86 + ARM64 交叉工具 `Hostx64\arm64`；Windows SDK 10.0.26100.0 含 arm64 库） |
| CMake / Ninja | CMake 4.3.0，Ninja（VS 自带） |
| Python | 3.14.4 |
| MSYS2 | `E:\msys64`（MINGW64、UCRT64、CLANG64；MINGW32 缺 gcc/make，未测、不跟进） |
| 独立 MinGW | `C:\mingw64\llvm-mingw-20250430-ucrt-x86_64` |
| Skia | `e46ba84356043800523c401eaec9ecfd5cb67539` |
| SDL3 | `main`（`release-3.4.18` tag 源码编译报错，已不再作为默认） |
| CEF | 默认 156（`156.0.14+g4fa4ab5+chromium-156.0.8078.48`）；109 可选（Windows 7） |

2026-12-02 ~ 03 合并前复跑使用 VS 2026 18.11.12328.437（MSVC 14.51.36231），
其余环境不变；本轮结果见「2026-12-02 ~ 12-03 合并 main 前 Windows 全量验证」节。

Linux、FreeBSD 与 macOS 的本轮环境记录在各章开头（§3、§4、§5）。

表中 2026-10-30 之前执行的条目仍写「CEF 142」，那是执行当时的清单默认版本；
当前默认已升到 156（升级验证见 §7 的「2026-10-30 CEF 156 升级」）。

MinGW 环境变量模板（每次新终端都要设置）：

```powershell
$env:MSYSTEM='MINGW64'
$env:PATH='E:\msys64\mingw64\bin;' + $env:PATH
$env:CC='E:\msys64\mingw64\bin\gcc.exe'
$env:CXX='E:\msys64\mingw64\bin\g++.exe'
```

独立 llvm-mingw 还需把 `E:\msys64\mingw64\bin` 放在 PATH 中提供 ninja/make，
`CC`/`CXX` 仍指向 llvm-mingw 的编译器。

## 1. Windows 构建矩阵

| 编号 | 工具链 | 架构/配置 | 关键开关 | 范围 | 命令示例 | 状态 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| W-B01 | MSVC | x64 / Debug | 默认（/MT、CEF 142、无 SDL） | 库 + 全部示例 | `python3 build/build.py build --config Debug` | 通过 | 861/861；过滤其他平台入口后增量构建为 21 次链接，新生成的 exe 均写入 `bin/.build-config/` |
| W-B02 | MSVC | x64 / Debug | `--cef-version 109` | 库 + 全部示例 | `... --config Debug --cef-version 109` | 通过 | 838/838，109 目标更少 |
| W-B03 | MSVC | x86 / Debug | 默认 | 库 + 全部示例 | `... --config Debug --arch x86` | 通过 | 861/861 |
| W-B04 | MSVC | x64 / Release | 默认 | 库 + 全部示例 | `... --config Release` | 通过 | 861/861 |
| W-B05 | MSVC | x86 / Release | 默认 | 库 + 全部示例 | `... --config Release --arch x86` | 通过 | 861/861 |
| W-B06 | MSVC | x64 / Release | `--cef-version 109` | 库 + 全部示例 | `... --config Release --cef-version 109` | 通过 | 537/537 |
| W-B07 | MSVC | x64 / Debug | `--md --sdl` | 库 + 全部示例 | `... --config Debug --md --sdl` | 通过 | 861/861；单配置生成器只构建/安装 Debug 版 SDL3（`/MDd`） |
| W-B08 | MSVC | x64 / Release | `--md` | 库 + 全部示例 | `... --config Release --md` | 通过 | 861/861（Skia 用 `.md` 变体） |
| W-B09 | MSVC | x64 / Release | `--sdl`（/MT） | 库 + 全部示例 | `... --config Release --sdl` | 通过 | 763/763，示例启动验证通过 |
| W-B10 | MSVC | x64 / Release | 关闭 CEF | 库 + 非 CEF 示例 | `... --config Release --cmake-arg=-DDUILIB_ENABLE_CEF=OFF` | 通过 | 328/328，21 个示例；缓存中残留的 cef/CefBrowser 已自动剔除 |
| W-B11 | MSVC | x64 / Debug | `--target duilib --no-examples --lang en` | 仅库 | `... --config Debug --target duilib --no-examples --lang en` | 通过 | 307/307，英文提示生效 |
| W-B12 | MSYS2 gcc | x64 / Release | 默认（CEF 不支持） | 库 + 非 CEF 示例 | `... --config Release --build-dir <临时目录>` | 通过 | 571/571 |
| W-B13 | llvm-mingw | x64 / Release | 默认 | 库 + 非 CEF 示例 | 同上，`CC/CXX` 指向独立 llvm-mingw | 通过 | 571/571，basic.exe 冒烟启动正常 |
| W-B14 | MSYS2 gcc | x64 / Release | `--sdl` | 库 + 非 CEF 示例 | `... --config Release --sdl` | 通过 | 571/571，SDL3 按 gcc 重建（CRT stamp 触发） |
| W-B15 | MSYS2 gcc | x64 / Release | `-DDUILIB_MINGW_STATIC=OFF` | 库 + 非 CEF 示例 | `... --config Release --cmake-arg=-DDUILIB_MINGW_STATIC=OFF --jobs 3` | 通过 | 571/571；objdump 确认示例依赖 libstdc++-6/libgcc_s_seh-1/libwinpthread-1.dll |
| W-B16 | MSYS2 gcc/llvm | x64 / Debug | 默认 | 库 | `... --config Debug --target duilib --no-examples` | 通过 | MINGW64 本轮实测 285/285（libduilib.a 333.2 MB）；UCRT64/CLANG64 历史通过；示例未复测 |
| W-B17 | MSYS2 MINGW32 | x86 / Release | 默认 | 库 + 示例 | — | 未测（不跟进） | 环境缺 gcc/make，且无跟进计划；编号保留备查 |
| W-B18 | MSVC | arm64 / Release | 默认 | 库 + 示例 | `... --arch arm64` | 通过 | 25/25 目标、21 个示例链接完成；`bin/*.exe` 23 个与 `lib/arm64/Release` 6 个库均为 PE `0xAA64`；Skia 由 `deps` 自动构建 `skia/out/llvm.arm64.release`；ARM64 无 WGL，Skia 渲染走 CPU（见本节修复） |
| W-B18b | MSVC | arm64 / Debug | 默认 | 库 + 示例 | `... --arch arm64 --config Debug` | 通过 | `deps` 自动构建 `skia/out/llvm.arm64.debug`（1078 目标，约 6 分钟）；802/802 目标、23 个示例链接完成；`bin/*.exe` 均为 `0xAA64`，嵌入清单为 `processorArchitecture="ARM64"`；`lib/arm64/Debug` 6 个库 409.4 MB（`duilib.lib` 254 MB） |
| W-B19 | MSVC | x64 / Debug | `--dry-run` | 仅打印命令 | `... --config Debug --dry-run` | 通过 | 不执行配置/编译，不输出“编译完成” |
| W-B20 | MSVC | x64 / Debug | 复用构建目录 | 有状态选项回归 | 先 `--no-examples --md --sdl`，再默认构建 | 通过 | 默认值显式传入，不继承旧选项 |
| W-B21 | MSVC | x64 / Debug | `--dll` | 库 + 全部示例 | `... build --dll --config Debug` | 通过 | 802/802；`bin/duilib_d.dll` 36,225,024 B；basic/ChildWindow 启动正常（窗口标题正确） |
| W-B22 | MSVC | x64 / Release | `--dll` | 库 + 全部示例 | `... build --dll --config Release` | 通过 | 24 个增量链接；`bin/duilib.dll` 13,598,720 B、`lib/x64/Release/duilib.lib` 导入库；basic/ChildWindow 启动正常 |
| W-B23 | MSVC | x86 / Debug | `--dll` | 库 + 全部示例 | `... build --dll --config Debug --arch x86` | 通过 | 日志含 `mt → dll` 自动清理；802/802；`bin/duilib32_d.dll` 29,417,472 B、`lib/x86/Debug/duilib.lib` 导入库；basic/ChildWindow 启动正常（Debug CRT 14.44 已在 SysWOW64） |
| W-B24 | MSVC | x86 / Release | `--dll` | 库 + 全部示例 | `... build --dll --config Release --arch x86` | 通过 | 802/802；`bin/duilib32.dll` 11,598,336 B、`lib/x86/Release/duilib.lib` 导入库；basic/ChildWindow 用 app-local CRT 启动正常 |
| W-B25 | MSVC | x64 / Debug ↔ Release | 静态 ↔ DLL 模式切换 | 模式切换自动清理 | 依次 `build --config Debug`、`build --dll --config Debug`、再静态 | 通过 | 日志含 `dll → mt`，构建树重建、`bin/duilib_d.dll` 删除、`duilib_dll.flag` 同步为 OFF；307/307 得到 `lib/x64/Debug/duilib.lib`（256,775,712 B 静态库）。反向 `mt → dll` 见 W-B23 |
| W-B26 | MSBuild | x64 / Release | `duilib_dll.flag` | duilib + 第三方 + wrapper | 先无 flag 构建 `build/duilib.sln`，再创建 flag 重建 | 通过 | 静态库 870,484,530 B；加 flag 后 6 个工程 `duilib_crt_mode.txt` 变为 `dll`，wrapper/109/第三方与 duilib 全部重编；无 LNK4098/LNK2038；`bin/duilib.dll` 17,366,016 B，导入 `turbojpeg.dll`、`MSVCP140.dll`、`libcef.dll`，导入库 4,349,026 B，`bin/turbojpeg.dll` 自动复制 |
| W-B27 | MSBuild | arm64 / Release + Debug | VS 解决方案 ARM64 配置（4 个 `.sln` 及 30 个工程） | 库 + 23 个示例 | `msbuild build\duilib.sln /p:Configuration=Release /p:Platform=ARM64 /m`；`msbuild build\examples.sln /p:Configuration=Release /p:Platform=ARM64 /m:2`（Debug 相同） | 通过 | Release：`lib/arm64/Release` 7 个库（`duilib.lib` 828.5 MB，LTCG）、23 个示例全部链接；Debug：`lib/arm64/Debug` 7 个库、`bin/*_d.exe` 23 个；Release/Debug 共 46 个 exe 均 PE `0xAA64`、清单 `processorArchitecture="ARM64"`；4 个 `.sln` 的 ARM64 配置经 `ValidateSolutionConfiguration` 与映射检查（30/30、24/24、7/7、5/5）；`duilib_no_cef.sln` / `examples_no_cef.sln` 的 Release/Debug 也已实际编译通过，各 19 个示例 |
| W-B28 | MSVC | arm64 / Release + Debug | `--dll` | 库 + 全部示例 | `python3 build/build.py --arch arm64 --dll`（Debug 加 `--config Debug`） | 通过 | `deps` 自动构建 `llvm.arm64.release.md` / `debug.mdd`；`bin/duilib.dll` 9.9 MB、`duilib_d.dll` 36 MB 均为 PE `0xAA64`；导入库 4.15 / 4.17 MB；46 个 exe 全 `0xAA64` |
| W-B29 | MSBuild | arm64 / Release + Debug | `duilib_dll.flag` | duilib + 第三方 + wrapper | 创建 `msvc/PropertySheets/duilib_dll.flag` 后 `msbuild build\duilib.sln /p:Configuration=Release /p:Platform=ARM64 /m:2`（Debug 同） | 通过 | Release `bin/duilib.dll` 17.3 MB（LTCG）、Debug `bin/duilib_d.dll` 27.3 MB，均为 PE `0xAA64`；导入库 `lib/arm64/<Config>/duilib.lib` 4.15 / 4.17 MB；Debug 首次因 E: 盘写满报 `C2471`/`FTK1005`，清理中间产物与 PDB 后重跑 0 error；flag 已删除 |
| W-B30 | MSVC | x86 / Release | `--sdl` | 库 + 全部示例 | `python3 build/build.py build --config Release --arch x86 --sdl` | 通过 | 786/786；Skia 用 `llvm.x86.release`；SDL3 按 x86 重建并安装到 `../SDL3`（stamp 含架构，x64 下次 `--sdl` 会自动重建）；`bin/` 23 个示例均为 PE `0x014C` |
| W-B31 | MSVC | x64 / Release | VS 2022 ↔ VS 2026 | 切换编译器自动清理 | `--vs-version 17 build --no-deps --target duilib`，再用默认（VS 2026）`build --no-deps` | 通过 | 2026-10-31 双 VS 环境；切换提示 `18\...\14.51.36231 → 2022\...\14.44.35207`，清理 51 项（`lib/` + `bin/` 的 exe/pdb/ilk），307/307，`lib/x64/Release/duilib.lib` 103,927,852 B；切回后清理 1 项、806/806，`lib/` 6 个库与 `bin/` 23 个 exe 均为 VS 2026 产物；`bin/resources/`、`resources.zip`、`libcef_win*`、缓存目录与 `WebView2Loader.dll` 全程保留 |

构建矩阵执行要点：

- 在同一个 `out/<arch>/<Config>` 中切换工具链（MSVC ↔ MinGW，或 VS 2022 ↔ VS 2026）时，
  `build.py` 会清空该构建目录，并删除 `lib/`、`build/build_temp` 与 `bin/` 中的旧编译器
  产物（`bin/` 的运行时资源保留，见 W-B31）。切换**架构**仍需手工清理 `bin/` 中另一种
  架构的 exe/dll，否则打包会报混合架构。
- 手工清理 `bin/` 时只删 `*.exe`、`*.dll` 与 `.build-config/` 目录（升级前旧构建
  可能在根目录留下 `*.build-config` 文件，一并删除）；**`bin/resources.zip` 是仓库
  跟踪的 748 字节占位文件**（示例 `.rc` 通过 `IDR_THEME THEME "..\..\bin\resources.zip"`
  内嵌引用），误删会导致 windres 报 `can't open file '..\..\bin\resources.zip'`，
  需 `git checkout -- bin/resources.zip` 恢复。
- `--md`、`--sdl`、`--no-examples`、`--cef-version` 等是有状态选项，`build.py` 每次都会
  显式传入解析后的值；直接调用 `cmake` 复用目录时才需要手工清缓存。
- `--dll`（Windows MSVC）隐含 `--md`；`build.py` 会自动准备 Skia 的 `.md`
  （Release）/.mdd（Debug）变体，无需手工转运行库。SDL 在 Windows 上默认关闭，
  `--dll` 也不自动开启；关闭时 `deps` 不下载 SDL 源码、不构建 SDL3，需要时显式
  `--sdl`。
- Windows 下 SDL3 按“架构 × 配置 × 运行库”安装到 `<deps-root>/SDL3/<变体>`
  （如 `msvc.x64.debug`、`msvc.x64.release.md`；MinGW 复用 Skia 的 release 变体名，
  Debug/Release 共用一份）。表中历史条目（如 W-B07、W-B30）记录的“安装到 `../SDL3`”
  属于旧布局；回归时 `doctor --sdl` 会按变体前缀逐配置检查，缺失时回退单前缀并告警
  （回退可能触发 LNK2038，建议先跑 `deps --force` 生成变体）。
- 本轮 DLL 回归结束后恢复静态基线：删除 `msvc/PropertySheets/duilib_dll.flag`、
  `bin/duilib*.dll` 及对应 `.pdb/.ilk`，并用测试前备份覆盖
  `lib/x64/Release`、`lib/x86/Release`、`lib/x86/Debug`；随后
  `python3 build/build.py build --config Debug` 重新链接 x64 Debug 静态示例
  （basic/ChildWindow 启动正常，`bin/` 中无 `duilib*.dll`）。
- 静态 ↔ DLL 模式切换时，`build.py` 读取 `out/<arch>/<Config>/.duilib-build-mode`，
  模式变化会删除整个构建树（含 `libcef_dll_wrapper` 旧 `.obj`）并重新配置；
  DLL → 静态还会清理 `bin/duilib*.dll`。MSBuild 侧对应
  `$(IntDir)duilib_crt_mode.txt`（内容为 `<PlatformToolset>/<static|dll>`），
  切换 `duilib_dll.flag` 或 VS 版本后会自动删除旧 `.obj/.pch`，不必手工清理 `build_temp`。
- MinGW Debug 示例单个体积约 200–280 MB，全部示例约 10 GB；日常回归优先用 Release。
- MinGW 编译/链接内存不足时用 `--jobs 2` 或 `--jobs 3`，默认并行度可能触发
  `cc1plus/ld out of memory`。
- `DUILIB_MINGW_STATIC=OFF` 时示例依赖 `libstdc++-6.dll`、`libgcc_s_seh-1.dll`
  （x86 为 `libgcc_s_dw2-1.dll`）、`libwinpthread-1.dll`，构建不会自动复制到 `bin/`。

## 2. Windows 打包矩阵

打包前置：确认 `lib/<arch>/<Config>` 只有一种工具链的库（MSVC `.lib` 或 MinGW `.a`），
`bin/` 中只有目标架构的示例（Windows 各架构共用 `bin/`）。

| 编号 | 内容组合 | 命令示例 | 结果（条目 / 大小） | 状态 |
| :--- | :--- | :--- | :--- | :--- |
| W-P01 | x64 Debug + 示例 + CEF 142 | `python3 build/build.py pack --config Debug --with-examples --with-cef` | 1316 / 412.3 MB | 通过 |
| W-P02 | x64 Debug + 示例 + CEF 109 | `... --config Debug --with-examples --with-cef --cef-version 109` | 1134 / 373.5 MB | 通过 |
| W-P03 | x86 Debug + 示例 + CEF 142 | `... --config Debug --arch x86 --with-examples --with-cef` | 1314 / 368.1 MB | 通过 |
| W-P04 | x64 Release + 示例 + CEF 142 | `... --config Release --with-examples --with-cef` | 1318 / 328.2 MB | 通过（含 C10） |
| W-P05 | x86 Release + 示例 + CEF 142 | `... --config Release --arch x86 --with-examples --with-cef` | 1314 / 287.8 MB | 通过 |
| W-P06 | x64 Release + 示例 + CEF 109 | `... --config Release --with-examples --with-cef --cef-version 109` | 1134 / 280.8 MB | 通过 |
| W-P07 | x64 Debug + 示例 + SDL + MD | `... --config Debug --msvc-runtime md --with-examples --with-sdl --with-cef` | 1396 / 416.5 MB | 通过 |
| W-P08 | x64 Release + 示例 + MD | `... --config Release --msvc-runtime md --with-examples --with-cef` | 1316 / 304.2 MB | 通过 |
| W-P09 | x64 Release + 示例 + SDL | `... --config Release --with-examples --with-sdl --with-cef` | 1398 / 352.9 MB | 通过（含 C10） |
| W-P10 | x64 Release + 示例，无 CEF | `... --config Release --with-examples` | 764 / 121.8 MB | 通过（含 C10） |
| W-P11 | x64 Debug，仅库无示例 | `... --config Debug` | 546 / 63.5 MB | 通过 |
| W-P12 | MinGW gcc Release + 示例（无 CEF） | `... --config Release --with-examples` | 757 / 208.2 MB | 通过 |
| W-P13 | llvm-mingw Release + 示例（无 CEF） | 同上（MinGW 环境） | 757 / 147.0 MB | 通过 |
| W-P14 | MinGW gcc Release + 示例 + SDL（无 CEF） | `... --config Release --with-examples --with-sdl` | 837 / 243.0 MB | 通过 |
| W-P15 | MinGW 动态链接 Release + 示例（无 CEF） | `... --config Release --with-examples`（源码关闭静态链接） | 757 / 195.4 MB | 通过，有限制 |
| W-P16 | x64 Debug，zip / tgz / tar.bz2 | `pack.py --config Debug --format zip\|tgz\|tarbz2` | 546 / 63.5 MB 各一份 | 通过 |
| W-P17 | 显式 MSVC 运行库 MT / MD | `pack.py --msvc-runtime mt` / `md` | 元数据与库一致 | 通过 |
| W-P18 | x64 Debug DLL + 示例 + SDL + CEF | `pack.py --config Debug --with-examples --with-sdl --with-cef` | 1398 / 219.6 MB | 通过（含 C10） |
| W-P19 | x64 Release DLL + 示例 + SDL + CEF | `pack.py --config Release --with-examples --with-sdl --with-cef` | 1398 / 210.1 MB | 通过（含 C10） |
| W-P20 | x86 Debug DLL + 示例 + SDL + CEF | `pack.py --config Debug --arch x86 --with-examples --with-sdl --with-cef` | 1394 / 191.6 MB | 通过 |
| W-P21 | x86 Release DLL + 示例 + SDL + CEF | `pack.py --config Release --arch x86 --with-examples --with-sdl --with-cef` | 1394 / 183.4 MB | 通过 |
| W-P22 | MSBuild DLL（动态 turbojpeg，无 SDL） | MSBuild 构建后 `pack.py --config Release`（不加 `--with-sdl`） | 1099 / 200.2 MB | 通过 | 包名 `win-x64-cef-dll`；`JPEG=1`、`SDL3=0`；含 `bin/duilib.dll` + `bin/turbojpeg.dll`，无 `turbojpeg-static.lib`；`--verify` 与 SDK 测试（PASS=15 FAIL=0 SKIP=4）通过；修复 P04/C02 对 DLL 包 `HAS_JPEG` 的误判 |
| W-P23 | arm64 Release + 示例（无 CEF） | `pack.py --arch arm64 --with-examples` | 760 / 109.0 MB | 通过 | `--verify` 760 条目全匹配；SDK 测试 PASS=14 FAIL=0 SKIP=5（C01 配置/编译/链接通过，因本机 x64 无法运行 arm64 程序而 SKIP） |
| W-P24 | arm64 Release + 示例 + CEF 142 | `pack.py --arch arm64 --with-examples --with-cef` | 1314 / 311.7 MB | 通过 | CEF 开发文件 288 项 + 运行时 238 项；包内 `bin/libcef_win/arm64/libcef.dll` 为 PE `0xAA64`，三份 manifest 齐全；`--verify` 1314 条目全匹配；SDK 测试 PASS=14 FAIL=0 SKIP=5 |
| W-P25 | arm64 Release + 示例 + CEF 109 | `pack.py --arch arm64 --with-examples --with-cef --cef-version 109` | 1131 / 252.1 MB | 通过 | 包内 `bin/libcef_win_109/arm64/libcef.dll` 为 `0xAA64`（165.5 MB）；开发库仅 `lib/libcef_dll_wrapper_109.lib`（119.2 MB），无 142 混入；`--verify` 1131 条目全匹配；SDK 测试 PASS=14 FAIL=0 SKIP=5（C01 按架构 SKIP）；WebView2 无 arm64 loader，按预期跳过 |
| W-P26 | arm64 Debug + 示例 + CEF 142 | `pack.py --arch arm64 --config Debug --with-examples --with-cef` | 1314 / 394.5 MB | 通过 | Skia 目录 `llvm.arm64.debug`；CEF 288 + 运行时 238；`--verify` 1314 条目全匹配；SDK 测试 PASS=14 FAIL=0 SKIP=5（C01 按架构 SKIP）；WebView2 无 arm64 loader，按预期跳过 |
| W-P27 | x86 Release + 示例 + SDL（无 CEF） | `pack.py --config Release --arch x86 --with-examples --with-sdl` | 844 / 128.2 MB | 通过（含 C10） | 2026-10-29 补齐 x86 SDL 组合：SDL3 79 项、21 个示例、Skia `llvm.x86.release`；`--verify` 844 条目 SHA 全匹配；`sdk_package_test.py --run-examples` PASS=16 FAIL=0 SKIP=3（C10 通过，C02/C06/C11 按平台跳过）；未加 `--with-cef`，包内 CEF 库与 `cef.exe`/`CefBrowser.exe` 按预期跳过 |

打包专项说明：

- W-P15：关闭静态链接后示例依赖 MinGW 运行库，当前构建与打包不会自动收集这些 DLL；
  分发前需手工复制到 exe 同级。包内 README 已提示。
- W-P18 ~ W-P21：DLL 包由 `build.py build --dll`（CMake `DUILIB_DLL=ON`）产物打出，
  不再依赖历史/外部 DLL 包。包名带 `-dll`，元数据 `IS_DLL=1`、`MSVC_RUNTIME=MD`，
  `lib/` 只要求 `duilib.lib` 导入库。`pack.py` 通过 duilib DLL 导出表判断 SDL
  支持，DLL 以 SDL 编译时必须加 `--with-sdl`，否则直接报错（避免下游
  `DUILIB_SDL=0` 与 DLL 的 Control/WindowBase 类布局不一致）。
- W-P18 ~ W-P21 四个 DLL 包均已通过 `pack.py --verify` 与 `sdk_package_test.py`
  （PASS=15 FAIL=0 SKIP=4：C02 覆盖 DLL 消费者，C01/C06/C11 按平台或参数跳过）。
  其中 x64 的 W-P18/W-P19 已于 2026-10-29 追加执行 C10（`--run-examples`）并通过；
  x86 的 W-P20/W-P21 未执行 C10（本轮不带 `--run-examples`）。
  x86 消费者使用 `/MD` 时由测试脚本把 VS 2022 运行库复制到 exe 同级，
  避免本机 `SysWOW64` 旧 `msvcp140.dll`（14.29）导致崩溃。
- DLL 包的 JPEG 规则：CMake 构建当前不启用 libjpeg-turbo，包内 `JPEG=0`；
  MSBuild 构建默认启用，DLL 模式随包 `bin/turbojpeg.dll`（导入库
  `turbojpeg.lib`），`pack.py` 只在 duilib DLL 实际引用 `turbojpeg.dll` 时收集，
  不会再收集按 `/MT` 构建的 `turbojpeg-static.lib`。
- DLL 包的 SDL3/Skia 已静态链接进 `duilib.dll`；包内 SDL3 头文件与库只用于
  下游编译宏与（静态模式）链接，DLL 消费者只需链接 `duilib.lib`。
- `--with-examples` 未加 `--with-cef` 时会跳过 `cef.exe`/`CefBrowser.exe`，避免包内
  留下必然启动失败的二进制。
- Windows 示例包的**包内启动冒烟（C10）**：2026-10-29 首次执行并覆盖 6 个示例包，
  全部为 `[PASS] C10 examples.smoke`（`bin/basic.exe` 启动 3 秒后仍在运行）：
  - x64 Release + CEF：`nim_duilib-1.0.2026.1023-win-x64-cef-examples.zip`
    （1318 条目 / 328.2 MB，`--verify` 全匹配）；
  - x64 Release + SDL + CEF：`...-win-x64-sdl-cef-examples.zip`
    （1398 条目 / 352.9 MB，`--verify` 全匹配）；
  - x64 Release 无 CEF：`...-win-x64-examples.zip`
    （764 条目 / 121.8 MB，`--verify` 全匹配）；
  - x64 Release DLL + SDL + CEF：`...-win-x64-sdl-cef-examples-dll.zip`
    （1398 条目 / 210.1 MB，`duilib.dll` 13,602,816 B，`--verify` 全匹配）；
  - x64 Debug DLL + SDL + CEF：`...-win-x64-sdl-cef-examples-dll-debug.zip`
    （1398 条目 / 219.6 MB，`duilib_d.dll` 36,236,800 B，`--verify` 全匹配）；
  - x86 Release + SDL（无 CEF，W-P27）：`nim_duilib-1.0.2026.1023-win-x86-sdl-examples.zip`
    （844 条目 / 128.2 MB，SDL3 79 项 + 21 个示例，`--verify` 全匹配，SDK 测试 PASS=16）。
  均以 `sdk_package_test.py --scenarios C10 --run-examples` 执行（PASS=1 / FAIL=0 / SKIP=0）。
- 包内条目数较本表历史值 +2：2026-10-29 起 `docs/Deployment*.md` 随包收录，
  同一组合的文档条目从 32 增至 34。
- 包名模式：`nim_duilib-<版本>-win-<arch>[-sdl][-cef|-cef109]-examples[-dll][-debug].zip`。

## 3. Linux 构建与打包矩阵

Unix 平台一次只构建一个配置，库输出到 `lib/<Config>`；`--md` 仅 MSVC 有效。

本轮环境：Linux x64（VMware 虚拟机）、CMake 3.31、Ninja、gcc（另验证 clang）；
`/tmp` 为 1.9 GiB tmpfs 且已写满，包测试改将临时目录放到 `--out-dir` 下（见 §7 修复表）。

2026-10-28 Linux 虚拟机复测：Release/Debug 构建、6 个出包、8 次包测试（含两次
`--run-examples`），以及 `build.py doctor/test`、`test_build.py`、`test_pack.py`、
`test_sdk_package.py`、`test_autotest.py`、`autotest.py` 全部通过（命令见 3.3）。

### 3.1 构建

| 编号 | 平台 / 工具链 | 架构/配置 | 关键开关 | 命令示例 | 状态 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| L-B01 | Linux gcc | x64 / Release | 默认（SDL 默认开启） | `python3 build/build.py --config Release` | 通过 | 2026-10-28 虚拟机；`python3 build/build.py` 同义 |
| L-B02 | Linux clang | x64 / Release | 默认 | `CC=clang CXX=clang++ python3 build/build.py` | 通过 | 2026-10-28 虚拟机；仅验证构建，未做 clang 出包与包测试（预检与 Skia 工具链优先 clang） |
| L-B03 | Linux | x64 / Debug | 默认 | `python3 build/build.py --config Debug` | 通过 | 2026-10-28 虚拟机；切换配置后重新链接 |
| L-B04 | Linux | arm64 / Release | 默认 | `--arch arm64` | 不安排 | 无 arm64 真机（2026-10-28 决策：arm64 只测 Windows） |
| L-B05 | Linux | x64 / Release | `--with-cef` 打包 | `pack --with-examples --with-cef` | 通过 | 2026-10-28 虚拟机；CEF 示例包生成并通过包测试 |
| L-B06 | Linux | x64 / Release | 运行验证 | 解包运行示例（C10） | 通过 | `--run-examples` 启动 `bin/basic` 3 秒后仍在运行 |

### 3.2 打包与包测试

包名统一为 `nim_duilib-1.0.2026.1023-linux-x64[-examples[-cef]][-debug].tar.gz`；
所有包测试都带 `--out-dir ./temp`（系统 `/tmp` 空间不足时的显式落盘位置）。

| 编号 | 包 | 生成命令 | 包测试 | 状态 |
| :--- | :--- | :--- | :--- | :--- |
| L-P01 | Release 仅库 | `python3 build/pack.py` | `--package ...-linux-x64.tar.gz` | 通过 |
| L-P02 | Release 示例 | `python3 build/pack.py --with-examples` | `--package ...-linux-x64-examples.tar.gz` | 通过 |
| L-P03 | Release CEF 示例 | `python3 build/pack.py --with-examples --with-cef` | `--package ...-linux-x64-cef-examples.tar.gz` | 通过 |
| L-P04 | Debug 仅库 | `python3 build/pack.py --config Debug` | `--package ...-linux-x64-debug.tar.gz` | 通过 |
| L-P05 | Debug 示例 | `python3 build/pack.py --config Debug --with-examples` | `--package ...-linux-x64-examples-debug.tar.gz` | 通过 |
| L-P06 | Debug CEF 示例 | `python3 build/pack.py --config Debug --with-examples --with-cef` | `--package ...-linux-x64-cef-examples-debug.tar.gz` | 通过 |
| L-T01 | Release 示例 + 启动示例 | — | `--package ...-linux-x64-examples.tar.gz --run-examples` | 通过：C10 `examples.smoke` |
| L-T02 | Debug 示例 + 启动示例 | — | `--package ...-linux-x64-examples-debug.tar.gz --run-examples` | 通过：C10 `examples.smoke` |

Linux 上 C02（DLL）、C04（架构）、C05/C06（MSVC 工具链）、C11（macOS Bundle）按平台
SKIP，属预期。

### 3.3 2026-10-28 Linux 虚拟机复测命令（全部通过）

| 序号 | 命令 | 覆盖 |
| ---: | :--- | :--- |
| 1 | `python3 build/build.py doctor` | 工具链 / 依赖 / 预检 |
| 2 | `python3 build/build.py test` | 构建与打包脚本单元测试 |
| 3 | `python3 build/testing/test_build.py` | 构建脚本测试 |
| 4 | `python3 build/build.py` | Release 全量构建（L-B01） |
| 5 | `python3 build/pack.py` | Release 仅库出包（L-P01） |
| 6 | `python3 build/pack.py --with-examples` | Release 示例出包（L-P02） |
| 7 | `python3 build/pack.py --with-examples --with-cef` | Release CEF 示例出包（L-P03、L-B05） |
| 8 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-linux-x64.tar.gz --out-dir ./temp` | L-P01 |
| 9 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-linux-x64-examples.tar.gz --out-dir ./temp` | L-P02 |
| 10 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-linux-x64-cef-examples.tar.gz --out-dir ./temp` | L-P03 |
| 11 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-linux-x64-examples.tar.gz --run-examples --out-dir ./temp` | L-T01（C10） |
| 12 | `python3 build/build.py --config Debug` | Debug 全量构建（L-B03） |
| 13 | `python3 build/pack.py --config Debug` | Debug 仅库出包（L-P04） |
| 14 | `python3 build/pack.py --config Debug --with-examples` | Debug 示例出包（L-P05） |
| 15 | `python3 build/pack.py --config Debug --with-examples --with-cef` | Debug CEF 示例出包（L-P06） |
| 16 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-linux-x64-debug.tar.gz --out-dir ./temp` | L-P04 |
| 17 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-linux-x64-examples-debug.tar.gz --out-dir ./temp` | L-P05 |
| 18 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-linux-x64-cef-examples-debug.tar.gz --out-dir ./temp` | L-P06 |
| 19 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-linux-x64-examples-debug.tar.gz --run-examples --out-dir ./temp` | L-T02（C10） |
| 20 | `python3 build/testing/test_pack.py` | 打包脚本测试 |
| 21 | `python3 build/testing/test_sdk_package.py` | 包测试脚本测试 |
| 22 | `python3 build/testing/test_autotest.py` | 自动化脚本测试 |
| 23 | `python3 build/testing/autotest.py` | 自动化（默认 `unit` 预设） |
| 24 | `CC=clang CXX=clang++ python3 build/build.py` | clang Release 构建（L-B02） |

复测结论：上述命令全部通过，无遗留问题。`--out-dir ./temp` 是必要的：该机 `/tmp` 为
1.9 GiB tmpfs 且已写满，旧版脚本会把编译器临时文件写到 `/tmp`，导致 C01/C03 误报
「C++ 编译器不可用」；当前版本已把 `TMPDIR` 指到输出目录下（见 §7 修复表）。

## 4. FreeBSD 构建与打包矩阵

FreeBSD 复用 Linux/X11 分支；一次只构建一个配置，库输出到 `lib/<Config>`。
不支持 CEF，`--with-cef` 直接报错。

本轮环境：FreeBSD x64 虚拟机、系统 clang、cmake、ninja、`python3`；Skia 为
`llvm.x64.release`（Unix 侧只构建一份 release 版，Debug 构建共用）。

2026-10-29 FreeBSD 虚拟机复测：Release/Debug 构建、4 个出包、4 次包测试（含两次
`--run-examples`），以及 `build.py doctor/test`、`test_build.py`、`test_pack.py`、
`test_sdk_package.py`、`test_autotest.py`、`autotest.py` 全部通过（命令见 4.3）；
`pack.py --with-cef` 按预期报错（CEF 不支持 FreeBSD）。

### 4.1 构建

| 编号 | 架构/配置 | 关键开关 | 命令示例 | 状态 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| F-B01 | x64 / Release | 默认（SDL 默认开启） | `python3 build/build.py --config Release` | 通过 | 2026-10-29 虚拟机；`python3 build/build.py` 同义 |
| F-B02 | x64 / Debug | 默认 | `--config Debug` | 通过 | 2026-10-29 虚拟机；切换配置后重新链接 |
| F-B03 | x64 / Release | `--with-cef` | `python3 build/pack.py --with-cef` | 通过（负向） | 按预期报错：FreeBSD 上游无 Chromium 构建，不支持 CEF |
| F-B04 | x64 / Release + Debug | 运行验证 | 解包运行示例（C10） | 通过 | `--run-examples` 启动 `bin/basic` 3 秒后仍在运行 |

### 4.2 打包与包测试

包名统一为 `nim_duilib-1.0.2026.1023-freebsd-x64[-examples][-debug].tar.gz`；
包测试均带 `--out-dir ./temp`（与 Linux 相同的显式落盘位置）。

| 编号 | 包 | 生成命令 | 包测试 | 状态 |
| :--- | :--- | :--- | :--- | :--- |
| F-P01 | Release 仅库 | `python3 build/pack.py` | `--package ...-freebsd-x64.tar.gz` | 通过 |
| F-P02 | Release 示例 | `python3 build/pack.py --with-examples` | `--package ...-freebsd-x64-examples.tar.gz` | 通过 |
| F-P03 | Debug 仅库 | `python3 build/pack.py --config Debug` | `--package ...-freebsd-x64-debug.tar.gz` | 通过 |
| F-P04 | Debug 示例 | `python3 build/pack.py --config Debug --with-examples` | `--package ...-freebsd-x64-examples-debug.tar.gz` | 通过 |
| F-T01 | Release 示例 + 启动示例 | — | `--package ...-freebsd-x64-examples.tar.gz --run-examples` | 通过：C10 `examples.smoke` |
| F-T02 | Debug 示例 + 启动示例 | — | `--package ...-freebsd-x64-examples-debug.tar.gz --run-examples` | 通过：C10 `examples.smoke` |

FreeBSD 上 C02（DLL）、C04（架构）、C05/C06（MSVC 工具链）与 C11（macOS Bundle）
按平台 SKIP，与 Linux 一致，属预期；此前 FreeBSD 无 CEF，CEF 相关用例同样跳过。

### 4.3 2026-10-29 FreeBSD 虚拟机复测命令（全部通过）

| 序号 | 命令 | 覆盖 |
| ---: | :--- | :--- |
| 1 | `python3 build/build.py doctor` | 工具链 / 依赖 / 预检 |
| 2 | `python3 build/build.py test` | 构建与打包脚本单元测试 |
| 3 | `python3 build/testing/test_build.py` | 构建脚本测试 |
| 4 | `python3 build/build.py` | Release 全量构建（F-B01） |
| 5 | `python3 build/pack.py` | Release 仅库出包（F-P01） |
| 6 | `python3 build/pack.py --with-examples` | Release 示例出包（F-P02） |
| 7 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-freebsd-x64.tar.gz --out-dir ./temp` | F-P01 |
| 8 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-freebsd-x64-examples.tar.gz --run-examples --out-dir ./temp` | F-P02 + F-T01（C10） |
| 9 | `python3 build/build.py --config Debug` | Debug 全量构建（F-B02） |
| 10 | `python3 build/pack.py --config Debug` | Debug 仅库出包（F-P03） |
| 11 | `python3 build/pack.py --config Debug --with-examples` | Debug 示例出包（F-P04） |
| 12 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-freebsd-x64-debug.tar.gz --out-dir ./temp` | F-P03 |
| 13 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-freebsd-x64-examples-debug.tar.gz --run-examples --out-dir ./temp` | F-P04 + F-T02（C10） |
| 14 | `python3 build/testing/test_pack.py` | 打包脚本测试 |
| 15 | `python3 build/testing/test_sdk_package.py` | 包测试脚本测试 |
| 16 | `python3 build/testing/test_autotest.py` | 自动化脚本测试 |
| 17 | `python3 build/testing/autotest.py` | 自动化（默认 `unit` 预设） |
| 18 | `python3 build/pack.py --with-cef` | 负向验证：报错退出（F-B03，预期结果） |

复测结论：Release/Debug 构建与 4 个包全部通过，两次 `--run-examples` 均输出
`[PASS] C10 examples.smoke`；`--with-cef` 报错属预期（FreeBSD 不支持 CEF），
不计为失败。该轮未发现遗留问题。

## 5. macOS 构建与打包矩阵

本轮环境：macOS x64、AppleClang 21、CMake 4.0.2、Ninja、Python 3.13.3；
Skia `llvm.x64.release`、SDL3 `main`、CEF 142/x64。

2026-10-28 macOS 真机复测：Release/Debug 构建、6 个出包、8 次包测试（含两次
`--run-examples`），以及 `build.py doctor/test`、`test_build.py`、`test_pack.py`、
`test_sdk_package.py`、`test_autotest.py`、`autotest.py` 全部通过；只改资源的增量同步
（M-B07）手测通过；arm64 按 2026-10-28 决策不安排（无 arm64 真机，只测 Windows）。

### 5.1 构建

| 编号 | 架构/配置 | 关键开关 | 命令示例 | 状态 | 备注 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| M-B01 | x64 / Release | 默认（CEF 142、SDL 默认开启） | `python3 build/build.py` | 通过 | 全量构建通过；`bin/` 示例与 `.app` 正常更新 |
| M-B02 | x64 / Debug | 默认 | `python3 build/build.py --config Debug` | 通过 | 全量构建通过；切换配置后示例重新链接 |
| M-B03 | arm64 / Release | 默认 | `--arch arm64` | 不安排 | 无 arm64 真机（2026-10-28 决策：arm64 只测 Windows） |
| M-B04 | x64 / Release | CEF 示例 / `.app` | 构建 `cef`、`CefBrowser` | 通过 | Helper/Framework/wrapper 正常，Bundle 随 `--with-cef` 进包 |
| M-B05 | x64 / Release ↔ Debug | 同一 `bin/` 切换配置 | 连续执行 `python3 build/build.py` 与 `--config Debug` | 通过 | 两次构建均通过，切换后示例重新链接；单元测试覆盖两个方向 |
| M-B06 | x64 / Release | 普通示例 `.app`（`basic` 默认开启） | `python3 build/build.py` 后检查 `bin/basic.app`（`Contents/Info.plist`、`Contents/Resources/duilib/resources` 只含按示例名自动推导的子集） | 通过 | macOS 真机：`.app` 生成正常、`Info.plist` 存在、Debug/Release 切换后首次启动不再崩溃。资源改由 `<目标>_bundle_resources` 每次构建同步（按内容比较），实现见 `cmake/duilib_copy_bundle_resources.cmake` |
| M-B07 | x64 / Release | 仅改资源、不改源码 | 修改/新增/删除 `bin/resources/themes/default/basic/*.xml` 后 `python3 build/build.py`，`open bin/basic.app` | 通过 | 真机手测通过：三种改动（改内容、删文件、加文件）后构建都会同步到 `basic.app`，启动即生效，不需要删 `.app` 或强制重链；日志出现 `Syncing duilib resources into basic.app`，有变化时再出现 `Bundle 资源已同步` |

### 5.2 打包与包测试

打包命令与 `build.py pack` 等价。6 个包随后都由 `sdk_package_test.py` 完成包级、
消费者与负向场景校验，全部通过。

| 编号 | 配置 / 内容 | 打包命令 | 包文件 | 状态 |
| :--- | :--- | :--- | :--- | :--- |
| M-P01 | Release，仅库 | `python3 build/pack.py` | `nim_duilib-1.0.2026.1023-macos-x64.tar.gz` | 通过 |
| M-P02 | Release，含示例，无 CEF | `python3 build/pack.py --with-examples` | `nim_duilib-1.0.2026.1023-macos-x64-examples.tar.gz` | 通过 |
| M-P03 | Release，含示例 + CEF | `python3 build/pack.py --with-examples --with-cef` | `nim_duilib-1.0.2026.1023-macos-x64-cef-examples.tar.gz` | 通过 |
| M-P04 | Debug，含示例，无 CEF | `python3 build/pack.py --config Debug --with-examples` | `nim_duilib-1.0.2026.1023-macos-x64-examples-debug.tar.gz` | 通过 |
| M-P05 | Debug，含示例 + CEF | `python3 build/pack.py --config Debug --with-examples --with-cef` | `nim_duilib-1.0.2026.1023-macos-x64-cef-examples-debug.tar.gz` | 通过 |
| M-P06 | Debug，仅库 | `python3 build/pack.py --config Debug` | `nim_duilib-1.0.2026.1023-macos-x64-debug.tar.gz` | 通过 |

包测试命令与结果：

| 编号 | 包 | 命令示例 | 状态 |
| :--- | :--- | :--- | :--- |
| M-T01 | Release 仅库 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64.tar.gz` | 通过 |
| M-T02 | Release 示例 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-examples.tar.gz` | 通过 |
| M-T03 | Release CEF 示例 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-cef-examples.tar.gz` | 通过 |
| M-T04 | Debug 仅库 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-debug.tar.gz` | 通过 |
| M-T05 | Debug 示例 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-examples-debug.tar.gz` | 通过 |
| M-T06 | Debug CEF 示例 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-cef-examples-debug.tar.gz` | 通过 |
| M-T07 | Release 示例 + 启动示例 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-examples.tar.gz --run-examples` | 通过 | C10 启动 `bin/basic.app/Contents/MacOS/basic` 3 秒后仍在运行（首次执行曾因解包丢可执行位失败，修复后通过，见 §7） |
| M-T08 | Debug 示例 + 启动示例 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-examples-debug.tar.gz --run-examples` | 通过 | 同上 |

### 5.3 2026-10-28 macOS 真机复测命令（全部通过）

按执行顺序，同一 `bin/`、`lib/` 上完成 Release → Debug 的构建、出包与包测试：

| 序号 | 命令 | 覆盖 |
| ---: | :--- | :--- |
| 1 | `python3 build/build.py doctor` | 工具链 / 依赖 / 预检 |
| 2 | `python3 build/build.py test` | 构建与打包脚本单元测试 |
| 3 | `python3 build/testing/test_build.py` | 构建脚本测试（含 `bin/.build-config/` 清理） |
| 4 | `python3 build/build.py` | Release 全量构建（含 `basic.app`、CEF `.app`） |
| 5 | `python3 build/pack.py` | Release 仅库出包（M-P01） |
| 6 | `python3 build/pack.py --with-examples` | Release 示例出包（M-P02） |
| 7 | `python3 build/pack.py --with-examples --with-cef` | Release CEF 示例出包（M-P03） |
| 8 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64.tar.gz` | M-T01 |
| 9 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-examples.tar.gz` | M-T02 |
| 10 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-cef-examples.tar.gz` | M-T03 |
| 11 | `python3 build/build.py --config Debug` | Debug 全量构建（切换配置，验证 Info.plist 保留与重链） |
| 12 | `python3 build/pack.py --config Debug` | Debug 仅库出包（M-P06） |
| 13 | `python3 build/pack.py --config Debug --with-examples` | Debug 示例出包（M-P04） |
| 14 | `python3 build/pack.py --config Debug --with-examples --with-cef` | Debug CEF 示例出包（M-P05） |
| 15 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-debug.tar.gz` | M-T04 |
| 16 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-examples-debug.tar.gz` | M-T05 |
| 17 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-cef-examples-debug.tar.gz` | M-T06 |
| 18 | `python3 build/testing/test_pack.py` | 打包脚本测试 |
| 19 | `python3 build/testing/test_sdk_package.py` | 包测试脚本测试 |
| 20 | `python3 build/testing/test_autotest.py` | 自动化脚本测试 |
| 21 | `python3 build/testing/autotest.py` | 自动化（默认 `unit` 预设） |
| 22 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-examples.tar.gz --run-examples` | M-T07（C10 启动示例） |
| 23 | `python3 build/testing/sdk_package_test.py --package dist/nim_duilib-1.0.2026.1023-macos-x64-examples-debug.tar.gz --run-examples` | M-T08（C10 启动示例，Debug） |

复测结论：上述命令全部通过，无遗留问题。`M-B07`（只改资源、不改源码）已手测通过
（修改、新增、删除 XML 三种改动均由每次构建同步进 `basic.app`）。`M-B03`（arm64）
按 2026-10-28 决策不安排（无 arm64 真机，arm64 只测 Windows）。

## 6. 跨平台通用命令矩阵

| 编号 | 命令 | 覆盖内容 | 状态 | 备注 |
| :--- | :--- | :--- | :--- | :--- |
| G-01 | `build.py doctor` | 工具链、版本清单、依赖目录、预检 | 通过 | Windows 本轮；Linux 2026-10-28 虚拟机通过；macOS 2026-10-28 真机通过；FreeBSD 2026-10-29 虚拟机通过 |
| G-02 | `build.py deps --offline` | 离线采纳已有 Skia/CEF/SDL3；本地源码不在清单 ref 上时先切到本地已有的提交 | 通过 | 不访问网络，stamp 校验；Windows 实测 SDL `main` ↔ `release-3.4.18` 双向切换均可用 |
| G-03 | `build.py clean` | 删除整个 `out/`；`--build-dir` 可只清理指定构建目录 | 通过 | dry-run 仅打印路径 |
| G-04 | `build.py clean --deps --dry-run` | 展示依赖清理范围 | 通过 | 不会删除源码克隆 |
| G-05 | `build.py build/pack/test --dry-run` | 只打印命令 | 通过 | build/clean 不再误报完成 |
| G-06 | `build.py test` | 构建/打包单元测试 | 通过 | 2026-11-01 Windows 复测：333 个用例通过（skipped=2，POSIX 权限位相关按平台跳过）；含 `test_cmake_scripts.py` 的 CMake 规则用例（Skia/SDL3 变体命名与候选回退、CMake 与 `pack.py` 口径一致性、CRT 推导、MSYS2 判定、依赖准备、多配置准备、计划模式（`deps --dry-run` 的 Skia/SDL3 命令与只读约束））与一次真实 configure 冒烟（PATH 无 cmake 时回退 `DUILIB_CMAKE_EXECUTABLE` / VS 自带 CMake）；macOS 2026-10-28 与 FreeBSD 2026-10-29 复测 `build.py test`、`test_build.py`、`test_pack.py`、`test_sdk_package.py`、`test_autotest.py` 均通过 |
| G-07 | 负向校验 | 混合库、架构不一致、CEF 版本不匹配、错误 ref/archive | 通过 | 均在配置/打包阶段明确报错 |

## 7. 当前测试进展（截至 2026-12-03）

| 范围 | 已完成 | 结果 |
| :--- | :--- | :--- |
| Windows P1（关键出包组合） | 7 / 7 | 全部通过 |
| Windows P2（参数分支与工程逻辑） | 9 / 9 | 全部通过 |
| Windows 自动测试 | 158 项 | 全部通过 |
| Windows VS 2022 ↔ VS 2026 编译器切换 | 2 次 | 通过（W-B31）：`out/`、`lib/`、`build/build_temp` 与 `bin/` 中的旧编译器产物自动清理，`bin/` 运行时资源保留 |
| Windows 全量复跑（2026-11-01） | 19 个构建组合 + 2 次自动测试 + 单元测试 | 全部通过；含 x86/arm64 Debug、CEF109 Debug、MinGW Release/Debug 与 `build.py test`（333 项，skipped=2），详见 2026-11-01 节 |
| **Windows 合并 main 前全量复跑（2026-12-02 ~ 12-03，两轮）** | **24 个 CMake 构建组合 + 9 次 MSBuild 构建 + 22 个包 + 400 项单元测试** | **全部通过**：x64/x86/arm64 静态与 DLL、静态/共享 SDL、CEF109、CEF 关闭、MD/MT、VS2022↔VS2026、MinGW SDL/动态链接、MSBuild x64 与 ARM64 静态/DLL；包 `--verify` 全匹配，SDK 测试 PASS=16 或 14、FAIL=0；详见「2026-12-02 ~ 12-03 合并 main 前 Windows 全量验证」与「2026-12-03 Windows 构建/打包矩阵补齐（第二轮）」两节 |
| Windows 示例启动（C10） | 6 次 | 通过（2026-10-29）：x64 Release 的 CEF、SDL、无 CEF 三包 + x64 Debug/Release 的 DLL 两包 + x86 Release SDL 包，均 `[PASS] C10 examples.smoke` |
| Linux x64 Release/Debug 构建 | 2 / 2 | 通过（含 CEF 示例，见 3.3） |
| Linux x64 clang 构建（Release） | 1 / 1 | 通过（`CC=clang CXX=clang++ python3 build/build.py`，仅构建，未出包） |
| Linux x64 出包 | 6 个包 | 全部通过（Release/Debug × 仅库/示例/CEF 示例） |
| Linux 包测试（`sdk_package_test.py`） | 8 / 8 | 全部通过（含 Release/Debug 示例包的 `--run-examples`，`--out-dir ./temp`） |
| Linux 脚本测试（`doctor`/`test`/`test_*`/`autotest`） | 7 项 | 全部通过（见 3.3） |
| Linux 示例启动/运行验证（`--run-examples`） | 2 次 | 通过：Release、Debug 示例包均 `[PASS] C10 examples.smoke`（L-T01/L-T02） |
| FreeBSD x64 Release/Debug 构建 | 2 / 2 | 通过（2026-10-29 虚拟机，命令见 4.3） |
| FreeBSD x64 出包 | 4 个包 | 全部通过（Release/Debug × 仅库/示例） |
| FreeBSD 包测试（`sdk_package_test.py`） | 4 / 4 | 全部通过（含 Release/Debug 示例包的 `--run-examples`，`--out-dir ./temp`） |
| FreeBSD 脚本测试（`doctor`/`test`/`test_*`/`autotest`） | 7 项 | 全部通过（见 4.3） |
| FreeBSD 示例启动（`--run-examples`） | 2 次 | 通过：Release、Debug 示例包均 `[PASS] C10 examples.smoke`（F-T01/F-T02） |
| FreeBSD CEF 负向验证 | 1 项 | `pack.py --with-cef` 按预期报错（不支持 CEF，F-B03） |
| macOS x64 Release/Debug 构建 | 2 / 2 | 全部通过（含 CEF `.app`，见 5.3） |
| macOS 普通示例 Bundle（`basic.app`） | 2 / 2 | Bundle 生成、`Info.plist` 保留、切换配置后首次启动正常（M-B06）；只改资源的增量同步手测通过，修改/新增/删除 XML 均生效（M-B07） |
| macOS x64 出包 | 6 个包 | 全部通过（Release/Debug × 仅库/示例/CEF 示例） |
| macOS 包测试（`sdk_package_test.py`） | 8 / 8 | 全部通过（含 Release/Debug 示例包的 `--run-examples`） |
| macOS 脚本测试（`doctor`/`test`/`test_*`/`autotest`） | 7 项 | 全部通过（见 5.3） |
| macOS 示例启动/运行验证（`--run-examples`） | 2 次 | 通过：Release、Debug 示例包均 `[PASS] C10 examples.smoke`（M-T07/M-T08） |
| arm64（仅 Windows） | 8 / 8 | Release/Debug 构建（W-B18/W-B18b）、DLL 模式（W-B28/W-B29）、VS 解决方案 ARM64（W-B27）、Release 无 CEF / CEF142 / CEF109 与 Debug CEF142 出包 + 包测试（W-P23/W-P24/W-P25/W-P26）均通过；示例启动未测（不跟进：无 Windows on ARM 设备）；Linux/macOS/FreeBSD 的 arm64 不安排（无真机） |

本轮验证过的代表性产物（中间包已清理，仅保留最终包）：

| 产物 | 条目 | 大小 |
| :--- | ---: | ---: |
| win-x64 Debug CEF 示例（最终保留） | 1316 | 420.2 MB |
| win-x64 Debug CEF109 示例 | 1134 | 373.5 MB |
| win-x86 Debug CEF 示例 | 1314 | 368.1 MB |
| win-x64 Release CEF 示例 | 1316 | 328.1 MB |
| win-x86 Release CEF 示例 | 1314 | 287.8 MB |
| win-x64 Release CEF109 示例 | 1134 | 280.8 MB |
| win-x64 Debug MD + SDL 示例 | 1396 | 421.1 MB |
| win-x64 Release MD 示例 | 1316 | 304.2 MB |
| win-x64 Release SDL 示例 | 1396 | 352.8 MB |
| win-x64 Release 无 CEF 示例 | 762 | 121.8 MB |
| win-x64 Debug 仅库 | 546 | 63.5 MB |
| win-x64 MinGW gcc Release 示例 | 757 | 214.6 MB |
| win-x64 llvm-mingw Release 示例 | 757 | 151.8 MB |
| win-x64 MinGW gcc Release SDL 示例 | 837 | 248.2 MB |
| win-x64 MinGW 动态链接 Release 示例 | 757 | 201.2 MB |
| win-arm64 Release 无 CEF 示例 | 760 | 109.0 MB |
| win-arm64 Release CEF 示例 | 1314 | 311.7 MB |
| win-arm64 Debug CEF 示例 | 1314 | 394.5 MB |

最终包位置：`E:\packtest\final\nim_duilib-1.0.2026.1023-win-x64-cef-examples-debug.zip`
（420.2 MB，1316 条目，`pack.py --verify` 全部匹配）。

2026-12-02 ~ 12-03 两轮复跑的 22 个包保留在仓库 `dist/`，名称/条目数/大小与
`--verify` 结果见「2026-12-02 ~ 12-03 合并 main 前 Windows 全量验证」节。

macOS x64 的 6 个包保留在仓库 `dist/`，包名与包测试结果见 5.2 节。

### 本轮发现与修复

| 问题 | 处理 |
| :--- | :--- |
| 复用 `out/<arch>/<Config>` 时 CMake 有状态选项残留（`--no-examples`、`--md`、`--sdl`、`--cef-version`） | 每次显式传入解析后的值，新增 3 项回归测试 |
| SDL3 构建目录被其他工具链/运行库使用后仍复用旧缓存（MinGW 下调用 `cl.exe`） | 按 `.duilib-sdl` stamp 校验 CRT，不一致时清空重建 |
| `build`/`clean` 的 `--dry-run` 仍打印“编译完成/已删除” | dry-run 下不再输出完成提示，新增 1 项测试 |
| MinGW 禁用静态链接后示例缺运行库 DLL | 已验证构建/打包，文档补充运行库清单；不由构建自动收集 |
| 切换 Debug/Release 后 Ninja 判定链接已最新，`bin/` 不更新 | `build.py` 链接前按 `bin/.build-config` 删除另一配置的示例及标记，强制重链；macOS 本轮 Release → Debug 实测通过，单元测试覆盖两个方向 |
| macOS 切换 Debug/Release 后，后编译的那一版首次启动崩溃（栈顶 `+[UNUserNotificationCenter currentNotificationCenter]` 断言） | 根因是跨配置清理整删 `.app`，丢掉 configure 阶段生成、链接阶段不重建的 `Contents/Info.plist`（缺 `CFBundleIdentifier`，LaunchServices 解析不到 bundle）。`build.py` 的清理改为对 `.app` 只删 `Contents/MacOS` 内容，保留 plist 与资源；macOS 真机 Release ↔ Debug 反复切换后启动正常，单元测试覆盖 |
| 只改资源、不改源码时 Bundle 内仍是旧资源（测试看不到修改） | 资源复制原先挂在 `POST_BUILD`，不重链就不执行。新增 `cmake/duilib_copy_bundle_resources.cmake`，由每次构建都运行的 `<目标>_bundle_resources` 目标调用：按 SHA256 比较、增量复制、删除清单外文件；普通示例与 CEF 示例共用 |
| 新增资源目标后 configure 报循环依赖（`<目标>_bundle_resources` ↔ `<目标>`） | 自定义目标的 `COMMAND` 中引用了 `$<TARGET_BUNDLE_DIR:${target}>`，目标相关生成表达式会隐式加一条依赖目标的边（CMP0112），与 `add_dependencies` 成环。改为字面路径 `${DUILIB_BIN_PATH}/<目标>.app/...`；CEF 分支本就是字面路径，无此问题 |
| macOS `--run-examples` 的 C10 报 `PermissionError: [Errno 13]`（`bin/basic.app/Contents/MacOS/basic`） | `sdk_package_test.py` 的 `extract_package` 用 `open(..., "wb")` 解包，权限固定 0644，Unix 上丢可执行位。tar 按 `member.mode`、zip 按 `external_attr >> 16` 恢复模式（Windows 跳过），新增 5 项单元测试（POSIX 分支用 mock 断言 `chmod` 参数） |
| Windows arm64 无法随包 CEF（`collect_cef()` 直接报错，`third_party_versions.json` 的 109 缺 `windows/arm64` 条目） | 上游已发布 Windows arm64 预编译包（142 与 109 都有），`pack.py` 现按 `lib/arm64` 收集 `libcef.lib`、按 `bin/libcef_win[_109]/arm64` 收集运行时；清单补 109 的 `windows/arm64` 归档；`test_pack.py` 由「拒绝」改为「收集」用例 |
| `doctor --arch arm64` 报 `Visual Studio C++ tools for arm64 are not installed`，但 VS 已装 ARM64 生成工具 | `vcvarsall.bat` 原先固定传 `arm64`，该参数要求 `Hostarm64` 原生工具集，x64 主机默认只装 `Hostx64\arm64`。改为按主机选择 `amd64_arm64` / `x86_arm64` / `arm64`（新增 `_vcvars_platform` 与 4 项单元测试）；`doctor --arch arm64` 复查通过（Ninja + VS + gn + curl 全 OK） |
| Windows arm64 链接失败：`SkCreateWGLContext`、`SkWGLExtensions::*` 共 5 个 LNK2019 | Skia 上游在 `_M_ARM64` 下把 `SkWGL_win.cpp` 整体排除，`GrGLMakeNativeInterface()` 返回 nullptr，ARM64 没有 WGL 后端。`SkGLWindowContext_Windows.cpp` 改用 `#if defined(DUILIB_BUILD_FOR_WIN) && !defined(_M_ARM64)`；`Render_Skia_Windows` 在 ARM64 的 `MakeGLForWin` 直接返回 nullptr，绘制固定走 CPU（`PaintAndSwapBuffers` 的 GL 分支同步排除），非 ARM64 行为不变 |
| arm64 示例链接命令嵌入的是 `duilib.x64.manifest` | `cmake/duilib_bin_windows.cmake` 原先只按 32/64 位选清单，ARM64 进程用 x64 清单无法启动；改为按 `DUILIB_TARGET_ARCH_RESOLVED` 优先匹配 `duilib.arm64.manifest`，`cmake/README*.md` 同步代码片段 |
| Ninja 交叉编译 arm64 时 `nim_duilibConfig.cmake` 把消费者判成 x64，C01/C03/C05 配置阶段报「SDK 架构为 arm64，当前工程为 x64」 | 单配置生成器下 `CMAKE_SYSTEM_PROCESSOR` 仍是主机架构；新增 `CMAKE_CXX_COMPILER_ARCHITECTURE_ID MATCHES "ARM64"` 回退分支，重打包后 C03/C05 转 PASS、C01 配置与编译通过 |
| x64 主机上 arm64 消费者运行失败（`OSError: [WinError 216]`），C01 被误判为 FAIL | 交叉编译产物无法在本机执行。`sdk_package_test.py` 新增 `_can_run_arch()`（x64 主机可经 WOW64 运行 x86，反之不可），配置/编译/链接通过后按架构 SKIP 并注明「运行验证需 arm64 环境」；新增 5 项单元测试 |
| Linux 上 C01/C03 报「C++ 编译器不可用」「配置失败原因不含 …」，日志为 `error closing ...s: 设备上没有空间` | `/tmp` 是小容量 tmpfs 且已写满，gcc 临时汇编文件写不进去，被误判成包/工具链问题。`sdk_package_test.py` 现在把 `TMPDIR`/`TEMP`/`TMP` 指到 `--out-dir/<NN>/work/tmp`；启动时按包大小估算空间并打印 `[WARN]`；新增 4 项单元测试 |

### 2026-10-28 VS 工程 ARM64 支持（已验证）

| 问题 | 处理 | 验证 |
| :--- | :--- | :--- |
| VS 解决方案只有 Win32/x64，无法在 VS 配置管理器里选 ARM64 | `CommonSettings.props` 把 `ARM64` 映射为 `arm64`（`OutDir` 与 CMake 共用 `lib/arm64/<Config>`），`CEFSettings`/`WebView2Settings`/`BinManifestSettings` 增加 ARM64 分支，`BinOutSettings`/`DuilibSettings` 增加 ARM64 输出目录与 `_d` 名称，`SDLSettings`/`LibPagSettings` 在 ARM64 强制关闭（无预编译库）；30 个 `.vcxproj` 复制 x64 配置为 `Debug|ARM64`/`Release|ARM64`（`/machine:x64`→`/machine:arm64`），4 个 `.sln` 补平台与工程映射；`SkGLWindowContext_Windows.cpp` 在 ARM64 下 `ExcludedFromBuild`（无 WGL） | 4 个 `.sln` 的 Release/Debug ARM64 均通过 `ValidateSolutionConfiguration`，映射 30/30、24/24、7/7、5/5 无缺失；Release/Debug 各 23 个示例与 7 个库构建成功，46 个 exe 均 PE `0xAA64`、清单 `processorArchitecture="ARM64"`；`duilib_no_cef.sln` / `examples_no_cef.sln` 的 ARM64 Release/Debug 也实际编译通过（各 19 个示例） |
| ARM64 链接 `duilib-webp.lib` 报 7 个 `*NEON` 符号 LNK2001（`VP8DspInitNEON`、`WebPInitUpsamplersNEON` 等） | libwebp 在 `_M_ARM64` 下定义 `WEBP_HAVE_NEON`，而 VCXPROJ 只列了 SSE/AVX 源；补入 `src\dsp\alpha_processing_neon.c`、`dec_neon.c`、`filters_neon.c`、`lossless_neon.c`、`rescaler_neon.c`、`upsampling_neon.c`、`yuv_neon.c`（非 NEON 平台由 `WEBP_DSP_INIT_STUB` 生成空实现，可无条件列出） | `examples.sln` ARM64 Release 不再出现该 LNK2001 |
| `examples.sln` 链接 `cef.exe`/`CefBrowser.exe` 报 20 个 `cef_v8value_*`、`cef_create_context_shared` 等 LNK2001 | 解决方案把 `libcef_dll_wrapper_109` 声明为 `cef`/`duilib`/`CefBrowser` 的工程依赖，sln 构建会把依赖工程的输出注入链接行，且 109 封装库排在 142 之前被优先拉取；此时 `LibCefVersion109=0` 只提供 CEF 142 的 `libcef.lib`（已移除相关 C API）。移除 3 处（`examples.sln`）与 1 处（`duilib.sln`）冗余依赖；109 封装库仍随解决方案编译，`LibCefVersion109=1` 时由 `CEFSettings.props` 显式链接 | `cef.exe`、`CefBrowser.exe` 链接通过；`duilib.sln` ARM64 Release 增量构建 0 错误 |
| 全并行 `/m` 构建示例并链接 LTCG 静态库时出现 `C1060 编译器堆空间不足` | 与平台无关的并行度/内存峰值问题（`duilib.lib` 828.5 MB，`/GL`）；文档建议示例解决方案用 `/m:2` 或在 VS 里降低“最大并行项目生成数” | `/m:2` 下 Release（`/GL`）与 Debug 的 23 个示例全部通过 |

### 2026-10-30 CEF 156 升级（Windows 已验证）

| 问题 / 验证点 | 处理 | 验证 |
| :--- | :--- | :--- |
| 156 发行包取消了 `lib/` 目录，导入库改放在 `Release/` | `duilib/third_party/libcef/libcef_win` 的 `include/`、`libcef_dll/`、`cmake/`、`CMakeLists.txt` 整体替换为 156；`lib/x64`、`lib/Win32`、`lib/arm64` 的 `libcef.lib` 分别取自各 Windows 包的 `Release/libcef.lib` | Release/Debug 构建均正常链接 `libcef.lib` 与 `libcef_dll_wrapper` |
| 封装库源码有增减 | wrapper 新增 4 个 `.cc`（`component_update_callback_cpptoc`、`component_ctocpp`、`component_updater_ctocpp`、`v8_backing_store_ctocpp`）与 12 个头文件，删除 6 个已移除头文件 | `libcef_dll_wrapper.vcxproj` / `.filters` 按 CMake 156 包重新生成，文件集合与生成工程完全一致（cc 213、h 476），保留 `CEFSettings.props` 接入与 `CEF_USE_BOOTSTRAP` 定义 |
| 156 wrapper 要求 C++20；Windows 沙箱路径定义 `CEF_API_VERSION_LAST=15600` | 根工程对 Windows 全部版本强制 `USE_SANDBOX=OFF`（109 另有迭代器调试冲突），wrapper 的 C++17 降级只保留给 `libcef_dll_wrapper_109` | Release/Debug 编译无错误；`/std:c++20` 与 wrapper 的 `-std=c++20` 一致 |
| `CefRegisterExtension` 在 156 被移除（`CEF_API_REMOVED(15400)`），`CefClientAppRender.cpp` 编译报 `C3861` | `OnContextCreated` 中向页面全局对象绑定 native 函数 `__nimCefNativeCall` / `__nimCefNativeRegister`，再 `Eval` 注入与原扩展等价的 `NimCefWebInstance`（`call` / `register`）；109 分支保留原扩展注册 | `cef.exe --remote-debugging-port=9335` 通过 DevTools `Runtime.evaluate` 实测：`typeof NimCefWebInstance` = `object`、`typeof __nimCefNativeCall` = `function`；调用 `NimCefWebInstance.call('ShowMessageBox', {message}, cb)` 弹出标题为 `C++ receives the message sent by JavaScript.` 的对话框，JS 回调收到 `[false,{"message":"Success."}]`，Web 端调用方式未变 |
| `deps` 把 142 运行时写成 `156|x64|windows` 指纹（Windows 无法从运行时读取版本） | 采纳规则收紧：仅 Linux/macOS 在 `include/cef_version.h` 版本匹配时采纳；Windows 一律按归档重新解压覆盖 | 删除 `bin/libcef_win/x64` 后 `deps --offline`：`libcef.dll` 294,670,848 字节、指纹 `156|x64|windows`；Win32/arm64 运行时同步刷新为 156（`156|x86|windows`、`156|arm64|windows`） |
| Debug 构建链接报 `SkPathBuilder::addPolygon`、`SkDashPathEffect::Make`、`SkCanvas::drawGlyphs`、`SkFont::unicharsToGlyphs` 等 `LNK2019` | 与 CEF 升级无关：`E:\develop\skia\out\llvm.x64.debug` 仍是旧 Skia 提交的产物（Release 的 `llvm.x64.release` 已随 Skia 升级重编）；`build.py deps --config Debug --offline` 重编 `llvm.x64.debug`（1084/1084） | 重跑 Debug：23/23 链接通过，日志 0 告警 |
| 完整构建回归 | Release / Debug 全量 `build.py build --no-deps` | Release 42/42 通过；Debug 23/23 通过；`bin/cef.exe`、`bin/CefBrowser.exe` 重新生成；日志无 warning；两个 CEF 示例启动后持续运行（冒烟正常） |
| 单元测试与环境检查 | `build.py test` / `build.py doctor` | `test` 236 个用例通过（skipped=2）；`doctor` 显示 `cef default 156`、`cef runtime 156 ...bin\libcef_win\x64`，其余项 OK |

辅助结果：版本清单、VS 工程文件列表、脚本默认版本提示（`pack.py` 的 arm64 文案、`sdk_package_test.py` 包名解析）与文档（README、`build/docs/build-reference.md`、`docs/CEF.md`、`docs/Release-Deployment.md`、`docs/Differences.md`、`duilib/third_party/README.md`、CHANGELOG）已同步到 156；109 仍保留。

### 2026-10-31 VS 2022 ↔ VS 2026 编译器切换（Windows 已验证）

| 问题 / 验证点 | 处理 | 验证 |
| :--- | :--- | :--- |
| VS 2022 + VS 2026 并存时用 `--vs-version` 切回旧版，原先只清 `out/`；`lib/`、`build/build_temp` 与 `bin/` 仍留着上一工具集的产物（旧 `.lib` 会被新工具链接入，`.pdb/.ilk` 也无法判断来源） | `reset_stale_build_dir()` 返回是否切换；切换时新增 `clean_compiler_outputs()`：删除整个 `lib/`、`build/build_temp`，以及 `bin/` 中的 `*.exe/*.pdb/*.ilk/*.exp/*.dSYM/*.dylib/*.so*`、`duilib*.dll` 与 `.build-config` 标记，保留 `resources/`、`resources.zip`、`libcef_win*/`、缓存目录与 `WebView2Loader.dll`。`deps` 与 `build` 都在 configure 前执行，避免 `deps` 先删 `out/` 后无法再检测切换。VS 工程侧 `duilib_crt_mode.txt` 内容改为 `<PlatformToolset>/<static\|dll>`，切换 VS 版本同样删除旧 `.obj/.pch` | 2026-10-31 双 VS 环境：`--vs-version 17 build --no-deps --target duilib` 清理 51 项，307/307 通过，`CMakeCache` 的 `cl` 为 14.44.35207，`lib/x64/Release/duilib.lib` 103,927,852 B；切回默认 VS 2026 清理 1 项（此时 `bin/` 已无产物），806/806 全量通过，`lib/x64/Release` 6 个库恢复、`bin/` 23 个 exe 重新链接，`cl` 为 14.51.36231；`bin/resources/`、`resources.zip`、`libcef_win*`、`cef_cache`、`webview2_cache`、`WebView2Loader.dll` 均保留；新增 3 项单元测试（`build.py test` 333 个用例通过，skipped=2） |

### 2026-11-01 Windows 全量测试复跑（无人值守）

环境：VS 2022 + VS 2026（默认使用 VS 2026，`cl` 14.51）、MSYS2 gcc 14.2、Skia 2026-10-30
提交、CEF 156（109 仍保留）。全部用例都通过 `build/build.py` 与 `build/testing/autotest.py`
串联执行，产物在 `bin/`、`lib/`、`out/<arch>/<Config>`。

| 用例 | 命令（省略 `python build/`） | 结果 |
| :--- | :--- | :--- |
| W-B19 | `build.py build --config Debug --dry-run` | 通过，只打印命令 |
| W-B11 | `build.py build --no-deps --config Debug --target duilib --no-examples --lang en` | 通过（英文提示正常，仅构建 `duilib`） |
| W-B01 | `build.py build --no-deps --config Debug` | 806/806，0 告警 |
| W-B21 | `build.py build --no-deps --config Debug --dll` | 通过 |
| W-B25 | `build.py build --no-deps --config Debug --target duilib --no-examples` | 回静态通过 |
| W-B04 | `build.py build --no-deps --config Release` | 通过，23 个示例 + 6 个库 |
| W-B22 | `build.py build --no-deps --config Release --dll` | 通过 |
| W-B08 | `build.py build --no-deps --config Release --md` | 通过（`.md` 变体） |
| W-B10 | `build.py build --no-deps --config Release --cmake-arg=-DDUILIB_ENABLE_CEF=OFF` | 通过 |
| W-B06 | `build.py build --no-deps --config Release --cef-version 109` | 通过 |
| W-B02 | `build.py build --no-deps --config Debug --cef-version 109` | 通过（6.2 min） |
| W-B09 | `build.py build --no-deps --config Release --sdl` | 通过 |
| W-B05 | `build.py build --no-deps --config Release --arch x86` | 571/571 |
| W-B03 | `build.py build --no-deps --config Debug --arch x86` | 首次 LNK2019（见下），`deps` 重建 Skia 后通过 |
| W-B18 | `build.py build --no-deps --config Release --arch arm64` | 通过（修复后 0 告警） |
| W-B18b | `build.py build --no-deps --config Debug --arch arm64` | 806/806，0 告警 |
| W-B12 | `build.py build --no-deps --config Release --build-dir <临时>/build-mingw-x64-release` | 571/571（26 告警全部来自第三方） |
| W-B16 | `build.py build --no-deps --config Debug --build-dir <临时>/build-mingw-x64-debug --target duilib --no-examples` | 通过 |
| AUTOTEST | `autotest.py --preset all-ready --smoke --lang zh_CN` | 通过 4、失败 0、跳过 2（x86 Release 与 MinGW 库目录此时无匹配产物） |
| AUTOTEST | `autotest.py --preset pack-msvc-x86-release --smoke` | 通过 1 |
| UNIT | `build.py test` | 333 项通过（skipped=2） |

本轮发现并修复：

| 问题 | 处理 | 验证 |
| :--- | :--- | :--- |
| W-B03（x86 Debug）链接报 5 个 `LNK2019`（`SkSpan` / `SkPathBuilder::addPolygon` / `SkDashPathEffect::Make` 等） | `E:\develop\skia\out\llvm.x86.debug` 的 `.duilib-ref` 仍停留在旧提交 `6f559baf`，而源码已是 `e46ba84`；矩阵用 `--no-deps` 跳过了依赖校验 | `build.py deps --config Debug --arch x86` 重编 `llvm.x86.debug`（1082 目标）后重跑，31 个增量链接全部通过、0 告警 |
| arm64 Release 报 4 条 `C4311`（`InlineHook_Windows.cpp` 把函数指针截断为 `uint32_t`） | ARM64 落入 x86 的 `E9 rel32` 跳转分支，编码本身也不适用 | `DUILIB_ENABLE_INLINE_HOOK` 只在 `_M_IX86`/`_M_X64` 下定义，ARM64 走 fallback 桩（`Install()` 返回 `false`）；arm64 Release/Debug 重编均为 0 告警 |
| MinGW 26 条告警中 5 条来自自有代码 | `ColorConverter::OKLCHToARGB` 的 `r/g/b` 未初始化；`WindowBuilder` 的 `bIsLayeredWindowDefined` 只在 SDL 分支使用；`ListCtrl::ExportToCsvFile` 逐字节 `push_back` 写 BOM 触发 GCC 误报 | 默认初始化 / 非 SDL 分支 `UNUSED_VARIABLE` / 用 BOM 常量构造 `std::vector`；MinGW Release 与 Debug 增量重编后自有代码 0 告警（其余告警来自 giflib、nanosvg、Skia 头文件） |

未覆盖（沿用既有结论，未因本轮变化）：MSBuild 侧 W-B26/W-B27/W-B29（VS 解决方案
x86/ARM64/DLL）、`--dll` 的 x86/arm64 组合、W-B07（`--md --sdl` Debug）与
`pack.py --with-cef` 的出包路径。

### 2026-11-01 构建系统 Review 收口（静态检查与配置冒烟，未新增构建组合）

本轮不涉及新的平台/工具链组合，只 Review 构建系统的文档与代码，把构建消息统一到
`cmake/i18n/messages.json`（当前 708 个键）并修正与实现不符的文档。

| Review 项 | 处理 | 验证 |
| :--- | :--- | :--- |
| `duilib/CMakeLists.txt` 仍硬编码英文 `message()`（in-tree 守卫、FreeBSD/未知平台、CEF 头文件/源码裁剪提示，共 10 处） | 全部改走消息目录（新增 `cmake.*` 8 个键）；该文件独立 `include` 一次 `cmake/duilib_i18n.cmake`，`cmake_minimum_required` 由 3.18 提为 3.19（`string(JSON)`） | VS 2026 生成器实测 `DUILIB_ENABLE_CEF=OFF` / `ON` 的 zh 输出、`--lang en` + `DUILIB_DLL=ON -DDUILIB_MD=ON` 的 en 输出（与根工程共用缓存项，无二次 include 覆盖）；`cmake -P` 脚本按 zh/en 各渲染 12 行新键，`{source}`/`{platform}` 占位符替换正确 |
| 状态标记重复（`build.py doctor` 打印 `[WARN]  [WARN] cmake not found ...`；`deps.skia_patch_tool_in_use` 自带 `[deps]`） | 文案去掉自带标记；新增 `test_build.MessageCatalogTests.test_markers_not_duplicated` 静态扫描 CMake 与 Python 调用点 | `build.py test` 340 项（skipped=2）；`MessageCatalogTests` 5 项、`test_cmake_scripts` 60 项全部通过 |
| `cmake/README*.md` 的 in-tree 片段与 Q1 平台报错文案过时；随包分发的 `packaging/cmake/*`、`duilib_write_build_stamp.cmake` 等未说明为何不接入目录 | 片段改为当前实现（`cmake.in_tree_build` + Hint、`unsupported platform`）；「构建消息目录」新增「有意不接入目录」清单与 `duilib/CMakeLists.txt` 3.19 说明；`Packaging-Follow-Up-Items.md` 新增 P2-6（包内提示固定中文） | 文档与 `cmake/duilib_preflight_tools.cmake`、`duilib_write_build_stamp.cmake`、`packaging/cmake/*` 逐条比对 |
| `build/docs/build-reference(.en).md` 的 CEF“采纳已有产物”描述、`CMake version is too old` 症状名与旧脚本排障指引与实际不符 | 采纳规则改为 macOS 才按 `include/cef_version.h` 采纳、Windows/Linux 每次重新解压；症状名改为 `CMake 3.24 or higher is required` 并注明 `duilib` 子工程 3.19；排障尾注改指向 `test-matrix.md` 与 `CHANGELOG` | 与 `cmake/duilib_cef.cmake` 的 `duilib_cef_prepare()`、根 `CMakeLists.txt` 的 `cmake_minimum_required` 比对 |
| `build/README(.en).md` 的 `test_cmake_scripts.py` 跳过说明（“PATH 上没有 cmake”）与 `gn/ninja not found` 排障过时 | 说明改为 `DUILIB_CMAKE_EXECUTABLE` → PATH → VS 自带 CMake 的查找顺序；排障补上补丁归档自带的 `bin/gn.exe` / `bin/ninja.exe` | 与 `build.py find_cmake()`、`cmake/duilib_preflight_tools.cmake` 一致 |
| `duilib` 子工程与根工程的 CMake 最低版本在同一仓库里有两个说法 | 在 `cmake/README*.md`、`build-reference(.en).md`、`docs/misc/CMake-Improvement-Plan.md` 统一说明：根入口 3.24+，`duilib/` 单独配置 3.19+ | 三处文档逐句核对 |
| 构建脚本类 Skill 文档（`.workbuddy/skills`、`.trae/skills`）里 `build.py test` 的基线写死为“236 用例”，且两份 `nim-duilib` 参考文档已漂移 | 基线改为“全部用例通过（skipped=2，用例数随新增用例变化）”；以较新的 `.trae` 副本为准同步 7 个参考/清单文件 | `Get-FileHash` 逐文件比对，两份 `skills` 目录内容一致 |
| macOS Bundle 的 zip 资源模式下 `GlobalManager::GetResourceZipPath()` 到 Bundle 外找 `bin/resources.zip` | 该函数原由 `GetResourceRootPath()` 的父目录派生，而 zip 模式下 Bundle 内没有 `resources` 目录，根路径回退到 `<exe 目录>/resources/`，父目录就成了 `bin/` | `GlobalManager.cpp` 增加 `DUILIB_BUILD_FOR_MACOS` 分支：先用 `FilePathUtil::GetBundleResourcesPath()` 拼出 `<App>.app/Contents/Resources/duilib/resources.zip`，存在才采用，否则保留原父目录派生逻辑（无 macOS 真机，仅做代码与符号核对：`FilePathUtil::GetBundleResourcesPath`、`FilePath::IsExistsFile` 均存在） |
| `bundle.no_theme_dir` 消息自带 `[deps]` 前缀，但它在 configure 期以裸 `message(STATUS)` 输出，不在依赖准备区 | 文案去掉 `[deps]`，改为与同区域 `bundle.macos_res_entry_skipped` 一致的 `duilib_configure_macos_bundle:` 前缀（中英同步） | `messages.json` 仍为 705 键；`MessageCatalogTests`、`test_cmake_scripts` 全通过 |
| `build/docs/macos-app-bundle(.en).md` 的 root path 回退、zip 路径与“清空目录”描述与实现不符 | root path 改为“返回 Bundle 内 `Contents/Resources/duilib/resources/`，该目录不存在时回退到第 2 种”；新增 zip 路径说明（Bundle 内为 `.../duilib/resources.zip`、Bundle 外为 exe 同目录）；“清空目录”改为“删除清单之外的文件（空目录可能保留）” | 与 `duilib_copy_bundle_resources.cmake`、`GlobalManager.cpp` 逐句比对 |
| `docs/Summary(.en).md` 指向已不存在/已迁移的头文件（`WindowDropTarget.h`、`RichEdit_SDL.h`、`Control/ControlDragable.h`） | 改为 `WindowDropTarget_Windows.h`（并注明 SDL 构建用 `WindowDropTarget_SDL.h`）、`RichEdit2.h`（并注明非 SDL Windows 用 `RichEdit_Windows.h`）、`Core/ControlDragable.h` | 全仓库相对链接复扫 0 失效（剔除代码块与行内代码后） |
| `build/testing/docs/arm64-test-plan.md` 的 Phase 0 期望基线仍写 227 项 | 改为“当前基线：342 项通过、2 项按平台跳过；用例数随新增用例变化”（§11 历史行不动） | 与 `build.py test` 实测一致 |
| 文档一致性缺少回归测试，链接失效只能靠人工发现 | 新增 `build/testing/test_docs.py`：维护范围（根、`build/`、`docs/`、`.trae/`、`.workbuddy/`）内的 Markdown 相对链接必须指向存在的文件（先剔除代码块与行内代码），`docs/*.md` 与 `docs/*.en.md` 双向成对（`docs/misc/` 历史文档按约定排除） | 单独运行 `python -m unittest build.testing.test_docs` 2 项通过；并入 `build.py test` 后基线 342 项（skipped=2） |
| `build/README(.en).md` 的文件表尚未登记 `test_docs.py` | 在 `testing/tests/skia_variants_check.cmake` 行后补充一行（中英成对） | 与 `build/build.py test` 的 `unittest discover -s build/testing -p test_*.py` 发现规则一致 |
| `duilib_preflight_tools.cmake` 的 Linux 系统库注释写“可选，缺失只告警”，实际缺失库会进入错误列表并以 `FATAL_ERROR` 结束配置；同时 `_duilib_pf_warnings` 定义后从未使用 | 注释改为“pkg-config 本身缺失只告警；库缺失按必需依赖一次性报错”，删除无用的 `_duilib_pf_warnings` 变量 | 逐行对照 `duilib_preflight_tools.cmake` 第 303–326 行与末尾的 `FATAL_ERROR` |
| `preflight.dev_packages_hint` 提示“安装 build/README.md 中列出的 -dev 软件包”，但该文件只给文档链接，没有包清单 | 文案改为指向 `build/docs/linux-dependencies.md`（系统包清单在 `build/docs/build-reference.md` 第 8 节），中英同步 | 与 `linux-dependencies.md` §2、`build-reference.md` §8 的包表核对 |
| `build/docs/linux-dependencies(.en).md` 只列 `Could not find X11/Freetype/Fontconfig`，未提预检的聚合报错与 `pkg-config` 缺失时的降级行为 | §3 新增一条：`[ERROR] required tool not found: fontconfig freetype2 x11 ...` 由根工程预检用 `pkg-config` 汇总输出，补装后重新配置；无 `pkg-config` 时只 `[WARN]` 并跳过 | 与 `duilib_preflight_tools.cmake`、`messages.json` 的 `preflight.*` 文案一致 |
| 文档里的 Python 版本要求写作“Python 3”，而 `build.py` 的实际门槛是 3.8（`sys.version_info < (3, 8)`） | `build/README(.en).md`、`build/docs/build-reference(.en).md`、`build/docs/linux-dependencies(.en).md`、根 `README(.en).md`、`TRAE.md`/`WORKBUDDY.md` 统一改为 Python 3.8+ | 与 `build.py:1609`、`build.python_missing`/`preflight.python_missing` 的“3.8+”一致 |
| `cmake/README(.en).md` 说 `duilib_bootstrap_ninja()` 从“VS 安装目录与补丁归档”取 ninja，但该脚本实际依次尝试 `DUILIB_NINJA_EXECUTABLE`、`skia/bin`、PATH、补丁归档（VS 目录由 `build.py` 查找） | 表格描述改为实际查找顺序 | 逐行对照 `cmake/duilib_bootstrap.cmake` 第 55–107 行 |
| `cmake/README(.en).md` 说阶段 B 预检覆盖“架构、工具链、系统库”且“错误一次性汇总”，实际是 MSVC/GCC/Clang 版本、Skia CPU 架构匹配、CEF+MinGW 不兼容，命中即 `FATAL_ERROR` | 表格描述改为实际校验项与失败方式 | 逐行对照 `cmake/duilib_preflight.cmake` |
| `build/testing/docs/sdk-package-test.md` §9.1 的 CEF 维度取值仍写“无 / CEF 142 / CEF 109”，而清单默认已是 156 | 改为“无 / CEF 156（默认）/ CEF 109” | 对照 `cmake/third_party_versions.json` 的 `cef.default`=156 与 `pack.py --cef-version` 的 `latest`/`109` 取值 |
| `build/testing/docs/sdk-package-test.md` §2.1 前置表的 Python 要求写“Python 3”，与仓库统一的 3.8+ 口径不一致 | 改为“Python 3.8+”（该脚本仅用标准库，无 3.8 之后的新语法） | 与 `build/docs/build-reference.md` §1、`build/README.md` 的前置依赖一致 |
| `build/testing/docs/sdk-package-test.md` §4 的 P02 判定写“必需文件 10 项”，`check_layout()` 的 `required` 列表实际为 11 项（`THIRD-PARTY-NOTICES.en.md` 与 4 个 `lib/cmake/nim_duilib/*.cmake`） | 改为 11 项并逐项列出 | 逐行对照 `build/testing/sdk_package_test.py:593-605` |
| `build/testing/docs/sdk-package-test.md` §3.3 参数表缺 `--lang`（脚本确实提供该参数，且决定 `pack.py --verify` 的比对语言） | 补一行：默认 `auto`，依次取 `DUILIB_LANG`、`LC_ALL`/`LC_MESSAGES`/`LANG`、系统区域，最后回退英文 | 对照 `sdk_package_test.py` 的 `--lang` 定义与 `build/i18n.py:resolve_language()` |
| `build/testing/docs/sdk-package-test.md` §3.3 的 `--keep` 说明写“删除 `<out>/<NN>-<包名>`”，而输出目录已只用两位序号（同文件 §6.3 就写明“不再拼接包名”） | 改为“删除 `<out>/<NN>` 整个目录”并指向第 6.3 节 | 对照 `sdk_package_test.py:1804` 的 `package_out = out_root / ("%02d" % ...)` 与 `main()` 末尾的清理循环 |
| `build/testing/docs/arm64-test-plan.md` §0 现状写“CEF109 仍『未测』”，与同文档 §11 的 W-A07 通过、`test-matrix.md` 的 W-P25 通过矛盾；§0 的“已出包”仍写 CEF142 而未说明版本切换；§9 的回填清单漏了 W-P25/W-P26 | §0 改为 W-P25 已回填通过，142 后补注“出包当时默认版本，2026-10-30 起默认 156”；§9 补 W-P25/W-P26 | 与 §11 执行结果、`test-matrix.md` W-P24/W-P25/W-P26 行核对 |
| `build/README(.en).md` 的包名规则漏了 `-mingw-gcc\|-mingw-llvm` 与 `-dll`，与 `pack.py:build_package_name()`、`docs/Release(.en).md` 不一致 | 补全为 `nim_duilib-<版本>-<系统>-<架构>[-mingw-gcc\|-mingw-llvm][-sdl][-cef\|-cef109][-examples][-dll][-debug]` | 与 `build/pack.py:547-572`、`docs/Release.md` 第 95 行同规则比对 |
| `cmake/README(.en).md` 目录树里 `duilib_bootstrap.cmake` 仍写“PATH 上没有 ninja 时取用 VS 目录或补丁归档”（VS 目录由 `build.py` 查找，脚本本身不含该来源） | 树内注释改为实际顺序 `DUILIB_NINJA_EXECUTABLE → skia/bin → PATH → 补丁归档` | 与 `cmake/duilib_bootstrap.cmake:55-107` 及同文档明细表一致 |
| `cmake/README(.en).md` 明细表里阶段 A 预检的工具清单只列 cmake/ninja/git/python/`vswhere`，漏了 make、cc/cxx（gcc/clang）、gn、curl/wget | 清单补全为 cmake、python、git、`vswhere`、make、cc/cxx 或 gcc/clang、gn、ninja、curl/wget | 逐项对照 `duilib_preflight_tools.cmake` 的 `preflight.*` 检查分支 |
| `build.py` 在没有 Ninja 时把 VS 生成器名写死为 `Visual Studio 17 2022`（`detect_toolchain()`），只装 VS 2026 的机器会因找不到 VS 2022 而配置失败 | 新增 `vs_generator_name()`：按安装路径 `...\Microsoft Visual Studio\{2017\|2019\|2022\|18}\...` 映射 `Visual Studio 15 2017` … `Visual Studio 18 2026`，无法识别时沿用 2022；`detect_toolchain()` 改用它 | 新增 `test_build.VsGeneratorTests` 3 项（含 `detect_toolchain` 走 VS 生成器分支）；`cmake --help` 确认本机 CMake 4.3.0 提供 `Visual Studio 18 2026` |
| `sdk_package_test.py` 的 `build_block_reason()` 用 `tc.generator == "Visual Studio 17 2022"` 判断“本机没有 MinGW 编译器”，VS 2026 环境下 MinGW 包会从 SKIP 变成 configure 后 FAIL | 改为 `tc.generator.startswith("Visual Studio")`（与同文件 1100/1115 行的写法一致） | 新增 `test_sdk_package.BuildBlockReasonTest` 4 项：`Visual Studio 17 2022` / `Visual Studio 18 2026` 均判 `sdk.no_mingw_compiler`，Ninja 生成器与 msvc 包放行，工具链缺失时 SKIP |
| `sdk_package_test.py:check_negative_arch()` 的负向用例显式传入生成器 `Visual Studio 17 2022`，只装 VS 2026 时会以“生成器不可用”而不是“架构不匹配”失败 | 改为 `load_builder_module().vs_generator_name(toolchain.vs_install)`，与 `build.py` 共用同一映射 | `build.py doctor --arch x64` 实测 `visual studio C:\Program Files\Microsoft Visual Studio\18\Community`，对应生成器名 `Visual Studio 18 2026` |
| 消息目录没有“死键”检查：`messages.json` 里不再被引用的键不会被任何用例发现（`test_referenced_keys_exist` 只查反方向） | `MessageCatalogTests` 新增 `test_no_orphan_keys`：键名必须作为字符串出现在 `cmake/**/*.cmake`、根与 `duilib/CMakeLists.txt`、`build/*.py`（不含测试）；键名作为数据传递（如 `SCENARIO_ORDER` 的 `sdk.scn_p01`）也算引用，因此不复用调用点正则 | 当时 705 个键全部有引用（孤儿键 0）；本次收口后为 706 键（新增 `rel.pack_output_missing`），仍为 0 孤儿键 |
| 文档里的 VS 生成器示例固定写 `Visual Studio 17 2022`，只装 VS 2026 的用户照抄会配置失败 | `docs/Release(.en).md` 多配置生成器示例、`build/testing/docs/sdk-package-test.md` 的 VS 生成器示例、`TRAE.md`/`WORKBUDDY.md` 的单示例构建都补充“生成器名按本机 VS 版本（`Visual Studio 17 2022` / `Visual Studio 18 2026`）” | 与 `build.py:vs_generator_name()` 的映射一致；`verify_docs.py` 扫描 14 个文档全部命中 |
| `build/docs/build-reference(.en).md` 的“常用参数”表漏了 `pack` 子命令的 `--pack-arg`（其余 `build.py` 参数都已登记） | 补一行：原样追加到 `pack.py` 命令行（可重复），示例 `--pack-arg=--list` / `--pack-arg=--allow-missing`，值以 `-` 开头时写在等号后 | 逐项对照 `build.py` 的 `pack_parser.add_argument("--pack-arg", ...)` 与 `pack.py` 的 `--list`/`--allow-missing` |
| `release.py package` 预判包名时没有传 `is_dll`，DLL 模式下 dry-run 显示的包名缺 `-dll`（与实际产物不符） | 新增 `_expected_runtime_dll()`：按 `pack.collect_duilib_runtime_dll()` 的规则（x86 为 `duilib32[_d].dll`、Debug 带 `_d`）判断是否 DLL 模式，结果传给 `build_package_name(is_dll=...)` | 新增 `build/testing/test_release.py` 5 项（非 Windows 恒为静态、x64/x86 各自命名、Debug 不回退到 Release 的 `duilib.dll`、`-dll` 后缀） |
| `release.py package` 打包后的体检只按“预测的文件名”打开归档：macOS 的 `-cef` 需真的收集到 CEF 示例 App Bundle、交叉出包时 PE 架构不符的 DLL 不会收集，预测名可能与实际包名不同，体检会以“包不存在”失败 | 改为体检“输出目录中本次新增的归档”（打包前先快照已有归档），仍无新增时输出新消息 `rel.pack_output_missing`（`messages.json` 706 键） | `python build/release.py package --config Release --arch x64 --dry-run` 输出 `nim_duilib-1.0.2026.1023-win-x64.zip`（静态构建，无 `-dll`）；`build/testing/test_release.py` 的 `_find_archives` 用例只挑出 `.zip`/`.tar.gz`/`.tar.bz2` |
| `build/README(.en).md` 的文件表尚未登记新增的 `test_release.py` | 在 `test_sdk_package.py` 行后补一行说明（中英成对） | 与 `unittest discover -s build/testing -p test_*.py` 的发现规则一致 |
| `docs/Release(.en).md` 的发布流程未说明 `release.py` 的包名依据与打包后体检 | 第 3 步补充：包名按实际产物决定（DLL 模式追加 `-dll`），打包后对本次新增压缩包做体检，失败即非零退出 | 与 `release.py:cmd_package()` 的实现一致 |
| `docs/Release(.en).md` 的 VS 接入属性表漏了 `NimDuilibUseManifest`（默认 `1`，`0` 时不嵌入 `msvc/manifest/duilib.<arch>.manifest`） | 表中补一行 | 对照 `packaging/msvc/nim_duilib.props:40-41,106-108` |
| `build/README(.en).md` 的 autotest 段落未说明 `--smoke`/`--build-timeout`，且“可选冒烟”看不出执行条件 | 补一行示例（`--with-examples --smoke`）并说明：`--build-timeout` 默认 3600 秒、`--smoke` 只对 Release 预设执行且示例架构与主机不一致时跳过 | 对照 `autotest.py` 的 `_smoke()`（`preset['config'] == 'Release'`、`pe_machine` 比对）与 `--build-timeout` 的 `default=3600` |
| `docs/Release(.en).md` 的 `pack.py` 参数表与 `build/README(.en).md` 的 autotest 段落都没有 `--lang`（五个入口都提供该参数） | 参数表补 `--lang` 行（判定顺序、子命令位置、转发给 `pack.py`）；README 补一句：五个入口都支持，`autotest.py` 会把语言传给子进程（中英成对） | 用各脚本 `--help` 提取全部 `--xxx` 与 `build-reference(.en).md`、`docs/Release(.en).md`、`build/README(.en).md` 逐项比对：除通用的 `--help` 外全部命中 |
| `build.py pack`、`release.py package`、`autotest.py` 启动的子进程（`pack.py` / `build.py` / 单元测试）不继承 `--lang`：中文系统上 `--lang en` 时父进程英文、子进程中文 | `build.py`/`release.py` 在子命令里显式追加 `--lang <解析后的语言>`；`autotest.py` 的 `_run_step()` 用 `DUILIB_LANG` 环境变量传递（显式 `env` 仍可覆盖其它变量）；`release.py` 同步 `pack.MESSAGES`，进程内调用的 `pack.verify_package()` 文案也随 `--lang` | 新增 4 项用例：`test_build.PackCommandTests.test_language_is_forwarded_to_pack`、`test_release.PackageLanguageTest`、`test_autotest.ChildEnvironmentTest` 2 项；`build.py pack --dry-run --lang zh_CN` 打印 `--lang zh_CN`，`release.py package --dry-run --lang en` 打印 `--lang en` |
| 五个入口的 `_requested_lang()` 预扫描取**第一个** `--lang`，而 argparse 是后者覆盖前者：`--lang en build --lang zh_CN` 的 `--help`/预览用英文、实际解析用中文 | 五个入口统一改为记录最后一个 `--lang`（`--lang=` 与分开写都按顺序覆盖），与 argparse 语义一致 | 上述 `test_language_is_forwarded_to_pack` 复现该组合并断言转发 `zh_CN`；`test_build` 的 `--help --lang en` 用例仍通过 |
| MinGW 的 Skia 变体按配置各编一份：`deps` 对 MinGW 的 Debug/Release 用同一组 GN 参数（`is_debug=false`，没有 `/MTd`），而候选列表把 `<前缀><gcc\|llvm>.<arch>.debug` 排在前面，于是 Debug 编一份、Release 再编一份（各约 6 分钟与一份磁盘），Debug 那份 Release 也认不出来；SDL3 变体命名、`pack.py` 与文档却都按 release 口径 | `cmake/duilib_skia_variants.cmake` 的 MinGW 候选改为与配置无关的 `<前缀><gcc\|llvm>.<arch>.release`（Debug 直接复用 release 变体）；`build/pack.py:_skia_candidate_names()`、`build/testing/test_cmake_scripts.py` 的期望值、`build/docs/build-reference(.en).md`（§5 候选表与 Skia 段）、`build/README(.en).md`、`cmake/README(.en).md` 的示例同步；已有 `.<arch>.debug` 目录不再自动选用（可用 `--skia-lib-dir` / `-DDUILIB_SKIA_LIB_SUBPATH` 显式指定） | `python -m unittest build.testing.test_cmake_scripts` 60 项通过（含 `msys2-ucrt64-debug` 期望 `gcc.x64.release`、`.lib` 目录被跳过的两个 MinGW 用例）；`python3 build/build.py test` 369 项通过（skipped=2）；本机 `skia/out` 已有 `mingw64-llvm.x64.release` / `gcc.msvcrt.x64.release`，Debug 构建可直接复用（未重跑 MinGW 全量编译） |
| `build.py deps --dry-run` 在构建树即将重建时（编译器切换、运行库/DLL 模式切换）仍按旧缓存执行 `duilib_deps_plan`，会展开旧工具链/旧模式的 `gn`、`ninja` 参数 | `_print_deps_plan()` 新增 `reset_pending` 参数：`cmd_deps()` 把 `reset_stale_build_dir()` 与 `reset_stale_build_mode()` 的结果合并传入，构建树要重建时只打印新键 `deps.plan_reset` + 提示，不再进入计划目标 | 新增 `test_build.DepsPlanPrintTests.test_reset_pending_skips_plan`（只打印 `[deps.plan_reset]`、不调用 `duilib_deps_plan`）；`python build\build.py deps --config Debug --dry-run --md --lang en` 实测输出 `[deps] the build tree will be re-created ...` + Hint，且 `out/x64/Debug/CMakeCache.txt` 时间戳未变 |
| `--dry-run` 的状态消息用“正在清理/已同步”等完成态措辞（`build.compiler_outputs`、`build.config_switch`、`build.dll_flag`、`build.toolchain_changed`、`build.mode_changed`），dry-run 实际什么都没删/没写，输出与行为不符 | 中英文案改为“将清理/将删除/将同步”（`{count}` 等占位符不变），真实运行与 dry-run 都成立 | `messages.json` 708 键（两侧语言齐全）；`MessageCatalogTests`（含 `test_no_orphan_keys`）通过 |
| `build/docs/build-reference(.en).md` 写“`--dry-run` 本身不会配置”，但计划目标经 `cmake --build` 执行，`CMakeLists.txt`/`cmake/*.cmake` 比构建系统新时 CMake 会先重跑一次配置（实测触发 `[0/1] Re-running CMake...`） | 补充说明：未配置时仍只打印 `deps.plan_unconfigured`，`--dry-run` 不主动配置；配置文件较新导致 CMake 自动重跑配置属于 CMake 自身行为（只更新 `out/` 构建目录，不做依赖准备/联网/编译） | 实测 `python build\build.py deps --config Debug --dry-run --lang en` 触发一次 `Re-running CMake`（写 `out/x64/Debug/build.ninja`），未产生依赖安装或编译 |
| `docs/Release(.en).md` 的 VS 接入只写“链接：静态库全套或 DLL 导入库 + 系统库”，没说属性表按包元数据自动补齐哪些库、也没说 `NimDuilibSystemLibs`/`NimDuilibLinkLibs` 是导入前无法覆盖的内部赋值（下游想加库容易踩坑） | 属性表后补一段：系统库清单（SDL/WebView2 追加项）、静态包的 Skia/可选库/duilib 全套、DLL 包只链导入库，以及静态+CEF 的 `/DELAYLOAD:libcef.dll` 与静态 Debug 的 `/NODEFAULTLIB:"libcmt.lib"`；提示额外库用 `AdditionalDependencies` 追加 | 逐条对照 `packaging/msvc/nim_duilib.props:50-73,89-103`（`NimDuilibSystemLibs`、`NimDuilibLinkLibs` 与 `DelayLoadDLLs`/`AdditionalOptions` 均为无条件赋值） |
| `docs/Deployment(.en).md` 的包内目录表与实际收集内容不符：`msvc/` 漏了包元数据 `nim_duilib.sdk.props`，许可证行漏了仓库根的 `LICENSE` | 两行补全（中英成对），CEF/manifest 行保持不变 | 对照 `build/pack.py:2130-2134`（`msvc/` 三个文件）与 `collect_licenses()`（`LICENSES/`、`LICENSE`、`THIRD-PARTY-NOTICES(.en).md`、按需补 `LICENSES/skia/LICENSE`） |

当前 `python3 build/build.py test` 基线：**400 项通过（skipped=2）**。

### 2026-10-30 Skia 补丁归档机制（Windows 已验证）

| 问题 / 验证点 | 处理 | 验证 |
| :--- | :--- | :--- |
| 全新环境里阶段 A 预检在补丁解压前要求 `skia/bin/gn`，配置直接失败 | 预检读取清单 `skia.patchDir` / `patchZip`，归档存在时把缺失 gn 降级为告警，由 `deps` 解压后校验 | 归档存在、gn 缺失：`[WARN] 未找到 gn；依赖准备会从 Skia 补丁归档中解压 (skia.2026-10-30.src.zip)`，rc=0；归档缺失：仍报 `[ERROR] 未找到必需的工具: gn` + Hint，rc=1；`DUILIB_DEPS_MODE=off`：`[WARN] gn not found (deps: off)`。直接 `cmake -S . -B`（不传 `-DDUILIB_SKIA_REF`）时发现未加引号的 `if(NOT DUILIB_SKIA_REF STREQUAL "")` 在变量未定义时按字面量比较，导致 `patchZip` 传空、预检误报；改为带引号比较后复测通过（配置成功且输出上述告警） |
| Skia 源码停在旧基线 `6f559baf`，需要真实切换提交、打补丁并编译 | `build.py deps` 按清单切换提交、校验 `SHA1.txt`、解压补丁，再用归档自带的 gn/ninja 编译 | HEAD `6f559baf` → `e46ba84`（本地已有该提交，未走镜像）；归档 66 条目解压后 `bin/gn.exe`、`bin/ninja.exe` 就绪；`llvm.x64.release` 1084 个目标编译完成，`out/llvm.x64.release` 生成 `skia.lib` 等 10 个静态库；`.duilib-patch` 为 `e46ba84...:fbe0d0...`（zip 的 sha256），`.duilib-ref` 为 `e46ba84...|e46ba84...|msvc-mt|x64` |
| 二次执行是否重复解压/编译 | 补丁指纹与 ref 未变时直接复用 | 再跑 `deps` 只有 `[OK] Skia 已就绪 (llvm.x64.release)`，无解压与编译输出 |
| 归档缺失时 CMake 侧此前静默复用，与 build.py 的策略不一致 | 按“需重建 / 已有产物”区分：需要重建时报错，已有产物时告警复用 | 临时移走归档后 `deps`：Python 与 CMake 各输出一次 `[WARN] 未找到 Skia 补丁包；继续复用已有 Skia 产物`，rc=0；恢复归档后 sha256 仍为 `fbe0d0...` |
| 归档与清单不配套（`SHA1.txt` 记录的提交不一致） | 两个入口都在解压前校验 | 用记录旧提交的副本替换归档：`build.py deps` 报 `[ERROR] Skia 补丁包的 SHA1 与版本清单不一致` + Hint（rc=1）；`cmake --build --target duilib_deps` 同样报错，两侧已共用同一组消息键 |
| 归档内缺少 `SHA1.txt` 时 CMake 侧直接抛出 `tar: SHA1.txt: Not found in archive` | 提取前先用 `cmake -E tar tf` 列出条目，缺失则按空 SHA-1 走统一错误 | Python 报同一错误；CMake 改为 `[ERROR] Skia 补丁包的 SHA1 与版本清单不一致` + `SHA1.txt missing` + Hint |
| 旧构建树缓存残留 `DUILIB_SKIA_COMPILE_ROOT` / `DUILIB_SKIA_COMPILE_REPO` | 配置期清理（对应选项已删除） | 重新配置后 `CMakeCache.txt` 只剩 `DUILIB_SKIA_PATCH_DIR=E:/develop/nim_duilib/build/skia_patch` |
| 中文环境下 `project()` 之后的构建消息变成英文（重复 include 把语言重置为 en） | 默认语言只在首次初始化时写入 | 重新配置：`[OK] 目标架构  x64`、`[OK] Skia 已就绪`、`[OK] 依赖已就绪` 均为中文，`build.ninja` 中 `duilib_deps` 命令为 `-DDUILIB_LANG=zh_CN` |
| 新机制下的完整编译回归 | `build.py clean` 后全量 `build.py build` | 802/802 目标完成，23 个示例 exe 重新链接（含 cef/CefBrowser），无告警，`[OK] 编译完成` |
| VS 未安装可选组件 ninja 时，`-G Ninja` / `cmake --preset` 配置直接失败（归档里已有 `bin/ninja.exe`） | 根工程在 `project()` 之前自举：按 `DUILIB_NINJA_EXECUTABLE` → `skia/bin` → PATH → 补丁归档取用，解压到 `<构建树>/.duilib-tools/bin/ninja.exe` 并写入 `CMAKE_MAKE_PROGRAM`；`build.py` 查找链加入 `skia/bin` 与归档（解压到 `out/.duilib-tools`） | 探针项目（PATH 无 ninja 且 `skia/bin/ninja.exe` 临时改名）：`cmake -G Ninja` 输出 `[OK] ninja .../build/.duilib-tools/bin/ninja.exe (from skia.2026-10-30.src.zip)`，随后 `cmake --build` 实际执行成功（rc=0）；恢复 `skia/bin/ninja.exe` 后同一探针输出 `[OK] ninja E:/develop/skia/bin/ninja.exe (skia/bin)`，重复配置直接走缓存；真实工程 `cmake -S . -B <临时目录> -G Ninja`（PATH 无 ninja、`skia/bin/ninja.exe` 缺失）同样先输出自举成功行，预检随后 `[OK] ninja <同一路径>`（该次未进入 vcvars 环境，`project()` 因找不到 cl 失败，属探针预期） |
| 阶段 A 预检只按 PATH 查 ninja，与 gn 的归档引导不一致 | 预检按 `DUILIB_NINJA_EXECUTABLE` → `skia/bin` → PATH 查找；Ninja 生成器且确实没有 ninja 时报错并提示 VS 组件，VS 生成器且归档存在时降级为告警 | VS 生成器、PATH 与 `skia/bin` 均无 ninja：`[WARN] 未找到 ninja；依赖准备会从 Skia 补丁归档中解压自带的 ninja（用于编译 Skia） (skia.2026-10-30.src.zip)`，rc=0；Ninja 生成器同样条件：`[ERROR] 未找到必需的工具: ninja` + 新 Hint，rc=1 |
| `build.py` 找不到 ninja 时退回 MSBuild 生成器，丢失 Ninja 预设与 Skia 工具链 | `_find_ninja` 增加“已解压的 `skia/bin`”与“补丁归档解压到 `out/.duilib-tools/bin/ninja.exe`”两个来源，并支持 `DUILIB_NINJA_EXECUTABLE` 环境变量覆盖 | 新增 7 项单元测试（环境变量 / PATH / VS / skia/bin / 归档解压 / 归档缺失 / 全部缺失）；`build.py test` 236 个用例通过（skipped=2）；按覆盖方式指定归档解压出的 ninja 后 `build.py deps --build-dir <临时目录>` 配置 + 依赖目标成功（`CMAKE_GENERATOR=Ninja`，`CMAKE_MAKE_PROGRAM` 指向该副本） |

辅助结果：`build.py test` 236 个用例通过（skipped=2）；`build.py doctor` 显示
`[OK] skia patch ...skia.2026-10-30.src.zip`、`[OK] gn`，其余检查项全部 OK。

### 2026-10-29 libjpeg-turbo 3.2.x 与 duilib-zlib 的 `z_errmsg` 冲突（Windows 已验证）

| 问题 | 处理 | 验证 |
| :--- | :--- | :--- |
| 静态链接 `turbojpeg-static.lib` 时报 `LNK2005`：`z_errmsg` 在 `zutil.obj`（libjpeg-turbo 内置 zlib）与 `zutil.obj`（duilib-zlib）重复定义 | libjpeg-turbo 3.2 起上游预编译库内嵌 spng + zlib（`tjLoadImage`/`tjSaveImage` 的 PNG 支持），链接 `turbojpeg.c.obj` 会一并拉入内置 `zutil.c.obj`；其内置 zlib 虽按 `Z_PREFIX` 改名，但 `z_errmsg` 不在 `zconf.h` 的前缀列表内，仍以原名导出。为 duilib-zlib 增加编译宏 `z_errmsg=duilib_z_errmsg`（内部符号，不在 `zlib.h` 公开 API 中），CMake 与 VS 工程两套构建同步修改 | Debug x64 重编 duilib-zlib 后符号表为 `duilib_z_errmsg`；最小工程同时链接 `duilib-zlib.lib` 与 `turbojpeg-static.lib`，修复前可复现 `LNK2005`、修复后链接通过；`build.py test` 不受影响。2026-10-29 复验：`lib/x64/Release/duilib-zlib.lib` 是修复提交（09:22）之前构建的旧库，出包后 SDK 测试 C01 仍报 `LNK2005`；用 `build.py build --config Release --target duilib-zlib` 重编后重新出包，`pack.py --verify` 1100 条目 SHA 全匹配、`sdk_package_test.py` `PASS=15 FAIL=0 SKIP=4`（C01 由 FAIL 转 PASS）。x86 与 arm64 的 `duilib-zlib.lib` 同日重编，三架构符号表均为 `duilib_z_errmsg`、无裸 `z_errmsg` |

### 2026-10-27 依赖版本一致性（Windows 已验证）

| 问题 | 处理 | 验证 |
| :--- | :--- | :--- |
| `<deps-root>/SDL` 停在 `main`，清单为 `release-3.4.18`，脚本仍编译本地源码并复用旧 stamp | `deps` 先按清单切换 tag/commit（本地已有提交不联网，`--offline` 可用）；`.duilib-sdl` 记录源码提交，切换后旧产物重建 | 当时清单为 `release-3.4.18`：`build.py deps --sdl --offline` 使 HEAD `3b2bc95` → `829a65d`，SDL3 重建，stamp 含 `829a65d...`；二次运行 `[OK] SDL3 is ready` |
| 清单默认 ref 为 `release-3.4.18` tag，但其源码编译报错 | 默认 ref 改为 `main` 分支；`release-3.4.18` 保留在 `refs` 中，需要时用 `--sdl-ref` 选择 | `build.py deps --sdl --offline`：HEAD `829a65d`（tag）→ `3b2bc95`（main），SDL3 重建，stamp 为 `main|3b2bc95...`；二次运行 `[OK] SDL3 is ready`，未再重建 |
| 补丁归档与清单 Skia 提交不配套时仍被使用 | 归档改为随仓库提交到 `build/skia_patch/`，`SHA1.txt` 记录对应提交；`deps` / CMake 依赖脚本解压前校验，不一致直接报错 | `doctor` 输出 `[OK] skia patch ...`；`test_build.py` 覆盖 SHA1 不一致与归档缺失的报错路径 |
| `--skia-ref` 选中的 tag/branch 不检查本地工作区 | 与 commit ref 一样按清单对齐；branch 只要求当前在该分支，不追远端 | 临时仓库隔离验证：tag、branch 均可切换；离线缺 ref 时明确报错 |

### 2026-12-02 ~ 12-03 合并 main 前 Windows 全量验证

环境：VS 2026（cl 19.51）、CMake 4.3.0、Ninja、Python 3.14.4；Skia `e46ba84`
（各变体按架构/配置/模式按需重建）、CEF 156 运行时。先 `build.py clean` 释放
19.9 GB 构建树。

| 用例 | 命令 | 结果 |
| :--- | :--- | :--- |
| UNIT | `build.py test` | 397 项通过（skipped=2） |
| doctor | `build.py doctor` | 全部 OK（VS 2026、Skia、CEF 156 x64） |
| W-B01 | `build.py build --config Debug` | 935/935，0 错误；CTest 41/41 |
| W-B04 | `build.py build --config Release` | 935/935；CTest 41/41 |
| W-P04 | `pack.py --config Release --with-examples --with-cef` | 1423 条目 / 365.0 MB（清理混合库后最终重打包），`--verify` 全匹配；SDK 测试 PASS=16 FAIL=0 SKIP=3（含 C01、C10） |
| W-P10 | `pack.py --config Release --with-examples` | 871 条目 / 139.4 MB，`--verify` 全匹配；SDK 包级 PASS=11 |
| W-B21 | `build.py build --config Debug --dll` | 925/925；`bin/duilib_d.dll` 32.5 MB；CTest 37/37（含新增的 duilib DLL 复制） |
| W-P18 | `pack.py --config Debug --with-examples --with-cef` | 1423 条目 / 241.6 MB，`--verify` 全匹配；SDK 测试 PASS=16 FAIL=0（C02 + C10） |
| W-B22 | `build.py build --config Release --dll` | 926/926；`bin/duilib.dll` 12.2 MB；CTest 37/37 |
| W-P19 | `pack.py --config Release --with-examples --with-cef`（DLL 自动识别） | 1423 条目 / 233.9 MB，`--verify` 全匹配；SDK 测试 PASS=16 FAIL=0（C02 + C10） |
| W-B05 | `build.py build --config Release --arch x86` | 935/935；CTest 41/41 |
| W-P05 | `pack.py --config Release --arch x86 --with-examples --with-cef` | 1422 条目 / 324.5 MB，`--verify` 全匹配；SDK 测试 PASS=16（含 C01、C10） |
| W-B18 | `build.py build --config Release --arch arm64` | 935/935；Skia `llvm.arm64.release`、CEF arm64 运行时由 deps 采纳 |
| W-P24 | `pack.py --config Release --arch arm64 --with-examples --with-cef` | 1421 条目 / 346.2 MB，`--verify` 全匹配；SDK 测试 PASS=14 SKIP=5（C01 配置/编译/链接通过，x64 主机按架构跳过运行；C10 未请求） |
| W-B12 | MSYS2 gcc x64 Release（`--build-dir temp/.../build-mingw-x64-release`） | 698/698；4 条告警全部来自 Skia 头文件 |
| W-P12 | `pack.py --config Release --with-examples`（自动识别 MinGW gcc） | 865 条目 / 227.1 MB，`--verify` 全匹配 |
| W-B23 | `build.py build --config Debug --arch x86 --dll` | 926/926；`bin/duilib32_d.dll` 25.3 MB；CTest 37/37 |
| W-B24 | `build.py build --config Release --arch x86 --dll` | 926/926；CTest 37/37 |
| W-P20 | x86 Debug DLL 包（示例 + CEF） | 1422 条目 / 213.0 MB，`--verify` 全匹配；包级测试 PASS=11 |
| W-P21 | x86 Release DLL 包（示例 + CEF） | 1422 条目 / 207.8 MB，`--verify` 全匹配；包级测试 PASS=11 |
| W-A03 | `build.py build --config Release --arch arm64 --dll` | 926/926；`deps` 重建 Skia `llvm.arm64.release.md` |
| W-A04 | arm64 Release DLL 包（示例 + CEF） | 1421 条目 / 226.0 MB，`--verify` 全匹配 |
| W-B09 | `build.py build --config Release --sdl` | 625/625；静态 SDL 无 `SDL3.dll`；CTest 42/42 |
| W-P09 | `pack.py --config Release --with-examples --with-cef --with-sdl` | 1504 条目 / 393.2 MB，`--verify` 全匹配；SDK 测试 PASS=16（含 C01、C10） |
| W-B07 | `build.py build --config Debug --dll --sdl` | 618/618；`bin/SDL3.dll` 6.96 MB、`duilib_d.dll` 32.3 MB；CTest 38/38 |
| W-P07 | `pack.py --config Debug --with-examples --with-cef --with-sdl` | 1505 条目 / 243.6 MB，`--verify` 全匹配；SDK 测试 PASS=16（C02 + C10） |
| W-B06 | `build.py build --config Release --cef-version 109` | 810/810；CTest 41/41 |
| W-P06 | `pack.py --config Release --with-examples --with-cef --cef-version 109` | 1242 条目 / 288.9 MB，`--verify` 全匹配 |
| W-B16 | MinGW gcc x64 Debug（`--target duilib --no-examples`） | 302/302，`lib/x64/Debug/libduilib.a` |
| W-B26 | MSBuild x64 Release：无 `duilib_dll.flag` → 加 flag | 静态 `duilib.lib` 1052.2 MB；DLL `bin/duilib.dll` 18.6 MB、导入库 4.7 MB；均 0 错误 |
| W-B27 | MSBuild ARM64 Release：`duilib.sln` + `examples.sln` | 0 错误；23 个示例全部链接（修复 `panel.vcxproj` 硬编码 v143 后） |
| W-B27 | MSBuild ARM64 Debug：`duilib.sln` + `examples.sln` | 0 错误；`lib/arm64/Debug` 7 个库、23 个 `*_d.exe`（共 46 个 exe） |
| W-B29 | MSBuild ARM64 DLL：`duilib_dll.flag` + `duilib.sln` Release/Debug | 0 错误；`bin/duilib.dll` 19.7 MB、`bin/duilib_d.dll` 30.9 MB；需先刷新 `llvm.arm64.debug.mdd`（`build.py deps --arch arm64 --config Debug --dll`），否则缺 Skia 新 API 报 LNK2019 |
| C06 | SDK 负向工具链（MinGW 环境执行） | PASS：MinGW 工具链配置 MSVC 包被拒绝 |

本轮发现并修复：

| 问题 | 处理 |
| :--- | :--- |
| `controls_pages_xml` 误报 `list_view.xml: <Class> is not a valid control node`（CTest 1/41 失败） | `tests/test_controls_pages.py` 的合法节点集合补 `Class`（`WindowBuilder` 的类定义节点） |
| DLL 模式下 CTest 停在第一个测试：`<build>/tests/*.exe` 缺少 `duilib_d.dll`，无控制台时等系统错误对话框 | `tests/CMakeLists.txt` 新增 `duilib_tests_duilib_runtime`：DLL 模式把 duilib DLL 复制到每个测试 exe 同级 |
| `build.py clean` 后静态构建残留 `bin/duilib*.dll` / `SDL3.dll`，`pack.py` 误判为 DLL 包并要求 `--with-sdl` | 静态模式构建总是清理这两类遗留文件（dry-run 除外），不再依赖模式标记；新增 `BuildModeResetTests` 4 项 |
| `pack.py --verify` 报包内 `docs/XmlTools*.md` 链接的 `Tools/*.py` 失效 | `_resolve_doc_link()` 对未随包的其它相对路径统一去链接、保留文字；`DocLinkRewriteTest` 增加用例 |
| MSBuild ARM64 Release 构建示例时 `panel` 报 C1047/LNK1257：`lib/arm64/Release/duilib.lib` 与 `MainThread.obj` 编译器版本不一致 | `examples/panel/panel.vcxproj` 的 6 处 `<PlatformToolset>v143</PlatformToolset>` 删除，改为继承默认工具集（VS 2026 下为 v145），与其它示例一致 |
| 首次 ARM64 示例链接因 `build/build_temp/ARM64` 中残留旧 VS 2022 对象而失败 | 删除 `build/build_temp/ARM64` 后重编通过；切换 VS 版本时应清理该目录（环境问题，非代码缺陷） |
| MSBuild ARM64 Debug DLL 报 Skia `LNK2019`（缺 `SkSpan` 等新 API）：`llvm.arm64.debug.mdd` 仍是旧 Skia 提交的产物 | `build.py deps --arch arm64 --config Debug --dll` 重建该变体后链接通过；`SkiaSettings.props` 注释补充“Skia 升级后各变体都要重建”的说明 |
| MSBuild DLL 模式后改回 CMake 静态构建，`bench_text_render` 报 `LNK2038`（`duilib-cximage.lib`/`duilib-png.lib` 为 `/MD`，对象为 `/MT`） | CMake 与 MSBuild 共享 `lib/<arch>/<Config>`；MSBuild DLL 会覆盖第三方库为 `/MD`，Ninja 不会因库被外部覆盖而重新归档。清理该目录下 `*.lib` 后重编即恢复；已在 §7 第 6 条与 §8 补充操作说明 |
| MSBuild 构建所有工程报 `MSB4024`：`SkiaSettings.props` 的 XML 注释含 `--arch`/`--config`/`--dll`，而 XML 注释不允许连续连字符 | 改写注释、去掉连续连字符；CMake 不解析该文件，故此前未暴露。修复后 MSBuild x64 DLL 库与示例构建均 0 错误 |
| x86 Debug 静态包被误判为 DLL 包（1421 条目、提示“DLL 模式下未找到 duilib 运行期 DLL”），且 `bin/duilib.dll` 残留 | 两处修复：`build.py` 的 `clean_stale_runtime` 默认开启（原先参数误挂在 `deps`，`build` 不清理；失败也不再静默），删除失败会重试并告警；`pack.py` 改为按架构/配置精确匹配 DLL 名（x86 Debug 只认 `duilib32_d.dll`）。重打后 1422 条目、`DLL运行库 0`、JPEG=1；新增 `DetectDllModeTest` 与默认清理用例 |

### 2026-12-03 Windows 构建/打包矩阵补齐（第二轮）

覆盖上一轮未执行或仅历史通过的 Windows 用例。`llvm-mingw` 工具链本机未安装，
W-B13/W-P13 未复跑（历史通过记录保留）；W-B17（MINGW32）仍不跟进。

| 用例 | 命令 | 结果 |
| :--- | :--- | :--- |
| W-B19 | `build.py build --config Debug --dry-run` | 仅打印计划（10 行），无配置/编译/清理 |
| W-B10 | `build.py build --config Release --cmake-arg=-DDUILIB_ENABLE_CEF=OFF` | 370/370；CTest 40/40（CEF 用例不注册） |
| W-B08 | `build.py build --config Release --md` | 935/935，Skia 使用 `.md` |
| W-P08 | `pack.py --config Release --msvc-runtime md --with-examples --with-cef` | 1423 条目 / 341.7 MB；`--verify` 全匹配；SDK PASS=16 FAIL=0 SKIP=3 |
| W-B31 | `--vs-version 17` 库构建 → 默认 VS2026 库构建 | VS2022 324/324（清理 25 项）、VS2026 324/324（清理 1 项） |
| W-P22 | MSBuild x64 DLL 库 + 示例后 `pack.py --config Release --with-examples --with-cef` | 1424 条目 / 233.6 MB；`--verify` 全匹配；SDK PASS=16 FAIL=0 SKIP=3 |
| W-B25 | `build.py build --config Debug`（从 DLL 模式切回） | 935/935；日志 `dll → mt`，`bin/duilib_d.dll` 删除 |
| W-B11 | `build.py build --config Debug --target duilib --no-examples --lang en` | 英文提示，`ninja: no work to do` |
| W-B20 | 同目录先 `--md --sdl` 再默认（均 `--target duilib --no-examples`） | 两次均 324/324；命令行显式传默认值，未继承旧选项 |
| W-B02 | `build.py build --config Debug --cef-version 109` | 908/908；CTest 41/41 |
| W-P02 | `pack.py --config Debug --with-examples --with-cef --cef-version 109` | 1242 条目 / 383.6 MB；`--verify` 全匹配 |
| W-P01 | `pack.py --config Debug --with-examples --with-cef` | 1423 条目 / 458.5 MB；`--verify` 全匹配 |
| W-P11 | `pack.py --config Debug` | 601 条目 / 69.7 MB；`--verify` 全匹配 |
| W-P16 | `pack.py --config Debug --format tgz/tarbz2` | 各 601 条目；`--verify` 全匹配 |
| W-B03 | `build.py build --config Debug --arch x86` | 935/935；CTest 41/41 |
| W-P03 | `pack.py --config Debug --arch x86 --with-examples --with-cef` | 1422 条目 / 405.3 MB；`--verify` 全匹配 |
| W-B30 | `build.py build --config Release --arch x86 --sdl` | 937/937；CTest 42/42 |
| W-P27 | `pack.py --config Release --arch x86 --with-examples --with-sdl` | 951 条目 / 139.7 MB；`--verify` 全匹配；SDK PASS=16 FAIL=0 SKIP=3 |
| W-B18b | `build.py build --config Debug --arch arm64` | 935/935；23 个示例；磁盘不足后清理续建 |
| W-P26 | `pack.py --arch arm64 --config Debug --with-examples --with-cef` | 1421 条目 / 439.5 MB；`--verify` 全匹配；SDK PASS=14 FAIL=0 SKIP=5 |
| W-P23 | `pack.py --arch arm64 --with-examples` | 868 条目 / 118.0 MB；`--verify` 全匹配；SDK PASS=14 FAIL=0 SKIP=5 |
| W-P25 | `pack.py --arch arm64 --with-examples --with-cef --cef-version 109` | 1239 条目 / 261.1 MB；`--verify` 全匹配；SDK PASS=14 FAIL=0 SKIP=5 |
| W-B14 | MSYS2 gcc：`build.py build --config Release --sdl` | 700/700 |
| W-P14 | `pack.py --config Release --with-examples --with-sdl` | 946 条目 / 264.1 MB；`--verify` 全匹配 |
| W-B15 | 同上加 `--cmake-arg=-DDUILIB_MINGW_STATIC=OFF` | 42/42 重链接；objdump 确认依赖 `libstdc++-6`/`libgcc_s_seh-1`/`libwinpthread-1` |
| W-P15 | 同 P14 命令（动态链接产物） | 946 条目 / 250.9 MB；`--verify` 全匹配；与 P14 同名，后打覆盖 |
| W-P20/W-P21 | `sdk_package_test.py --scenarios C10 --run-examples` | 均 PASS=1 FAIL=0 SKIP=0 |
| W-P17 | 检查包内 `NIM_DUILIB_PACKAGE_MSVC_RUNTIME` | MD 包为 `MD`；恢复基线后的 MT 包为 `MT` |

本轮同时修正文档命令错误：打包不支持 `--md`，W-P07/W-P08 的 `pack.py` 示例改为
`--msvc-runtime md`（`--md` 仅是 `build.py` 的构建开关）。

### 2026-12-03 macOS / Linux / FreeBSD 静态复核

本机只有 Windows（WSL 不可用），未执行 Unix 构建；本轮对 `build.py`、`pack.py`、
`release.py` 的平台分支做了代码级复核，并运行了覆盖 Unix 逻辑的单元测试
（400 项通过、skipped=2，含 Linux CEF 随包、macOS App Bundle、平台包名与归档等用例）。

- 包名（Unix 默认 `tgz`、Unix 不追加 `-sdl`）、库目录 `lib/<Config>`、CEF 支持矩阵
  （MinGW/FreeBSD 不支持、macOS 仅示例 Bundle、Linux 运行时 `bin/libcef_linux/`）
  与文档一致。
- 归档会保留符号链接与可执行位，`--verify` 对 `.a`/导入库、SHA256SUMS 与文档链接的
  校验适用于 Unix 产物；`release.py` 在非 Windows 上不做 DLL 预判。
- 本轮代码改动（静态模式清理残留 DLL、DLL 名称精确匹配）均只在 Windows 分支生效，
  未改变 Unix 行为。

Unix 实机结果沿用第 5～6 节的历史记录；未在本轮重新执行。

### 2026-12-03 VS 解决方案 + SDL（DLL/非 DLL）修复验证

用户反馈 VS + SDL 非 DLL 模式出现 `C1083`（`SDL3/SDL.h`）与 `LNK1104`
（`SDL3-static.lib`）。复现后确认两处构建系统问题并修复：

- `examples/ChildWindow/ChildWindow.vcxproj` 的 6 个配置把 SDL include 写死为
  `<SDL3 根目录>\include`，未使用按配置/运行库安装的变体目录；改为
  `$(SDLIncludeDir)`。
- `SDLSettings.props` 增加 `SDLVariantExpected`/`SDLValidate`：变体缺失时在编译前
  报出期望路径与 `deps --sdl [--dll] --config <配置>` 命令，替代
  `C1083`/`LNK1104`。

验证（VS 2026 MSBuild，x64；临时设置 `SDLEnabled=1`，依赖安装到
`E:\develop\SDL3`）：

| 组合 | 依赖与构建 | 结果 |
| --- | --- | --- |
| 静态 Release | `deps --sdl --config Release`；`msbuild examples.sln` | 通过（ChildWindow 编译修复生效） |
| 静态 Debug | `deps --sdl --config Debug`；`duilib.sln` + `examples.sln` | 通过 |
| DLL Release | `deps --sdl --dll --config Release` + `duilib_dll.flag`；两个 sln | 通过，生成 `bin/duilib.dll` 与 `bin/SDL3.dll` |
| 缺失变体 | 临时移走共享变体后构建 | 按预期在编译前报错并给出准备命令 |

验证后已恢复 `SDLEnabled=0`、移除 `duilib_dll.flag`；未运行示例程序，也未重跑
全部脚本测试。

### 已知缺口与风险

1. MinGW `DUILIB_MINGW_STATIC=OFF` 的包不包含 `libstdc++-6.dll` 等运行库，分发前需手工补齐。
2. DLL 模式已由 `build.py --dll` 与 `duilib_dll.flag` 两个入口产出，x64/x86 ×
   Debug/Release 的构建、打包与 SDK 接入已覆盖（见 W-B21 ~ W-B26、W-P18 ~ W-P22）；
   2026-10-24 生成的旧 `dist/` DLL 包（含 `/MT` 的 `turbojpeg-static.lib`）已删除，
   `dist/` 中只保留本轮通过校验的新 DLL 包（W-P18 ~ W-P21、W-P22）。
3. Linux x64 已完成 Release/Debug 构建、6 个出包、8 次包测试（含下游工程接入 C01 与
   `--run-examples` 的 C10）与全部脚本测试（2026-10-28 虚拟机复测）；clang 工具链已验证
   Release 构建（未出包）；arm64 不安排（无真机）。FreeBSD x64 已完成 Release/Debug
   构建、4 个出包、4 次包测试（含两次 `--run-examples`）与全部脚本测试
   （2026-10-29 虚拟机复测），CEF 按平台不支持（`--with-cef` 报错属预期）。
4. macOS x64 的 Release/Debug 构建、`basic.app`（`Info.plist` 保留、切换配置后首次启动
   正常、只改资源的增量同步）、6 个出包、8 次包测试（含两次 `--run-examples`）与全部脚本
   测试均已通过（2026-10-28 真机复测）；arm64 不安排（无 arm64 真机）。
5. arm64 本轮只测 Windows（2026-10-28 决策：macOS/Linux/FreeBSD 均无真机）。Windows 已
   完成 Release/Debug 构建（W-B18/W-B18b）、VS 解决方案 ARM64（W-B27）、Release 无 CEF /
   CEF142 与 Debug CEF142 出包与包测试（W-P23/W-P24/W-P26）。DLL 模式（W-B28/W-B29）
   与 CEF109 出包（W-A07/W-P25）也已补齐。Windows on ARM 真机运行验证不具备条件
   （无设备），标记未测、不跟进；x64 主机运行 ARM64 程序报 `WinError 216`，C01 因此
   按架构 SKIP。ARM64 没有 WGL，Skia 恒走 CPU 绘制；步骤与剩余项见
   `build/testing/docs/arm64-test-plan.md`。
6. `bin/` 被多架构共用，切换架构后仍需手工清理另一种架构的 exe/dll，否则打包会因 PE
   架构校验失败（这是预期保护，不是缺陷）。工具链/VS 版本切换已由 `build.py` 自动清理
   `out/`、`lib/`、`build/build_temp` 与 `bin/` 中的编译产物（W-B31），无需手工处理。
   **CMake 与 MSBuild 解决方案共用 `lib/<arch>/<Config>`**：MSBuild DLL 模式会把第三方
   库覆盖为 `/MD`，之后改用 CMake 静态构建时 Ninja 不会因库被外部覆盖而重新归档，可能
   报 `LNK2038`（RuntimeLibrary 不匹配）。两种构建方式交替前应先删除该配置目录下的
   `*.lib`/`*.exp`/`*.pdb`（或整个 `lib/<arch>/<Config>`），再由 CMake 重新生成。
7. MinGW 默认并行度在内存较小的机器上可能 OOM，回归时优先 `--jobs 2`/`--jobs 3`。
8. Unix 台账第 8～13 条（2026-10-29 复核）：**代码修复均已就位，运行期验证缺少 Unix 环境
   （未测、不跟进，不再列入待办）**。逐条结论：
   - 第 8 条 SDL3 stamp 去掉配置分量：已确认 `cmake/duilib_deps_run.cmake`
     `_duilib_sdl_stamp_value()` 只在变体名非空时（Windows）追加 `|<变体名>`，不再单独
     记录配置；Unix 变体名为空，stamp 连分隔符都不追加（与升级前的旧 stamp 一致）。
     Unix 的 SDL3 固定按 Release 构建共享库，产物与 duilib 的 Debug/Release 无关。
   - 第 9 条 Skia 绝对路径链接：已确认 `cmake/duilib_common.cmake` 在库目录不含生成器
     表达式时（含 Unix 单配置）调用 `_duilib_resolve_static_libs()`，把
     `svg/skshaper/skottie/sksg/jsonreader/skia` 解析为绝对路径，Ninja 因此把库文件
     记为链接依赖；多配置生成器下仍保留库名交给链接器解析。
   - 第 10 条 CEF 跟踪目录：已确认 `cmake/duilib_cef.cmake` 的 `_duilib_cef_tracked_dir()`
     按平台返回（Windows 为 `libcef_win[_109]`，Unix 为 `libcef_linux`）。
   - 第 11 条 SDL ref 对齐：已确认 `_duilib_ensure_git_ref()` 在构建前把本地仓库切到清单
     ref（本地已有分支/远端跟踪分支时不联网），stamp 含源码提交，切换后必然重建一次。
   - 第 12 条补丁归档刷新：补丁归档改为随仓库提交（`build/skia_patch/`），不再从
     外部仓库恢复或拉取；`_duilib_skia_patch_sha1()` 读取归档内 `SHA1.txt`，
     `_duilib_skia_patch_verify()` 与清单 Skia 提交比对，不一致直接报错；归档缺失且
     需要重建时报错并提示用 `git checkout -- build/skia_patch` 恢复（已有产物时仅告警）。
   - 第 13 条 `--skia-ref` 分支：已确认 `build.py doctor` 的 `_check_source_ref()` 只读
     `rev-parse` 做状态报告，不 fetch、不 checkout；实际切换只在 `deps`/构建阶段由
     `_duilib_ensure_git_ref()` 完成，不会留在 detached HEAD。
   说明：2026-10-28 的 Linux 虚拟机、macOS 真机复测跑过 Release/Debug 双配置构建与出包
   （第 8/9 条的运行场景已被覆盖），但当时没有单独记录「第二次 `deps` 不重建 SDL3」
   「改 Skia 后示例重新链接」这两个观测点；Windows 侧对应逻辑（补丁归档校验、ref 切换、
   stamp 复用）已在 §7 的回归中实测。本轮起不再把这几条列入待办，后续有 Unix 环境时
   可按上述命令顺带复测。
9. **Windows 示例包的包内启动冒烟（C10）**：已关闭。2026-10-29 的 6 个示例包
   （x64 Release 静态 CEF / +SDL / 无 CEF，x64 Debug 与 Release 的 DLL + SDL + CEF，
   x86 Release + SDL）全部 `[PASS] C10 examples.smoke`，`--verify` 均 SHA 全匹配；
   DLL 回归后已恢复静态构建并清理 `bin/duilib*.dll`（P3-1、P3-2 完成）。
10. **x86 + SDL3 组合缺库**：已关闭（2026-10-29）。`build.py build --config Release
    --arch x86 --sdl` 会按 x86 重建 SDL3（当时为 `../SDL3` 单目录；现行布局为
    `<deps-root>/SDL3/msvc.x86.release` 等按“架构 × 配置 × 运行库”划分的变体，
    stamp 含架构与 CRT），
    出包 W-P27（844 条目 / 128.2 MB），`--verify` 与 SDK 测试（PASS=16 FAIL=0 SKIP=3）
    通过，C10 启动成功（P3-2 完成，P0-1 收口）。
11. **`build/` 脚本控制台输出**：已关闭（2026-10-29，P3-3）。`build.py`、`pack.py`、
    `release.py`、`autotest.py` 与 `sdk_package_test.py` 的运行期消息与 `--help`
    改为简易双语：简体（`zh`/`zh_CN`/`zh_Hans`）显示中文，其余区域（含
    `zh_TW`/`zh_HK`/`zh_Hant`）显示英文；文案集中在 `cmake/i18n/messages.json`，
    五个入口均支持 `--lang`，语言在 argparse 之前解析。`PYTHONIOENCODING=ascii`
    下 `--help` 与列表命令（加 `--lang en`）无中文，`python3 build/build.py test`
    229 个用例通过（补丁机制调整后移除 7 个旧用例）；原任务中的两个 `.sh` 已随 `build/legacy/` 清理删除。
    `release.py` 的 `check`/`package`/`finalize`/`clean` 全流程已于 2026-10-29 实测
    通过（含失败路径，P3-5 完成，记录见 `Packaging-Follow-Up-Items.md`）。

## 8. 回归执行顺序建议

1. `build.py test`，确认构建/打包脚本自身无回归。
2. Windows 默认 x64 Debug 全量构建，作为基线。
3. 按 W-B02 ~ W-B15 逐项构建，每项后立即出包并 `pack.py --verify`；示例包再执行一次
   `sdk_package_test.py --run-examples`（Windows 的 C10 已覆盖 Release 静态 CEF / SDL /
   无 CEF 与 Debug/Release DLL 五包，新增组合仍应按同一口径补测）。
4. 切换工具链/架构前清理 `bin/*.exe`、`bin/*.dll` 与 `lib/<arch>/<Config>`；
   CMake ↔ MSBuild 交替构建时同样先清理该 `lib` 目录，避免残留另一种运行库的第三方库。
5. Windows 完成后执行 G-01 ~ G-05 通用命令分支。
6. Linux、FreeBSD、macOS 按各自矩阵执行；三者的 Release/Debug 构建、出包、包测试与
   示例启动均已覆盖（见 §3、§4、§5）；FreeBSD 的 CEF 负向验证（`--with-cef` 报错）同样
   纳入回归。
7. 回归结束恢复默认 x64 Debug 构建，并重新生成最终包校验。
