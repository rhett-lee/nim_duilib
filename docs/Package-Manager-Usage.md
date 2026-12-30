简体中文 | [English](Package-Manager-Usage.en.md)

# 通过 vcpkg / Conan 使用 nim_duilib

> 文档日期：2026-12-30
> 适用对象：已经用 vcpkg 或 Conan 管理第三方依赖、希望以「包」的形式引入 nim_duilib 的工程
> 关联文档：[SDK 使用说明](Release-Deployment.md)（直接解压 SDK 包）、[配方维护与验证](misc/Package-Manager-Recipes.md)（改配方、升版本、跑验证时看这份）

本文只讲**使用者**要做的事：怎么装、怎么在 CMake 里接、有哪些硬约束。
配方本身的实现、版本基线与验证流程见 [配方维护与验证](misc/Package-Manager-Recipes.md)。

---

## 1. 先选一条接入方式

| 方式 | 适合 | 需要准备 | 当前状态 |
| :--- | :--- | :--- | :--- |
| SDK 包（7z） | 只想尽快跑起来，不想碰构建 | 解压 + CMake/VS | 已随 Release 发布 |
| vcpkg（overlay port） | 工程已用 vcpkg 管依赖 | vcpkg + overlay 配置 | 配方在仓库内可用；**未提交 vcpkg registry** |
| Conan 2 | 工程已用 Conan，或需要 CI 缓存/二进制复用 | conan ≥ 2、ninja | 配方在仓库内可用；**未发布到 ConanCenter 或任何公共 remote** |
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
   还需要 `WebView2Loader.dll`。两个包管理器都提供复制 helper（见下文）。
4. **CEF 不随包提供**：需要网页控件时用 SDK 的 `-cef` 包，或按
   [CEF 文档](CEF.md) 自行接入。
5. **Debug/Release 分开发包**：Windows 的 Debug 与 Release 是不同二进制，分别安装。

---

## 3. vcpkg

### 3.1 一次性：把 overlay 指到本仓库

因为目前没有提交到 vcpkg 的官方 registry，必须让 vcpkg 从本仓库的 `packaging/vcpkg/ports` 读配方。
在**你的工程根目录**新建（或合并进已有的）`vcpkg-configuration.json`：

```json
{
  "overlay-ports": [
    "E:/develop/nim_duilib/packaging/vcpkg/ports"
  ]
}
```

`overlay-ports` 里填本仓库的绝对路径（或相对你的工程、能解析到的路径）。

### 3.2 声明依赖

manifest 模式（推荐）——在你的 `vcpkg.json` 里加：

```json
{
  "name": "myapp",
  "version": "0.1.0",
  "dependencies": [
    { "name": "nim-duilib", "version>=": "1.0.2026.1230" }
  ]
}
```

然后安装（**必须是静态 triplet**）：

```bash
vcpkg install --triplet x64-windows-static
```

需要 SDL 特性时用 `nim-duilib[sdl3]`（Windows 上默认关闭；非 Windows 由包的依赖自动引入）。

### 3.3 CMake 接入

```cmake
find_package(nim_duilib CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE nim_duilib::duilib)

# 把 bin/resources（Windows 还有 WebView2Loader.dll）复制到可执行文件旁边
include("${nim_duilib_DIR}/nim_duilibHelpers.cmake")
nim_duilib_copy_runtime(myapp RESOURCES)
```

### 3.4 平台与 triplet

| 平台 | triplet | 说明 |
| :--- | :--- | :--- |
| Windows x64 | `x64-windows-static` | 已实测 |
| Windows x86 | `x86-windows-static` | 已实测（overlay `-rel` triplet，见配方文档） |
| Windows arm64 | `arm64-windows-static` | 未实测 |
| Linux | `x64-linux` 等静态 triplet | 仅静态；构建期需要 `gn`，消费端需要 freetype/fontconfig/X11 开发包 |
| macOS | `x64-osx` / `arm64-osx` 静态 | 构建期需要 `brew install gn`；字体走 CoreText |

完整实测矩阵与 overlay triplet 的写法见 [配方维护与验证](misc/Package-Manager-Recipes.md)。

---

## 4. Conan 2

### 4.1 一次性：在本机建包

