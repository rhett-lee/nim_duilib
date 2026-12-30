简体中文 | [English](Package-Manager-Usage.en.md)

# 通过 vcpkg / Conan 使用 nim_duilib

> 文档日期：2026-12-30
> 适用对象：已经用 vcpkg 或 Conan 管理第三方依赖、希望以「包」的形式引入 nim_duilib 的工程
> 关联文档：[SDK 使用说明](Release-Deployment.md)（直接解压 SDK 包）、[配方维护与验证](misc/Package-Manager-Recipes.md)（改配方、升版本、跑验证时看这份）

本文只讲**使用者**要做的事：怎么装、怎么在 CMake 里接、有哪些硬约束。
下文命令按顺序复制即可执行，需要替换的只有两处占位符：

- `<nim_duilib 仓库>`：本仓库在你机器上的路径（例如克隆下来的目录）
- `<vcpkg 安装路径>`：vcpkg 的根目录（含 `vcpkg.exe` 与 `scripts/`）

---

## 1. 先选一条接入方式

| 方式 | 适合 | 需要准备 | 当前状态 |
| :--- | :--- | :--- | :--- |
| SDK 包（7z） | 只想尽快跑起来，不想碰构建 | 解压 + CMake/VS | 已随 Release 发布 |
| vcpkg（overlay port） | 工程已用 vcpkg 管依赖 | vcpkg + overlay 配置 | 配方在仓库内可用；**未提交 vcpkg registry** |
| Conan 2 | 工程已用 Conan，或需要 CI 缓存/二进制复用 | conan ≥ 2、ninja | 配方在仓库内可用；**未发布到 ConanCenter 或任何公共 remote** |
| NuGet（Windows / VS） | 只用 Visual Studio、不想装 vcpkg/Conan | `.nupkg` + 本地目录或私有 feed | 可用；包由维护者用 `packaging/nuget` 生成，**未发布到 nuget.org** |
| 源码级（FetchContent / CPM） | CI 里从源码构建，或需要改库本身 | git + 首次编译 Skia | 可用，见第 7 节 |
| 源码构建 | 需要修改库本身 | 编译器 + 首次编译 Skia | 见 [build/README](../build/README.md) |

**结论**：只是想用库 → 用 SDK 包（[SDK 使用说明](Release-Deployment.md)）；
工程已有包管理器 → 按本文接入；两者都没有 → 直接用 SDK 包，不要为了用库先引入 vcpkg/Conan。

---

## 2. 两种方式共同的硬约束

1. **C++20**：消费端工程必须开启 C++20。
2. **Windows 上是 `/MT`（静态 CRT）**：库与 Skia 都按 `/MT` 构建。消费端必须同样用
   `/MT`，否则链接阶段报 `LNK2038: RuntimeLibrary 不匹配`。vcpkg 用静态 triplet、
   Conan 用 `-s compiler.runtime=static` 就是为对齐这一条。
3. **运行期资源**：`bin/resources/`（主题、图片、字体）必须随可执行文件分发；Windows 上
   使用 WebView2 且 duilib 为动态 loader 构建（本仓库 CMake 构建的 vcpkg/Conan 包均如此）
   时，还需要把 `WebView2Loader.dll` 放到可执行文件同级。vcpkg 可用
   `nim_duilib_copy_runtime()` 自动复制（见 3.1）；Conan 需自行从包内 `bin/` 复制
   （见 5.4）。
4. **CEF 不随包提供**：需要网页控件时用 SDK 的 `-cef` 包，或按
   [CEF 文档](CEF.md) 自行接入。
5. **Debug/Release 分开发包**：Windows 的 Debug 与 Release 是不同二进制，分别安装。
6. **建议单配置生成器**（Ninja / Unix Makefiles）：本库的 CMake 包配置按单配置安装，
   多配置生成器（VS 解决方案）会在配置阶段给出「单配置包」警告，链接可能混用运行库。

---

## 3. 写一个最小可运行工程（两种方式通用）

在任意空目录里建下面三个文件，后面 vcpkg / Conan 都用它。

### 3.1 `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(myapp CXX)

find_package(nim_duilib CONFIG REQUIRED)
add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE nim_duilib::duilib)
target_compile_features(myapp PRIVATE cxx_std_20)

# 运行期资源（主题/图片/字体，Windows 还有 WebView2Loader.dll）复制到可执行文件旁
include("${nim_duilib_DIR}/nim_duilibHelpers.cmake")
nim_duilib_copy_runtime(myapp RESOURCES)
```

### 3.2 `main.cpp`

```cpp
#include "duilib/duilib.h"
#include "duilib/duilib_version.h"
#include "duilib/Core/GlobalManager.h"

