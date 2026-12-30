# 编译产物目录结构（SDL3 / Skia / lib）

> 导航：[build 文档索引](../README.md)

本文列出 nim_duilib 在各类工具链、配置和链接模式下，SDL3 依赖、Skia 依赖以及
本项目库产物的预期目录结构，便于编译后快速核对结果。英文版：
[artifact-layout.en.md](artifact-layout.en.md)。

## 1. 约定

| 记号 | 含义 |
| :--- | :--- |
| `<repo>` | 仓库根目录，即本文件所在的 `nim_duilib` 目录 |
| `<deps>` | 依赖根目录，默认为 `<repo>/..`；可用 `build.py --deps-root` 或 `DUILIB_DEPS_ROOT` 覆盖 |
| `<arch>` | `x86` / `x64` / `arm64`；VS 的 `Win32` 对应 `x86`，`ARM64` 对应 `arm64` |
| `<Config>` | `Debug` / `Release`；CMake 还支持 `RelWithDebInfo` / `MinSizeRel` |
| `MT` / `MD` | MSVC 运行库；`DUILIB_DLL=ON` 隐含 `/MD`（Debug 为 `/MDd`） |
| DLL 模式 | `DUILIB_DLL=ON`，仅支持 Windows MSVC；其余模式均为静态 duilib |

SDL3 与 Skia 的安装目录只由“工具链 + 架构 + 配置 + 运行库/链接模式”决定，
不依赖当前工作目录。目录名中的配置统一使用小写 `debug` / `release`。

## 2. SDL3：`<deps>/SDL3`

未启用 SDL（`DUILIB_ENABLE_SDL=OFF`，`build.py` 默认关闭）时不需要本节目录，
也不会有 `SDL3.dll`；启用时按下面的规则检查。

### 2.1 Windows + MSVC（含 clang-cl）

| 构建模式 | 配置 | 运行库 | 安装目录 | 库文件 | 运行期要求 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 静态 duilib | Release | `/MT` | `SDL3/msvc.<arch>.release` | `lib/SDL3-static.lib` | 无 |
| 静态 duilib | Debug | `/MTd` | `SDL3/msvc.<arch>.debug` | `lib/SDL3-static.lib` | 无 |
| 静态 duilib + `DUILIB_MD=ON` | Release | `/MD` | `SDL3/msvc.<arch>.release.md` | `lib/SDL3-static.lib` | 无 |
| 静态 duilib + `DUILIB_MD=ON` | Debug | `/MDd` | `SDL3/msvc.<arch>.debug.mdd` | `lib/SDL3-static.lib` | 无 |
| DLL duilib | Release | `/MD` | `SDL3/msvc.<arch>.release.md` | `lib/SDL3.lib`（导入库） | `bin/SDL3.dll` |
| DLL duilib | Debug | `/MDd` | `SDL3/msvc.<arch>.debug.mdd` | `lib/SDL3.lib`（导入库） | `bin/SDL3.dll` |

说明：

- 静态模式的四种 CRT 组合各用独立目录，`/MT` 与 `/MD` 产物不会混用。
- 静态 `/MD` 与 DLL 模式共用 `.md` / `.mdd` 目录，但内容形态不同（静态库 vs
  导入库 + DLL）。切换模式时依赖 stamp 会触发重建并替换目录内容，两者不能同时保留。
- 多配置生成器一次 `deps` 准备会同时产出 Debug / Release 变体；单配置只准备当前配置。

### 2.2 Windows + MinGW（始终静态 SDL3）

| 环境 | 编译器 | 安装目录 | 库文件 |
| :--- | :--- | :--- | :--- |
| 独立 MinGW-w64 | gcc | `SDL3/mingw64-gcc.<arch>.release`（回退 `gcc.<arch>.release`） | `lib/libSDL3.a` |
| 独立 MinGW-w64 | llvm | `SDL3/mingw64-llvm.<arch>.release`（回退 `llvm.<arch>.release`） | `lib/libSDL3.a` |
| MSYS2 MINGW64 | gcc | `SDL3/gcc.msvcrt.<arch>.release`（首选，回退 `gcc.<arch>.release`） | `lib/libSDL3.a` |
| MSYS2 UCRT64 | gcc | `SDL3/gcc.<arch>.release` | `lib/libSDL3.a` |
| MSYS2 CLANG64 | llvm | `SDL3/llvm.<arch>.release` | `lib/libSDL3.a` |

