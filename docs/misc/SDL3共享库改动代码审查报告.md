# SDL3 共享库改动代码审查报告

- 审查日期：2026-12-02
- 审查对象：工作区未提交改动（对应 `nim_duilib_commit_msg.txt` / `nim_duilib_commit_msg2.txt` 描述的
  “修复 DLL 模式下子窗口无法绘制”改动集，24 个修改文件 + 1 个新增
  `build/testing/sdl_dll_link_check.py`；审查后已按意见恢复为“非 DLL 静态 SDL3、DLL 共享 SDL3”）
- 审查结论：主线逻辑自洽，未发现会导致主流程构建失败的明显错误；发现的一致性问题已在后续修复中全部处理
- 说明：本报告现作为审查与修复记录保留，所有待处理项已关闭

## 一、验证结果

| 验证项 | 结果 |
| :--- | :--- |
| `python -m unittest discover -s build/testing` | 393 tests OK（skipped=2） |
| `python build/testing/sdl_dll_link_check.py` | 6 项全部 PASS |

---

## 二、需要关注的问题

### 1. `build.py doctor` 与 CMake 的 SDL 前缀判定（已修复）

原先 `_sdl_prefix_ok()` 与 CMake 的判定口径不一致：doctor 可能接受只有
`SDL3-static.lib` 的前缀，而 CMake 在 DLL 模式下只认 `SDL3.lib` + `bin/SDL3.dll`。