#include <cstdio>

int main()
{
    std::printf("duilib version: %d.%d.%d.%d\n",
                DUILIB_VER_MAJOR, DUILIB_VER_MINOR, DUILIB_VER_PATCH, DUILIB_VER_BUILD);
    ui::GlobalManager& manager = ui::GlobalManager::Instance();
    std::printf("GlobalManager address: %p\n", static_cast<const void*>(&manager));
    return 0;
}
```

### 3.3 期望输出

```
duilib version: <版本>
GlobalManager address: 0x...
```

能打印出这两行，说明头文件、静态库、链接依赖（Skia / SDL3 / 系统库）都通了；
资源是否就位可用 `nim_duilib_copy_runtime` 复制后的 `resources/` 目录验证。

---

## 4. vcpkg

### 4.1 一次性：把 overlay 指到本仓库

目前没有提交到 vcpkg 官方 registry，必须让 vcpkg 从本仓库的 `packaging/vcpkg/ports` 读配方。
在**工程根目录**新建（或合并进已有的）`vcpkg-configuration.json`：

```json
{
  "overlay-ports": [
    "<nim_duilib 仓库>/packaging/vcpkg/ports"
  ]
}
```

> 这里写绝对路径最稳妥；如果你的工程与本仓库是兄弟目录，也可以写相对路径
> （如 `../nim_duilib/packaging/vcpkg/ports`），但要注意相对的是该配置文件所在目录。

### 4.2 声明依赖

manifest 模式（推荐）——`vcpkg.json`：

```json
{
  "name": "myapp",
  "version": "0.1.0",
  "dependencies": [
    "nim-duilib"
  ]
}
```

overlay port 直接提供仓库内的版本；需要 SDL 特性时写成 `"nim-duilib[sdl3]"`
（Windows 上默认关闭，非 Windows 由包的依赖自动引入）。

### 4.3 安装依赖

```bash
vcpkg install --triplet x64-windows-static
```

- 必须用**静态 triplet**（与 `/MT` 对齐）；`x64-windows` 会在链接阶段报 `LNK2038`
- 首次会编译 Skia，约 30–60 分钟；之后再装其他工程直接命中二进制缓存

### 4.4 配置并构建本工程

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=<vcpkg 安装路径>/scripts/buildsystems/vcpkg.cmake \
  -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build build
./build/myapp          # Windows: .\build\myapp.exe
```

Windows 上从「x64 Native Tools」或 VS 开发者命令提示符执行，保证 `cl.exe` 可用。

### 4.5 平台与 triplet

| 平台 | triplet | 说明 |
| :--- | :--- | :--- |
| Windows x64 | `x64-windows-static` | 已实测 |
| Windows x86 | `x86-windows-static` | 已实测（overlay `-rel` triplet，见配方文档） |
| Windows arm64 | `arm64-windows-static` | 未实测 |
| Linux | `x64-linux` 等静态 triplet | 仅静态；构建期需要 `gn`，消费端需要 freetype/fontconfig/X11 开发包 |
| macOS | `x64-osx` / `arm64-osx` 静态 | 构建期需要 `brew install gn`；字体走 CoreText |

完整实测矩阵与 overlay triplet 写法见 [配方维护与验证](misc/Package-Manager-Recipes.md)。

---

## 5. Conan 2

### 5.1 一次性：在本机建包

```bash
# 工具链（pip 用户级安装的入口在 ~/.local/bin）
python3 -m pip install --user conan ninja
export PATH="$HOME/.local/bin:$PATH"

# 建包：Skia（非 Windows 还有 SDL3）由配方自动准备，首次约 30–60 分钟，之后复用
conan create "<nim_duilib 仓库>/packaging/conan" \
  -s build_type=Release -s compiler.cppstd=20
```

Windows 上补运行库设置（与 `/MT` 对齐），并在 VS 开发者命令提示符里执行：

```powershell
conan create "<nim_duilib 仓库>\packaging\conan" -s build_type=Release `
  -s compiler.runtime=static -s compiler.cppstd=20
```

依赖缓存在 `~/.nim_duilib/deps`（可用 `NIM_DUILIB_DEPS_ROOT` 改），不会每次重建 Skia。

### 5.2 声明依赖

工程根目录的 `conanfile.txt`：

```
[requires]
nim-duilib/<版本>

[generators]
CMakeDeps
CMakeToolchain

[layout]
cmake_layout
```

> `<版本>` 填你本机建出的那个：`conan list "nim-duilib/*"` 可查（与
> `duilib/duilib_version.h` 里的版本号一致）。

### 5.3 安装依赖

```bash
# Linux / macOS
conan install . --build=missing -s build_type=Release -s compiler.cppstd=20