- MinGW 没有 `/MT`、`/MD` 切换，Debug / Release 共用同一份 release 变体，均不需要 DLL。
- `DUILIB_DLL=ON` 仅支持 MSVC，MinGW 不会进入共享 SDL3 路径。

### 2.3 非 Windows（Linux / macOS / 其他 Unix）

| 平台 | 安装目录 | 库文件 | 运行期要求 |
| :--- | :--- | :--- | :--- |
| Linux | `SDL3/`（单前缀） | `lib/libSDL3.so`，安装也可能落在 `lib64/libSDL3.so` | 系统库 / rpath 解析 |
| macOS | `SDL3/` | `lib/libSDL3.dylib` | 系统库 / rpath 解析 |
| 其他 Unix | `SDL3/` | `lib/libSDL3.so` | 系统库 / rpath 解析 |

非 Windows 只有一份 Release 共享库，Debug / Release 共用。

### 2.4 目录内容与检查点

```text
<deps>/SDL3/<variant>/          # 变体目录；非 Windows 直接是 <deps>/SDL3/
├── include/SDL3/SDL.h          # 头文件入口
├── lib/SDL3-static.lib         # 静态模式（MinGW 为 libSDL3.a）
├── lib/SDL3.lib                # DLL 模式：导入库
├── bin/SDL3.dll                # DLL 模式：运行期 DLL
├── cmake/                      # SDL3 的 CMake 配置
├── share/                      # pkgconfig 等
├── licenses/
└── .duilib-sdl                 # 依赖 stamp
```

检查要点：

- 静态模式必须有 `include/SDL3/SDL.h` 和 `lib/SDL3-static.lib`（MinGW 为
  `lib/libSDL3.a`），且**不需要** `bin/SDL3.dll`。
- DLL 模式必须有 `include/SDL3/SDL.h`、`lib/SDL3.lib` 和 `bin/SDL3.dll`，三者缺一不可。
- `build.py doctor --sdl` 会按当前模式和配置检查对应变体；`--dll` 时按 DLL 模式检查。

## 3. Skia：`<deps>/skia/out/<variant>`

Skia 始终以静态库形式提供，Debug / Release 通过目录区分；变体名与 SDL3 类似，
但 Windows MSVC 下固定使用 `llvm.` 前缀。

### 3.1 Windows + MSVC（含 clang-cl）

| 构建模式 | 配置 | 运行库 | 变体目录 | 库文件 |
| :--- | :--- | :--- | :--- | :--- |
| 静态 duilib | Release | `/MT` | `skia/out/llvm.<arch>.release` | `skia.lib` 及配套静态库 |
| 静态 duilib | Debug | `/MTd` | `skia/out/llvm.<arch>.debug` | `skia.lib` 及配套静态库 |
| 静态 duilib + `DUILIB_MD=ON` | Release | `/MD` | `skia/out/llvm.<arch>.release.md` | `skia.lib` 及配套静态库 |
| 静态 duilib + `DUILIB_MD=ON` | Debug | `/MDd` | `skia/out/llvm.<arch>.debug.mdd` | `skia.lib` 及配套静态库 |
| DLL duilib | Release | `/MD` | `skia/out/llvm.<arch>.release.md` | `skia.lib` 及配套静态库 |
| DLL duilib | Debug | `/MDd` | `skia/out/llvm.<arch>.debug.mdd` | `skia.lib` 及配套静态库 |

- 静态 `/MD` 与 DLL 模式共用 `.md` / `.mdd` 目录；Skia 本身始终是静态库，两种模式
  可以直接复用同一份产物。
- 多配置生成器会准备 Debug / Release 两份，单配置只准备当前配置。

### 3.2 Windows + MinGW（Debug / Release 共用 release 变体）