```bash
# 工具链（pip 用户级安装的入口在 ~/.local/bin）
python3 -m pip install --user conan ninja
export PATH="$HOME/.local/bin:$PATH"

# 建包：Skia 与 SDL3 由配方自动准备，首次约 30–60 分钟，之后复用
conan create <仓库路径>/packaging/conan -s build_type=Release -s compiler.cppstd=20
```

Windows 上再补一个运行库设置（与 `/MT` 对齐）：

```powershell
conan create <仓库路径>\packaging\conan -s build_type=Release `
  -s compiler.runtime=static -s compiler.cppstd=20
```

依赖缓存在 `~/.nim_duilib/deps`（可用 `NIM_DUILIB_DEPS_ROOT` 改），不会每次重建 Skia。

### 4.2 消费端声明

在你的工程里放 `conanfile.txt`：

```
[requires]
nim-duilib/1.0.2026.1230

[generators]
CMakeDeps
CMakeToolchain

[layout]
cmake_layout
```

安装：

```bash
conan install . --build=missing -s build_type=Release -s compiler.cppstd=20
```

### 4.3 CMake 接入

与 vcpkg 完全一致（同一个 CMake 包名与 helper）：

```cmake
find_package(nim_duilib CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE nim_duilib::duilib)
include("${nim_duilib_DIR}/nim_duilibHelpers.cmake")
nim_duilib_copy_runtime(myapp RESOURCES)
```

### 4.4 多机 / CI

目前没有公共 Conan remote，包只存在于**建包那台机器**的本地缓存。要在其他机器或 CI 复用：

- 每台机器 `conan create` 一次（Skia 缓存后约 7–10 分钟），或
- `conan upload nim-duilib/1.0.2026.1230 -r <你的 remote>` 推到你自己的 Artifactory /
  conan_server，之后消费端直接 `conan install --requires=nim-duilib/1.0.2026.1230`

---

## 5. 两种方式对照

| 项 | vcpkg | Conan |
| :--- | :--- | :--- |
| 依赖来源 | 官方 registry + 本仓库 overlay port | 本仓库 recipe + 本机/自建 remote |
| Skia / SDL3 由谁编译 | port 自己编（构建期可见） | 配方自动准备（`~/.nim_duilib/deps`） |
| Windows 运行库 | 选静态 triplet | `-s compiler.runtime=static` |
| 二进制复用 | 全局 binary cache / CI 缓存 | 本地缓存 + 自己的 remote |
| 首次构建成本 | 编译 Skia（约 30–60 分钟） | 同左（只在第一次） |
| CEF | 不支持 | 不支持 |

---

## 6. 常见问题

| 现象 | 原因 | 处理 |
| :--- | :--- | :--- |
| `vcpkg install nim-duilib` 报找不到 port | 未提交官方 registry | 按 3.1 配 `overlay-ports` |
| `LNK2038: RuntimeLibrary 不匹配` | 消费端用了动态 CRT | vcpkg 换静态 triplet；Conan 加 `-s compiler.runtime=static` |
| `Unknown requirement nim-duilib/...`（Conan） | 本机没有建过包，也没有配置 remote | 先按 4.1 `conan create`，或配置自建 remote |
| 程序启动找不到资源 / 无主题 | 没复制 `bin/resources` | 调用 `nim_duilib_copy_runtime(myapp RESOURCES)` |
| 界面能起但没文字（Linux） | 缺 fontconfig 或中文字体 | 见 [Linux 依赖](../build/docs/linux-dependencies.md) |
| 找不到 `WebView2Loader.dll`（Windows） | 运行时资源没复制 | 同资源复制那条；或用不带 WebView2 的构建 |
| 想用网页控件 | 包不含 CEF | 用 SDK 的 `-cef` 包，见 [CEF](CEF.md) |
| `conan: command not found` | pip 用户级安装，入口不在 PATH | `export PATH="$HOME/.local/bin:$PATH"` |

---

## 7. 相关文档

- [SDK 使用说明](Release-Deployment.md)：解压即用的接入方式（推荐给初次使用者）
- [配方维护与验证](misc/Package-Manager-Recipes.md)：改配方、升版本、跑 vcpkg/Conan 验证
- [发布 checklist](Release-Checklist.md)：发布者自检（含 vcpkg / Conan 验证步骤）
- [Linux 系统依赖](../build/docs/linux-dependencies.md)：gn、freetype、X11、wayland 等