# Windows 追加运行库设置
conan install . --build=missing -s build_type=Release `
  -s compiler.runtime=static -s compiler.cppstd=20
```

### 5.4 配置并构建本工程

`CMakeToolchain` 会生成 CMake preset，直接用：

```bash
cmake --preset conan-release
cmake --build --preset conan-release
./build/Release/myapp      # 生成器不同则路径略有差异，可在 build/ 下找
```

Windows 上使用 WebView2 时，CMake 构建的 duilib 为动态 loader：请把 Conan 包目录
（`conanfile.py` 的 `package_folder`）中的 `bin/resources/` 复制到可执行文件旁的
`resources/`，并把 `bin/WebView2Loader.dll` 复制到可执行文件同级。

### 5.5 多机 / CI

目前没有公共 Conan remote，包只存在于**建包那台机器**的本地缓存。其他机器或 CI 复用：

- 每台机器 `conan create` 一次（Skia 缓存后约 7–10 分钟），或
- `conan upload nim-duilib/<版本> -r <你的 remote>` 推到你自己的 Artifactory /
  conan_server，之后消费端直接 `conan install --requires=nim-duilib/<版本>`

---

## 6. NuGet（Windows / MSVC）

适合只用 Visual Studio 的工程：`PackageReference` 一行接入，不需要 vcpkg/Conan。

### 6.1 包 ID

每个 NuGet 包只含一种架构 + 一种配置（由 SDK 包名推导，见
[packaging/nuget/README.md](../packaging/nuget/README.md)）：

| SDK 产物 | 包 ID |
| :--- | :--- |
| `-win-x64` | `nim_duilib.win-x64` |
| `-win-x64-debug` | `nim_duilib.win-x64.debug` |
| `-win-x86` | `nim_duilib.win-x86` |
| `-win-arm64` | `nim_duilib.win-arm64` |
| `-win-x64-dll` | `nim_duilib.win-x64.dll` |

### 6.2 配置包源

包由维护者用 `python3 packaging/nuget/make_nuget.py <SDK 包>` 生成（默认输出到
`dist/<版本>/`）。放在本地目录或私有 feed 时，在你的工程根目录加 `nuget.config`：

```xml
<configuration>
  <packageSources>
    <add key="local" value="<nupkg 所在目录>" />
  </packageSources>
</configuration>
```

### 6.3 引用

`.vcxproj` 里加（或直接在 VS 的「管理 NuGet 程序包」里搜包 ID）：

```xml
<ItemGroup>
  <PackageReference Include="nim_duilib.win-x64" Version="<版本>" />
</ItemGroup>
```

NuGet 会自动导入 `build/native/<包 ID>.targets`，它转手导入 SDK 的 property sheet：
include/lib/manifest、MSVC 运行库对齐、`bin/*.dll` 复制规则与解压 SDK 包完全一致。
需要复制主题资源时再加一行属性：

```xml
<PropertyGroup>
  <NimDuilibCopyResources>1</NimDuilibCopyResources>
</PropertyGroup>
```

### 6.4 限制

- 只支持 **Windows + MSVC**（NuGet 的自动导入只对 MSBuild 生效；MinGW 与 Linux/macOS 用 SDK 包或 vcpkg/Conan）
- **单配置**：Debug 用 `.debug` 包，Release 用默认包；混用会在链接期报 `LNK2038`
- **单架构**：VS 的 `Win32` 对应 SDK 的 `x86`，架构不匹配由 property sheet 在校验阶段报错
- 不含 CEF

---

## 7. 源码级接入：FetchContent / CPM

不装包管理器、也不想手工解压 SDK 时，可以让 CMake 直接拉取本仓库源码一起构建，
Skia 由依赖目标自动准备。适合 CI 从源码构建，或需要修改库本身的场景。

### 7.1 FetchContent

```cmake
include(FetchContent)
set(DUILIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)   # 只要库，不编示例
set(DUILIB_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(DUILIB_DEPS_MODE auto CACHE STRING "" FORCE)     # 构建时自动准备 Skia

FetchContent_Declare(nim_duilib
    GIT_REPOSITORY https://github.com/rhett-lee/nim_duilib.git
    GIT_TAG v<版本>
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(nim_duilib)

add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE nim_duilib::duilib)

# 运行期资源（主题/图片/字体）复制到可执行文件旁
add_custom_command(TARGET myapp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${nim_duilib_SOURCE_DIR}/bin/resources"
            "$<TARGET_FILE_DIR:myapp>/resources")
```

### 7.2 CPM.cmake

先 `include(CPM.cmake)`，然后一行：

```cmake
CPMAddPackage("gh:rhett-lee/nim_duilib@v<版本>")
target_link_libraries(myapp PRIVATE nim_duilib::duilib)
```