现已将判定提取为模块级 [build.py](../../build/build.py#L1414-L1429) 的
`_doctor_sdl_prefix_ok(prefix, toolchain, dll_mode)`，与
[duilib_sdl_prefix_ready](../../cmake/duilib_sdl_variants.cmake)
保持同口径：

- 静态模式：头文件 + `SDL3-static.lib` / `libSDL3.a`，不要求 `bin/SDL3.dll`；
- DLL 模式：头文件 + `SDL3.lib` / `libSDL3.dll.a`，并要求同前缀的 `bin/SDL3.dll`。

新增 [test_build.py](../../build/testing/test_build.py) 的 `DoctorSdlPrefixTests`
（5 个用例），覆盖静态/共享、缺少 DLL、模式错配与缺少头文件等场景。

### 2. VS 属性表路线：SDL 不向示例暴露（已确认，保留原样）

[BinCommonSettings.props](../../msvc/PropertySheets/BinCommonSettings.props)
在 `EnableDuilibDll=1` 时不添加 `$(SDLLibDir)` / `$(SDLLibs)`，这是**预期设计**：
SDL 属于 duilib 库的内部实现，除 ChildWindow 这个特例（子窗口由用户自行用 SDL
接口渲染）外，各示例不应直接依赖 SDL 头文件或库。

因此不再给公共属性表补 SDL 链接项，`BinCommonSettings.props` 保持原样；
ChildWindow 这类特例由示例自身（或用户工程）单独处理 SDL 依赖。

### 3. 旧 SDL 前缀的迁移兼容性（已修复）

此前 CMake 与 [SDLSettings.props](../../msvc/PropertySheets/SDLSettings.props) 不再识别
`msvc.x64.debug` / `.md` / `.mdd` 旧前缀，且 `pack.py` 保留静态库兼容探测，形成
“能打旧包但 CMake 拒绝该前缀”的不对称。

现已在恢复“非 DLL 静态 SDL3”时同步恢复变体命名规则：CMake 与 `SDLSettings.props`
重新识别 `msvc.<arch>.<debug|release>[.md|.mdd]`，非 DLL 模式继续使用旧的静态前缀；
`pack.py` 在构建模式明确时按 `static` / `shared` 精确选择库文件，仅在模式未知的
测试调用中保留兼容探测，不再与构建侧冲突。

### 4. 注释/文案残留（已修复）

以下内容已同步为最终行为：

- [duilib_root_options.cmake](../../cmake/duilib_root_options.cmake#L431-L441) 恢复
  “按架构 × 配置 × 运行库 / `SDL3-static.lib`、`libSDL3.a`”的静态模式说明；
- [tests/CMakeLists.txt](../../tests/CMakeLists.txt#L1658-L1660) 明确“仅 DLL 模式复制
  `SDL3.dll`，静态模式不复制”；
- [pack.py](../../build/pack.py#L2291) 的 MANIFEST 改为
  “库文件（静态库 .lib/.a 或 SDL3 导入库）”；
- [duilib_deps_run.cmake](../../cmake/duilib_deps_run.cmake) 恢复按配置安装变体前缀的
  注释（DLL 模式仍按配置区分）；
- [sdl_dll_link_check.py](../../build/testing/sdl_dll_link_check.py#L5-L6) 的
  docstring 改为“六种元数据组合”。

### 5. 测试运行库复制目录的隐含假设（已修复）

[tests/CMakeLists.txt](../../tests/CMakeLists.txt#L1663-L1699) 原先按
`CMAKE_CURRENT_BINARY_DIR`（多配置加 `/$<CONFIG>`）推导测试 exe 目录，依赖
“未设置 `CMAKE_RUNTIME_OUTPUT_DIRECTORY`”这一前提。

现已改为对每个测试可执行目标使用 `$<TARGET_FILE_DIR:目标>` 生成复制命令：
无论默认输出目录、全局 `CMAKE_RUNTIME_OUTPUT_DIRECTORY` 还是目标级
`RUNTIME_OUTPUT_DIRECTORY`，`SDL3.dll` 都会落到 exe 实际所在目录；所有复制命令
放在同一个自定义目标内串行执行，避免并行写同一文件的偶发失败。

---

## 三、已确认正确的关键点

- `duilib_add_sdl_runtime_copy()` 的全局属性去重、`duilib` 目标 order-only 依赖，以及
  仅在 DLL 模式注册复制目标，能覆盖整树构建 / `--target X` / `--no-examples`
  三种路径，静态模式不产生额外目标。
- `duilib_sdl_lib_names` 按 `DUILIB_DLL` 在静态库与共享导入库之间切换，且各工具链
  只认自己的文件名；`duilib_sdl_prefix_ready` 仅在 DLL 模式追加 `bin/SDL3.dll` 检查。
- `pack.py` 的 `sdl_kind` 已按实际收集到的库文件判定为 `shared`，DLL + shared 时
  `nim_duilib.props` / `nim_duilibConfig.cmake` 才补链导入库，旧静态包不补链，避免第二份
  SDL 状态。
- `SDL3.dll` 由 `collect_sdl` 收集并自动进入 `runtime_dlls`，`nim_duilib_copy_runtime`
  会复制；`INCLUDE_RUNTIME_DLLS` 未重复收集。
- 5 个测试目标的 `if(NOT DUILIB_DLL)` 守卫位置正确，未误伤同一 `if(WIN32)` 块里的
  `test_gl_window_smoke`、`test_sdl_raster_direct`。

---

## 四、修复后的预期布局

### 4.1 设计原则

- Windows 上 SDL3 的形态由 **`DUILIB_DLL`** 决定，而不是“Windows 一律共享”：
  - `DUILIB_DLL=OFF`：静态 duilib，继续使用**静态 SDL3**，运行期不产生、也不依赖 `SDL3.dll`；
  - `DUILIB_DLL=ON`：duilib.dll 与调用方各持一份 SDL 状态会导致子窗口无法绘制，因此**仅此模式**使用共享 SDL3
    （导入库 + `SDL3.dll`），保证进程内只有一份 SDL 状态。
- MSVC 目录名恢复“架构 × 配置 × 运行库”维度：
  `msvc.<arch>.<debug|release>`，`DUILIB_MD=ON`（/MD、/MDd）时再追加 `.md` / `.mdd`。
- MinGW 的 CRT 由工具链决定，继续沿用与配置无关的 release 变体，且始终静态链接 SDL3。
- 非 Windows（Linux / macOS / 其他 Unix）保持现状：单前缀、Release 共享库，不参与 Windows 的变体规则。

### 4.2 Windows + MSVC 预期目录结构

| 构建模式 | 配置 | 运行库 | 安装目录 | lib | 运行期依赖 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `DUILIB_DLL=OFF` | Release | /MT | `SDL3/msvc.<arch>.release` | `lib/SDL3-static.lib` | 无 |
| `DUILIB_DLL=OFF` | Debug | /MTd | `SDL3/msvc.<arch>.debug` | `lib/SDL3-static.lib` | 无 |
| `DUILIB_DLL=OFF` + `DUILIB_MD=ON` | Release | /MD | `SDL3/msvc.<arch>.release.md` | `lib/SDL3-static.lib` | 无 |
| `DUILIB_DLL=OFF` + `DUILIB_MD=ON` | Debug | /MDd | `SDL3/msvc.<arch>.debug.mdd` | `lib/SDL3-static.lib` | 无 |
| `DUILIB_DLL=ON` | Release | /MD | `SDL3/msvc.<arch>.release.md` | `lib/SDL3.lib`（导入库） | `bin/SDL3.dll` |
| `DUILIB_DLL=ON` | Debug | /MDd | `SDL3/msvc.<arch>.debug.mdd` | `lib/SDL3.lib`（导入库） | `bin/SDL3.dll` |

说明：

- `<arch>` 为 `x86` / `x64` / `arm64`。
- 静态模式下四种 CRT 组合各自使用独立变体，互不共用，避免 /MT 与 /MD 产物混用。
- 共享模式只允许 `DUILIB_DLL=ON`（该选项本身也要求 MSVC 并隐含 /MD），目录仍按配置区分
  （`.md` / `.mdd`），但库文件名变为导入库 `SDL3.lib`，并额外提供 `bin/SDL3.dll`。
- 多配置生成器一次 `deps` 准备需要同时产出 Debug / Release 对应的变体；
  `/MT` 与 `/MD` 也各产一份。

### 4.3 Windows + MinGW 预期目录结构（始终静态 SDL3）

| 环境 | 编译器 | 安装目录 | lib | 运行期依赖 |
| :--- | :--- | :--- | :--- | :--- |
| 独立 MinGW-w64 | gcc | `SDL3/mingw64-gcc.<arch>.release` | `lib/libSDL3.a` | 无 |
| 独立 MinGW-w64 | llvm | `SDL3/mingw64-llvm.<arch>.release` | `lib/libSDL3.a` | 无 |
| MSYS2 MINGW64 | gcc | `SDL3/gcc.msvcrt.<arch>.release`（首选） | `lib/libSDL3.a` | 无 |
| MSYS2 UCRT64 / CLANG64 | gcc / llvm | `SDL3/gcc.<arch>.release` / `SDL3/llvm.<arch>.release` | `lib/libSDL3.a` | 无 |

- Debug / Release 共用同一份 release 变体（MinGW 无 /MT 与 /MD 切换）。
- `DUILIB_DLL=ON` 仅支持 MSVC，MinGW 不会进入共享 SDL3 路径。

### 4.4 非 Windows 预期目录结构（保持现状）

| 平台 | 安装目录 | 库文件 | 运行期依赖 |
| :--- | :--- | :--- | :--- |
| Linux | `SDL3/`（单前缀） | `lib/libSDL3.so`（安装也可能落在 `lib64`） | 系统 / rpath 解析 |
| macOS | `SDL3/` | `lib/libSDL3.dylib` | 系统 / rpath 解析 |
| 其他 Unix | `SDL3/` | `lib/libSDL3.so` | 系统 / rpath 解析 |

### 4.5 就绪判定与打包预期

| 模式 | 前缀就绪条件 | 打包标识 | 是否收集 `SDL3.dll` |
| :--- | :--- | :--- | :--- |
| Windows 非 DLL（MSVC 静态） | `include/SDL3/SDL.h` + `lib/SDL3-static.lib` | `sdl_kind=static` | 否 |
| Windows MinGW（静态） | `include/SDL3/SDL.h` + `lib/libSDL3.a` | `sdl_kind=static` | 否 |
| Windows DLL（MSVC 共享） | `include/SDL3/SDL.h` + `lib/SDL3.lib` + `bin/SDL3.dll` | `sdl_kind=shared` | 是 |
| 非 Windows | `include/SDL3/SDL.h` + `lib/libSDL3.so`（或 `.dylib`） | `sdl_kind=shared` | 不涉及 |

相应联动预期：

- `duilib_sdl_prefix_ready` / `build.py doctor` / `pack.py` 的“就绪”“静态/共享”判定必须一致；
  静态模式下不得因为缺少 `bin/SDL3.dll` 而判定不可用。
- 复制 `SDL3.dll` 的 CMake 目标、CTest 运行库准备目标、VS 属性表复制目标、打包运行时 DLL 列表
  都只在 **DLL 模式** 生效。
- SDK 接入元数据与属性表按 `sdl_kind` 分派：
  - `static`：链接 `SDL3-static.lib`（MinGW 为 `libSDL3.a`），不复制、不声明 `SDL3.dll`；
  - `shared`：链接 `SDL3.lib` 导入库，并复制 / 声明 `bin/SDL3.dll`。

### 4.6 修复记录（以下调整均已落地）

| 修复前实现 | 实际调整 |
| :--- | :--- |
| [duilib_sdl_variant_name](../../cmake/duilib_sdl_variants.cmake#L38-L52) 固定 `msvc.<arch>.release` | 恢复 `msvc.<arch>.<debug\|release>[.md\|.mdd]`，并让 `DUILIB_DLL=ON` 走共享、`OFF` 走静态 |
| [duilib_sdl_lib_names](../../cmake/duilib_sdl_variants.cmake#L54-L62) 只认 `SDL3.lib` / `libSDL3.dll.a` | 按模式返回 `SDL3-static.lib` / `SDL3.lib`（MinGW 为 `libSDL3.a`） |
| [deps 构建](../../cmake/duilib_deps_run.cmake#L956-L961) 无条件 `SDL_SHARED=ON`、只构建 Release | 非 DLL 用 `SDL_STATIC=ON`，DLL 用 `SDL_SHARED=ON`；MSVC 按配置/CRT 构建对应变体 |
| [prefix_ready](../../cmake/duilib_sdl_variants.cmake#L84-L100) 无条件要求 `bin/SDL3.dll` | 仅共享模式要求 DLL；静态模式只校验头文件与静态库 |
| [运行库复制](../../cmake/duilib_common.cmake#L501-L530) 无条件复制 DLL | 仅在 `DUILIB_DLL=ON` 时创建复制目标 |
| [CTest 运行库准备](../../tests/CMakeLists.txt#L1663-L1680) 无条件复制 DLL | 仅在 `DUILIB_DLL=ON` 时复制 |
| [SDLSettings.props](../../msvc/PropertySheets/SDLSettings.props#L19-L40) 只按平台选变体、固定 `SDL3.lib`、总是复制 DLL | 恢复按“平台 × 配置 × 运行库”选变体；静态模式链接 `SDL3-static.lib`，仅 DLL 模式复制 DLL |
| [pack.py](../../build/pack.py#L1151-L1158) 共享优先、静态仅作兼容探测 | 按实际构建模式识别 `static` / `shared`，并相应生成元数据与运行时 DLL 列表 |
| [pack.py](../../build/pack.py#L1246-L1274) 共享模式强制要求 `bin/SDL3.dll` | 仅 `shared` 要求 DLL；`static` 收集 `SDL3-static.lib` / `libSDL3.a` |
| [build.py doctor](../../build/build.py#L1414-L1429) 复用打包侧宽松判定 | 与 CMake 就绪判定同口径（静态/共享分别校验） |

---

## 五、后续处理建议

| 优先级 | 事项 | 状态 |
| :--- | :--- | :--- |
| 高 | 按 `DUILIB_DLL` 恢复“静态模式静态 SDL3、DLL 模式共享 SDL3”的分层 | 已完成 |
| 高 | 恢复 MSVC 的“架构 × 配置 × 运行库”变体命名与静态库名；MinGW / 非 Windows 保持原规则 | 已完成 |
| 中 | 对齐 `build.py doctor`、CMake、`pack.py` 的就绪与 static/shared 判定，并补单测 | 已完成（新增 `DoctorSdlPrefixTests` 5 个用例） |
| — | VS 属性表不向示例暴露 SDL（属库内部实现；ChildWindow 特例由示例自行处理） | 已确认 |
| 低 | 更新过期注释与 MANIFEST 文案 | 已完成 |
| 低 | 测试 SDL3.dll 复制目录改为按实际输出目录推导 | 已完成（`$<TARGET_FILE_DIR:目标>`） |

> 本报告对应的修复已完成（2026-12-02），保留作为审查与修复记录。
