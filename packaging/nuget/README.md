# nim_duilib 的 NuGet 打包

把 `build/pack.py` 产出的 **Windows + MSVC SDK 包**打成 NuGet 包（`.nupkg`），
让只用 Visual Studio 的工程用一行 `PackageReference` 接入，不必安装 vcpkg / Conan。

> English: `make_nuget.py` converts a Windows/MSVC SDK package (directory, `.zip` or
> `.7z`) into a NuGet package with a `build/native/` layout, so VS projects can consume
> it through `PackageReference`.

---

## 1. 用法

```bash
# 目录（build/pack.py 解压后的 SDK 包根目录）
python3 packaging/nuget/make_nuget.py dist/1.0.2026.1230/nim_duilib-1.0.2026.1230-win-x64

# 压缩包（.zip / .7z，7z 需要本机有 7-Zip）
python3 packaging/nuget/make_nuget.py dist/1.0.2026.1230/nim_duilib-1.0.2026.1230-win-x64.7z \
        --out dist/1.0.2026.1230

# 只看计划
python3 packaging/nuget/make_nuget.py <包> --dry-run

# 自定义包 ID / 版本（默认按包名与 VERSION 文件推导）
python3 packaging/nuget/make_nuget.py <包> --id nim_duilib.win-x64 --version 1.0.2026.1230
```

输出：`<out>/<包 ID>.<版本>.nupkg`（默认输出目录与输入相同）。

## 2. 包 ID 的推导规则

每个 NuGet 包只含**一种架构 + 一种配置**，因此包 ID 跟着 SDK 包名走：

| SDK 包目录 | NuGet 包 ID |
| :--- | :--- |
| `nim_duilib-<版本>-win-x64` | `nim_duilib.win-x64` |
| `nim_duilib-<版本>-win-x64-debug` | `nim_duilib.win-x64.debug` |
| `nim_duilib-<版本>-win-x86` | `nim_duilib.win-x86` |
| `nim_duilib-<版本>-win-arm64` | `nim_duilib.win-arm64` |
| `nim_duilib-<版本>-win-x64-dll` | `nim_duilib.win-x64.dll` |

## 3. 包内结构

```
[Content_Types].xml
_rels/.rels
<包 ID>.nuspec
build/native/<包 ID>.targets        ← 入口：Import SDK 自带的 property sheet
build/native/msvc/nim_duilib.targets
build/native/msvc/nim_duilib.props
build/native/msvc/nim_duilib.sdk.props
build/native/msvc/manifest/*.manifest
build/native/include/...            ← SDK 头文件
build/native/lib/...                ← 静态库与 CMake 包配置
build/native/bin/...                ← 运行期 DLL 与 resources
build/native/licenses/...
build/native/VERSION
```

- SDK 目录树原样放进 `build/native/`，因此 `NimDuilibDir`（props 里默认
  `$(MSBuildThisFileDirectory)..\`）正好指向 `build/native/`，include/lib/manifest
  路径推断不需要改动
- `build/native/<包 ID>.targets` 是 NuGet 的自动导入入口（C++ 工程的
  `PackageReference` 会导入 `build/native/<包ID>.props|.targets`），内容只有一句
  `Import` 到 `msvc/nim_duilib.targets`
- 不生成 `.props` 入口：SDK 的 props 由 targets 自动导入，重复导入会出现属性覆盖

## 4. 发布

```bash
# nuget.org（需要 API key）
nuget push dist/1.0.2026.1230/nim_duilib.win-x64.1.0.2026.1230.nupkg -Source https://api.nuget.org/v3/index.json -ApiKey <KEY>

# 私有 feed（Azure Artifacts / 本地目录）
dotnet nuget push <nupkg> --source <feed>
```

发布前建议在干净的 VS 工程里验证一遍：新建 C++ 控制台工程 → 加
`PackageReference` 与 `NimDuilibCopyResources=1` → 编译运行，确认能链接、能加载资源
（手写或命令行维护的 `.vcxproj` 还需设置 `NuGetTargetMoniker`，见第 5 节）。

已用重建后的 Skia 对 `win-x86-debug` / `win-arm64-debug` 的 SDK 包重新生成 `.nupkg`，并在
独立 NuGet 缓存中实际执行 `MSBuild /t:Restore` + 编译链接：x86 Debug 运行通过，arm64 Debug
交叉链接通过（无 arm64 真机）。注意 `.nupkg` 必须用当前 SDK（含匹配的 Skia）重新生成，
不能复用 Skia 更新前的旧包。

回归脚本（Windows + MSBuild，需先有对应架构/配置的库与 Skia 产物）：

```bash
# 默认覆盖 x86/arm64 的 Debug：重新 pack SDK -> make_nuget -> 隔离缓存还原/编译链接/运行
python build/testing/nuget_consumer_regression.py
python build/testing/nuget_consumer_regression.py --archs x86,arm64 --keep
python build/testing/nuget_consumer_regression.py --config Release --archs x64
```

脚本会校验 `.nupkg` 与新鲜 SDK 的 `skia.lib` 哈希一致、还原缓存中的 `skia.lib` 一致、
输出 PE 架构正确且 `NimDuilibCopyResources` 已复制资源；arm64 在 x64 主机上跳过运行。

## 5. 限制

- **只支持 Windows + MSVC**：NuGet 的自动导入只对 MSBuild 工程生效，MinGW 包
  （`.a` / `.dll.a`）没有对应接入方式；Linux / macOS 走 vcpkg / Conan 或 SDK 包
- **单配置**：Debug 与 Release 是两个包（`.debug` 后缀），同一工程按配置切换引用
- **单架构**：x86 / x64 / arm64 各自一个包，VS 的 `Win32` 对应 SDK 的 `x86`
- **不含 CEF**：`-cef` 产物不打 NuGet 包（CEF 运行时在子目录中，接入层无法自动部署，
  `make_nuget.py` 会直接拒绝；需要网页控件请用 SDK 的 `-cef` 包）
- **手写 vcxproj 的 `NuGetTargetMoniker`**：`.vcxproj` 需包含
  `<NuGetTargetMoniker>native,Version=v0.0</NuGetTargetMoniker>`，否则 MSBuild 的
  `ResolveNuGetPackageAssets` 会报找不到目标框架（通过 VS「管理 NuGet 程序包」添加引用后
  请确认该项已在工程文件中）
- 包内不含 `.pdb`（与 SDK 包一致）