| 环境 | 编译器 | 变体目录 |
| :--- | :--- | :--- |
| 独立 MinGW-w64 | gcc | `skia/out/mingw64-gcc.<arch>.release`（回退 `gcc.<arch>.release`） |
| 独立 MinGW-w64 | llvm | `skia/out/mingw64-llvm.<arch>.release`（回退 `llvm.<arch>.release`） |
| MSYS2 MINGW64 | gcc | `skia/out/gcc.msvcrt.<arch>.release`（首选，回退 `gcc.<arch>.release`） |
| MSYS2 UCRT64 | gcc | `skia/out/gcc.<arch>.release` |
| MSYS2 CLANG64 | llvm | `skia/out/llvm.<arch>.release` |

MinGW 的 Skia 只有 release 变体，Debug / Release 共用。

### 3.3 非 Windows（只有 release 变体）

| 编译器 | 变体目录 |
| :--- | :--- |
| clang | `skia/out/llvm.<arch>.release`（回退 `gcc.<arch>.release`） |
| gcc | `skia/out/gcc.<arch>.release` |

### 3.4 目录内容与检查点

```text
<deps>/skia/out/<variant>/
├── skia.lib                    # MinGW / Unix 为 libskia.a
├── skcms.lib / svg.lib / skshaper.lib / skottie.lib /
│   sksg.lib / jsonreader.lib ...   # Skia 配套静态库（MSVC 为 .lib，其余为 .a）
├── args.gn / build.ninja / toolchain.ninja
├── obj/ / gen/                 # GN/Ninja 中间产物
├── .duilib-ref                 # Skia 源码版本 stamp
└── .duilib-crt                 # MSVC 运行库 stamp（如适用）
```

检查要点：

- 至少存在 `skia.lib`（MinGW / Unix 为 `libskia.a`）。
- 本项目实际链接 `svg`、`skshaper`、`skottie`、`sksg`、`jsonreader`、`skia`
  这些库，缺失时会在链接阶段报错。
- 目录中的 `obj/`、`gen/`、`build.ninja` 等是 Skia 的构建中间文件，不是本项目产物；
  打包时会收集该目录下全部 `.lib` / `.a`。

## 4. 本项目 `lib` 输出：`<repo>/lib`

### 4.1 CMake 构建（Windows，MSVC / MinGW）

库目录：`<repo>/lib/<arch>/<Config>/`

| 构建模式 | 主要文件 |
| :--- | :--- |
| 静态 duilib | `duilib.lib`、`duilib-zlib.lib`、`duilib-png.lib`、`duilib-webp.lib`、`duilib-cximage.lib` |
| DLL duilib | `duilib.lib`（导入库）、`duilib.exp`，以及上述第三方静态库 |
| 启用 CEF | 额外有 `libcef_dll_wrapper.lib`（使用 CEF 109 时为 `libcef_dll_wrapper_109.lib`） |

- 库文件名不带 `_d`，Debug / Release 由目录区分。
- MinGW 下扩展名为 `.a`（如 `libduilib.a`、`libduilib-zlib.a`），目标名与 MSVC 相同。
- MSVC 下通常还会在同目录生成 `*.pdb`。
- Skia 库留在 `<deps>/skia/out/<variant>/`，SDL3 库留在 `<deps>/SDL3/<variant>/lib/`，
  **不会**复制到本目录。

CMake 构建树默认在 `<repo>/out/<arch>/<Config>/`，其中是编译中间文件，不是最终库目录。

### 4.2 CMake 构建（Linux / macOS）

库目录：`<repo>/lib/<Config>/`

| 构建模式 | 主要文件 |
| :--- | :--- |
| 静态 duilib | `libduilib.a`、`libduilib-zlib.a`、`libduilib-png.a`、`libduilib-webp.a`、`libduilib-cximage.a` |
| 启用 CEF | 额外有 `libcef_dll_wrapper.a` |

Linux / macOS 不支持 `DUILIB_DLL`（Windows MSVC 专用），因此没有导入库形态。

### 4.3 Visual Studio 解决方案

库目录：`<repo>/lib/<arch>/<Configuration>/`

- `<arch>` 由 `DuilibLibPlatform` 决定：`Win32` → `x86`，`x64` → `x64`，
  `ARM64` → `arm64`。
