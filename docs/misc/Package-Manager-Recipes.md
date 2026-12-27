# 包管理器 recipe 初稿（vcpkg / Conan）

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
- 安装走 `build/pack.py` 产出 SDK 包，再按 SDK 布局落到包目录——因此包内
  `include/`、`lib/`、`bin/`、`lib/cmake/nim_duilib/` 与 GitHub Release 资产一致，
  下游 `find_package(nim_duilib CONFIG REQUIRED)` 直接可用。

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
3. **仓库没有 `install()` 规则，且 SDK 是单配置的**
   库产物固定落在 `lib/<arch>/<Config>`，一个 SDK 包只对应一种配置与一种工具链；
   这与 vcpkg “一个 triplet 同时提供 Release/Debug 两套”的默认模型冲突，
   也与 Conan 的多配置模型冲突。

据此，初稿采用的方案是：

> **依赖预置 + 源码编译 + 复用 SDK 打包脚本安装。**
> 调用方先按 `build.py deps` 准备好 Skia，再告诉 recipe 去哪里找。
> 注意：vcpkg 构建 port 时会过滤环境变量，实际生效的是端口目录内的
> `skia-path.txt`（第一行源码树根、第二行 `out/` 下的变体名，见第四节）；
> 环境变量方式仅在其它构建入口下有效。

## 三、已知差距（提交社区前必须补齐）

| # | 差距 | 影响 | 建议做法 |
| :-: | :--- | :--- | :--- |
| 1 | ~~`SHA512` 占位值~~ | 已解决 | 已填入 tag `v1.0.2026.1225` 的真实校验值 |
| 2 | 依赖靠预置路径（`skia-path.txt`），不符合 vcpkg “依赖即 port”的模型 | vcpkg 主仓库不会接受 | 新增 `nim-duilib-skia` port：拉取 Skia 源码（版本取自 `cmake/third_party_versions.json`）、解压 `build/skia_patch/*.src.zip`、用 gn + ninja 构建对应变体 |
| 3 | 只安装单一配置 | `x64-windows` 默认要 Release + Debug | portfile 已按 `VCPKG_BUILD_TYPE` 强制单配置（未指定时只构建 Release），Debug 需 `VCPKG_BUILD_TYPE=debug` 另装一次 |
| 4 | CEF 未纳入 | 有 WebView 需求的用户拿不到 CEF 版本 | CEF 需要整包二进制发行版（约 300 MB）+ 编译 wrapper，建议先只在 SDK 发布包里提供，recipe 保持 `DUILIB_ENABLE_CEF=OFF` |
| 5 | 平台依赖声明不完整 | `x64-linux`/`x64-osx` 缺 freetype/fontconfig/X11，且非 Windows 平台 SDL3 被强制开启（`cmake/duilib_root_options.cmake`），SDL3 库也不在 `lib/` 下 | vcpkg 侧补 `freetype`、`fontconfig`、`sdl3` 依赖并由 CMake 消费；Conan 侧补对应 `requires` |
| 6 | Conan 侧未提供 `test_package` | `conan create` 不做消费端验证 | vcpkg 侧已提供 `test_package/`；Conan 侧按同样思路补 |
| 7 | 上游 `install()` 规则缺失 | 两个 recipe 都得靠 `pack.py` 绕行 | 长期建议给 5 个库与头文件补 `install()`/导出目标，recipe 即可回归标准写法（改动较大，需单独评估） |
| 8 | ~~运行库与 triplet 的匹配~~ | 已解决 | 按 `VCPKG_CRT_LINKAGE` 传 `DUILIB_MD`、按 `VCPKG_LIBRARY_LINKAGE` 传 `DUILIB_DLL`；Skia 变体须与 CRT 一致（`/MT` → `*.release`，`/MD` → `*.release.md`） |
| 9 | ~~vcpkg post-build 检查 6 项告警~~ | 已解决 | 安装 `usage`、声明 `VCPKG_POLICY_DLLS_IN_STATIC_LIBRARY` / `MISMATCHED_NUMBER_OF_BINARIES`，CMake 配置保留 `lib/cmake/nim_duilib` 并跳过位置检查（`vcpkg_cmake_config_fixup` 会破坏包根推导，不可用） |

其中 1、8、9 已完成；6 的 vcpkg 侧已完成、Conan 侧待补；2、3、7 会改动构建系统，建议按“先自维护 overlay → 再尝试上游 PR”的节奏推进。

## 四、vcpkg 本地验证

vcpkg 构建 port 时会**过滤环境变量**，因此 `NIM_DUILIB_SKIA_ROOT` 这类变量在 portfile
里读不到。本地验证改用端口目录内的 `skia-path.txt`（第一行 Skia 源码树、第二行
`out/` 下的变体名，文件已被 `.gitignore` 忽略；提交主仓库前必须删除该旁路）：