`DUILIB_BUILD_EXAMPLES` / `DUILIB_BUILD_TESTS` / `DUILIB_DEPS_MODE` 可用
`CPMAddPackage(... OPTIONS "DUILIB_DEPS_MODE auto" "DUILIB_BUILD_EXAMPLES OFF")`
传入。

### 7.3 注意

- 首次构建会编译 Skia（30–60 分钟），产物默认落在仓库同级的 `skia/`，可用
  `DUILIB_DEPS_ROOT` 指到缓存目录复用
- Windows 上库与 Skia 由同一套工具链构建，不存在 `/MT` 与预编译包不一致的问题
- 依赖模式要写 `auto`：`prepare` 只生成依赖目标（`duilib_deps`）就结束配置，
  不会生成 `duilib` 目标，取不到 `nim_duilib::duilib` 别名
- `GIT_TAG` / `@v<版本>` 用发版时创建的 tag（`v<版本>`）
- 只想用库、不想编译的，请回到 SDK 包或 NuGet，不要选这条

---

## 8. 两种方式对照

| 项 | vcpkg | Conan |
| :--- | :--- | :--- |
| 依赖来源 | 官方 registry + 本仓库 overlay port | 本仓库 recipe + 本机/自建 remote |
| Skia / SDL3 由谁编译 | port 自己编（构建期可见） | 配方自动准备（`~/.nim_duilib/deps`） |
| Windows 运行库 | 选静态 triplet | `-s compiler.runtime=static` |
| 二进制复用 | 全局 binary cache / CI 缓存 | 本地缓存 + 自己的 remote |
| 首次构建成本 | 编译 Skia（约 30–60 分钟） | 同左（只在第一次） |
| CEF | 不支持 | 不支持 |

NuGet 只覆盖 Windows + MSVC（没有依赖解析、Skia 已静态入包），接入方式见第 6 节。

---

## 9. 常见问题

| 现象 | 原因 | 处理 |
| :--- | :--- | :--- |
| `vcpkg install nim-duilib` 报找不到 port | 未提交官方 registry | 按 4.1 配 `overlay-ports` |
| `LNK2038: RuntimeLibrary 不匹配` | 消费端用了动态 CRT | vcpkg 换静态 triplet；Conan 加 `-s compiler.runtime=static` |
| `Unknown requirement nim-duilib/...`（Conan） | 本机没建过包，也没配置 remote | 先按 5.1 `conan create`，或配置自建 remote |
| CMake 报 `Could not find a package configuration file provided by "nim_duilib"` | 没带 vcpkg toolchain，或没跑 `conan install` | vcpkg：加 `-DCMAKE_TOOLCHAIN_FILE=...`；Conan：先 `conan install` 再用 `--preset conan-release` |
| 程序启动找不到资源 / 无主题 | 没复制 `bin/resources` | 确认 `CMakeLists.txt` 里有 `nim_duilib_copy_runtime(myapp RESOURCES)` |
| 界面能起但没文字（Linux） | 缺 fontconfig 或中文字体 | 见 [环境准备](../build/docs/environment.md)（Linux 一节） |
| 找不到 `WebView2Loader.dll`（Windows） | duilib 为动态 loader 构建，但运行时文件没复制 | vcpkg 确认调用了 `nim_duilib_copy_runtime()`；Conan 需手工把包内 `bin/WebView2Loader.dll` 复制到可执行文件同级 |
| 想用网页控件 | 包不含 CEF | 用 SDK 的 `-cef` 包，见 [CEF](CEF.md) |
| `conan: command not found` | pip 用户级安装，入口不在 PATH | `export PATH="$HOME/.local/bin:$PATH"` |
| `NU1101: 找不到包 nim_duilib.win-x64` | 没配本地 feed，或包还没生成/上传 | 先跑 `packaging/nuget/make_nuget.py`，再按 6.2 配 `nuget.config` |
| NuGet 引用后 `LNK2038` | Debug 工程引了 Release 包（或反之），或架构不匹配 | 按配置引用 `.debug` 包；x86 工程用 `nim_duilib.win-x86` |

---

## 10. 相关文档

- [SDK 使用说明](Release-Deployment.md)：解压即用的接入方式（推荐给初次使用者）
- [配方维护与验证](misc/Package-Manager-Recipes.md)：改配方、升版本、跑 vcpkg/Conan 验证
- [发布 checklist](Release-Checklist.md)：发布者自检（含 vcpkg / Conan 验证步骤）
- [环境准备](../build/docs/environment.md)（从源码编译，非 SDK 使用必需）：各平台系统依赖、gn、freetype、X11、wayland 等