- 静态模式：`duilib.lib` 及第三方静态库，文件名同样不带 `_d`。
- DLL 模式：`duilib.lib`（导入库）位于同一目录，运行期 DLL 位于 `<repo>/bin/`。
- 第三方库文件名以各 `.vcxproj` 为准，但目录规则与上表一致。

### 4.4 运行期 `bin/` 目录

CMake 与 VS 的可执行程序、DLL 和资源都输出到 `<repo>/bin/`（不再按配置分子目录）。

| 构建模式 | x64 / arm64 | x86 |
| :--- | :--- | :--- |
| DLL duilib（Release） | `bin/duilib.dll` | `bin/duilib32.dll` |
| DLL duilib（Debug） | `bin/duilib_d.dll` | `bin/duilib32_d.dll` |
| 静态 duilib | 无 `duilib*.dll` | 无 `duilib*.dll` |

其他文件：

- `bin/SDL3.dll`：仅 DLL 模式且启用 SDL 时存在；静态模式不复制。
- `bin/WebView2Loader.dll`：CMake 构建 WebView2 示例时复制到运行目录；Windows SDK 包也会随包（动态 loader 运行期需要）。
- `bin/resources/`：主题、语言文件等运行期资源。
- macOS 下示例输出为 `bin/<目标>.app` Bundle。

### 4.5 常见误判

- 在 `lib/<arch>/<Config>/` 找不到 `duilib_d.lib`：库文件名不带 `_d`，请检查
  `duilib.lib`。
- 静态模式找不到 `SDL3.dll`：这是预期行为，静态模式不依赖 DLL。
- DLL 模式找不到 `SDL3.dll`：先确认启用了 SDL 且执行过 `build.py deps --sdl --dll`；
  DLL 与静态 `/MD` 共用变体目录，切换模式后需要重新准备依赖。
- Skia 目录下有 `build.ninja`、`obj/` 等文件：它们是 Skia 的构建产物，不影响使用。
- 静态包被命名为 `-dll` 或提示缺少运行期 DLL：`bin/` 中残留了其它架构/配置的
  `duilib*.dll`。静态模式构建会自动清理这类文件（失败会重试并告警），也可以手工
  删除 `bin/duilib*.dll` 与 `bin/SDL3.dll` 后重新打包。`pack.py` 只按目标架构和
  配置精确匹配 DLL 名（x86 Debug 为 `duilib32_d.dll`）。

## 5. SDK 包内的 `lib/`（发布形态）

`pack.py` 生成的 SDK 包中，`lib/` 是**平面结构**，不再按架构 / 配置分子目录；
架构、配置与工具链由包名区分（如 `-x64`、`-debug`、`-mingw-gcc`）。

```text
<package>/
├── include/duilib/
├── lib/
│   ├── duilib.lib                 # MinGW / Unix 为 libduilib.a
│   ├── duilib-zlib.lib            # 第三方静态库
│   ├── duilib-png.lib
│   ├── duilib-webp.lib
│   ├── duilib-cximage.lib
│   ├── turbojpeg-static.lib       # 仅 Windows MSVC 静态包（DLL 包改为 bin/turbojpeg.dll）
│   ├── WebView2LoaderStatic.lib    # Windows 且未用 MinGW 时；MinGW 只带 .dll.lib
│   ├── libcef_dll_wrapper.lib     # 启用 CEF 时
│   ├── skia.lib 等 Skia 静态库     # Skia 构建产物（含 svg/skshaper/skottie/sksg/
│   │                              #   jsonreader/expat/skcms/skresources/
│   │                              #   bentleyottmann，配置脚本按需追加链接）
│   ├── SDL3-static.lib            # 非 DLL 模式且启用 SDL 时
│   ├── SDL3.lib                   # DLL 模式且启用 SDL 时
│   └── cmake/nim_duilib/          # CMake 包配置（安装树为 share/nim_duilib/）
├── bin/
│   ├── duilib.dll                 # DLL 模式
│   ├── SDL3.dll                   # DLL 模式且启用 SDL 时
│   ├── WebView2Loader.dll         # 使用动态 loader 时
│   └── resources/
└── msvc/
```

检查 SDK 时优先看包名后缀与 `MANIFEST.txt`，不要按 `lib/` 下是否存在配置子目录判断。