```text
packaging\vcpkg\ports\nim-duilib\skia-path.txt
E:\develop\skia
llvm.x64.release
```

**第二行必须与 triplet 的 CRT 一致**，否则包内会混入另一种运行库的 Skia：

| triplet | 运行库 | Skia 变体（Release / Debug） |
| :--- | :--- | :--- |
| `x64-windows-static` | `/MT` | `llvm.x64.release` / `llvm.x64.debug` |
| `x64-windows-static-md` | `/MD` | `llvm.x64.release.md` / `llvm.x64.debug.mdd` |
| `x64-windows`（DLL） | `/MD` | `llvm.x64.release.md` / `llvm.x64.debug.mdd` |

用 overlay 安装：

```powershell
# 静态库 /MT
E:\develop\vcpkg\vcpkg.exe install nim-duilib `
  --overlay-ports=<仓库>\packaging\vcpkg\ports --triplet x64-windows-static

# 动态库（DLL + /MD）
E:\develop\vcpkg\vcpkg.exe install nim-duilib `
  --overlay-ports=<仓库>\packaging\vcpkg\ports --triplet x64-windows
```

Debug 需独立的安装根（vcpkg 对同 triplet 同 ABI 只装一次）：

```powershell
$env:VCPKG_BUILD_TYPE = 'debug'
E:\develop\vcpkg\vcpkg.exe install nim-duilib `
  --overlay-ports=<仓库>\packaging\vcpkg\ports --triplet x64-windows-static `
  --x-install-root=E:\develop\vcpkg\installed-debug
```

下游接入：

```cmake
find_package(nim_duilib CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE nim_duilib::duilib)
```

## 五、Conan 本地验证

```powershell
$env:NIM_DUILIB_SKIA_ROOT = "E:\develop\skia"
$env:NIM_DUILIB_SKIA_VARIANT = "llvm.x64.release"
conan create packaging/conan --build=missing
```

下游接入（`conanfile.txt`）：

```text
[requires]
nim-duilib/1.0.2026.1225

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

## 六、如何测试验证

分三层，从便宜到贵；前两层不需要安装 vcpkg。

### 6.1 静态检查（秒级）

```powershell
python -m json.tool packaging/vcpkg/ports/nim-duilib/vcpkg.json   # vcpkg.json 合法性
python -m py_compile packaging/conan/conanfile.py                 # recipe 语法
```

再核对版本三处一致：`vcpkg.json` 的 `version-string`、`conanfile.py` 的 `version`、
`duilib/duilib_version.h` 推导出的版本号（当前均为 `1.0.2026.1225`）。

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
| Debug /MTd | `x64-windows-static` + `VCPKG_BUILD_TYPE=debug` + 独立 `--x-install-root` | `llvm.x64.debug` | 通过：安装 539 文件，消费端 Debug 编译 + 运行通过（exit 0） |
| Release /MD | `x64-windows-static-md` | `llvm.x64.release.md` | 通过：安装 539 文件，消费端编译 + 链接 + 运行通过（exit 0） |
| 动态库 | `x64-windows` | `llvm.x64.release.md` | 通过：安装 539 文件（`bin/duilib.dll` + 导入库），消费端运行 exit 0 |
| 无 Skia 预置 | — | — | 按预期报 “需要预置 Skia 源码树” 的 FATAL_ERROR |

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
  `x64-windows-static-md`（静态库 + `/MD`）在 Release 下均可用，Debug 已验证
  `x64-windows-static`；
- `sdl3` 特性不可用：上游从 `<deps>/SDL3` 变体目录取库，不走 `find_package(SDL3)`，
  vcpkg 的 `sdl3` port 无法直接消费，需上游 CMake 改造；
- CEF 固定 `DUILIB_ENABLE_CEF=OFF`；
- 非 Windows triplet、`conan create` 未实测。

### 6.4 当前验证不到的部分

### 6.4 尚未覆盖的部分

- CEF：portfile 固定关闭，接入方式见第三节差距表；
- 非 Windows triplet（Linux/macOS/FreeBSD）未实测；
- `conan create` 未实跑，验证方式与 6.2 一致（`_lib_dir()` + `package()` 复制布局）。

## 七、版本维护约定

- `vcpkg.json` 的 `version-string` 与 `packaging/conan/conanfile.py` 的 `version`
  都必须等于 `duilib/duilib_version.h` 推导出的版本号（当前 `1.0.2026.1225`）；
- vcpkg portfile 的 `REF` 使用 `v${VERSION}`，与 GitHub Release 的 tag 一致；
- Skia 版本以 `cmake/third_party_versions.json` 的 `skia.default` 为准，
  后续做“全自动 Skia”时要从这里取值，禁止在 recipe 里另写一份。
