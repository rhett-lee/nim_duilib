# 手工验证交接清单

> 日期：2026-12-31
> 对应版本：`1.0.2026.1230`
> 范围：本机（Windows x64）无法完成、需要真实机器/外部系统配合的验证项。
> 关联文档：[test-matrix.md](test-matrix.md)、[sdk-package-test.md](sdk-package-test.md)、
> [Release-Checklist.md](../../../docs/Release-Checklist.md)、
> [Release-Publishing.md](../../../docs/Release-Publishing.md)、
> [Vcpkg-Support-Plan.md](../../../docs/misc/Vcpkg-Support-Plan.md)、
> [Package-Manager-Recipes.md](../../../docs/misc/Package-Manager-Recipes.md)

标记约定：`[x]` 已执行并有记录；`[ ]` 待手工执行；`[~]` 部分完成或缺少设备。

> 注意：`nuget_consumer_regression.py` 与 `vcpkg_registry_regression.py` 的消费端构建
> 仅支持 Windows + Visual Studio 生成器；Linux/macOS/FreeBSD 请使用下文对应手工步骤。
> 命令中的 `<版本>` 替换为当前版本（见 `duilib/duilib_version.h` 或 `build.py` 输出）。

---

## 0. 本机已完成（2026-12-31，Windows x64）

| 项目 | 命令/内容 | 结果 |
| :--- | :--- | :--- |
| 单元测试 | `python build/build.py test` | 533 项通过，2 项跳过（18.5s） |
| 属性别名检查 | `python build/check_attr_aliases.py --check` | 2729 个文件，0 错误，14 告警 |
| 文档检查 | `python build/testing/test_docs.py` | 2 项通过 |
| NuGet 回归 | `python build/testing/nuget_consumer_regression.py --archs x86` | PASS：重新打包、隔离还原、编译链接、运行、资源复制全部通过 |
| NuGet 回归 | `python build/testing/nuget_consumer_regression.py --archs arm64` | 编译链接 PASS；x64 主机无 arm64 真机，运行标记 SKIP-RUN |
| vcpkg 回归 | `python build/testing/vcpkg_registry_regression.py` | PASS：完整 registry `x-ci-verify-versions`、git registry manifest 解析、CMake toolchain 消费端编译运行（exit 0） |
| vcpkg 回归 | 同一工作目录重复执行 `--dry-run` | PASS |
| 远程 CI | 提交 `40fdb91d` 的 GitHub Actions Run #68 | success（ubuntu-latest / windows-latest 均通过） |
| 发布流程预检 | `python build/release.py flow --dry-run` | 在 `develop` 上按设计拒绝执行（flow 仅允许在 `main` 运行）；未执行真实发布 |

待推送状态：本地 `develop` 的 `f4c5df49` 尚未推送到 `origin`（2026-12-31 推送时
连接 github.com 失败，网络恢复后执行 T0）。

---

## 1. 待手工执行项

### T0 推送与远程 CI

- [ ] 推送当前提交并确认远程 CI：

```bash
git push origin develop
```

- [ ] 打开 GitHub Actions，确认 `CI` 工作流在 `ubuntu-latest` 与 `windows-latest` 均通过；
      记录运行链接到本文末尾的交接记录。
- 说明：`.github/workflows/ci.yml` 只做轻量的脚本与文档检查（XML 别名 + 全部
  `test_*.py` 单元测试）；完整编译矩阵不在该工作流中，见 T4/T5。

验收：两个 matrix job 均为 success；失败时根据注解中的 `test_*.py` 日志修复后重跑。

### T1 Linux x64 真机 / 虚拟机

参考：本文件同目录 [test-matrix.md](test-matrix.md) §3（旧基线 2026-10-28 已通过、
vcpkg `x64-linux` 2026-12-29 已通过；最新分支需在真机复测）。

- [ ] 环境自检与单元测试：

```bash
python3 build/build.py doctor
python3 build/build.py test
```

- [ ] Release 构建、示例出包与包测试（含 C10 启动示例）：

```bash
python3 build/build.py --config Release
python3 build/pack.py
python3 build/pack.py --with-examples
python3 build/testing/sdk_package_test.py \
  --package dist/nim_duilib-<版本>-linux-x64.tar.gz --out-dir ./temp
python3 build/testing/sdk_package_test.py \
  --package dist/nim_duilib-<版本>-linux-x64-examples.tar.gz \
  --run-examples --out-dir ./temp
```

- [ ] Debug 构建、示例出包与包测试：

```bash
python3 build/build.py --config Debug
python3 build/pack.py --config Debug
python3 build/pack.py --config Debug --with-examples
python3 build/testing/sdk_package_test.py \
  --package dist/nim_duilib-<版本>-linux-x64-examples-debug.tar.gz \
  --run-examples --out-dir ./temp
```

- [ ] CEF 示例包（按需；与旧矩阵保持一致时执行）：

```bash
python3 build/pack.py --with-examples --with-cef
python3 build/testing/sdk_package_test.py \
  --package dist/nim_duilib-<版本>-linux-x64-cef-examples.tar.gz --out-dir ./temp
```

- [ ] vcpkg 复测（portfile/versions 已更新）：按
      [Vcpkg-Support-Plan.md](../../../docs/misc/Vcpkg-Support-Plan.md) §6.2 执行完整
      `x64-linux` 安装与 `test_package`，确认输出 `duilib version:`、`GlobalManager address:`、
      `resources ok:`，退出码 0；记录 gcc/cmake/vcpkg 版本。
- [ ] 可选：clang Release 构建 `CC=clang CXX=clang++ python3 build/build.py`。

验收：doctor/test 无错误；Release/Debug 出包及 `sdk_package_test.py` 全部 PASS（C10 需
桌面会话）；CEF 包按需通过；vcpkg `x64-linux` 安装 + 消费端运行 exit 0。

### T2 macOS 真机（x64 + arm64）

参考：[test-matrix.md](test-matrix.md) §5（x64 旧基线 2026-10-28 已通过、vcpkg
`x64-osx` 2026-12-29 已通过）与 [Vcpkg-Support-Plan.md](../../../docs/misc/Vcpkg-Support-Plan.md) §6.3。

- [x] x64 真机历史基线：Release/Debug 构建、普通/CEF App Bundle 出包、包测试与
      `--run-examples` 已通过（2026-10-28）；`x64-osx` vcpkg 安装+消费端已通过（2026-12-29）。
- [ ] x64 最新分支复测：

```bash
python3 build/build.py doctor
python3 build/build.py test
python3 build/build.py
python3 build/pack.py --with-examples
python3 build/testing/sdk_package_test.py \
  --package dist/nim_duilib-<版本>-macos-x64-examples.tar.gz \
  --run-examples --out-dir ./temp
python3 build/build.py --config Debug
python3 build/pack.py --config Debug --with-examples
python3 build/testing/sdk_package_test.py \
  --package dist/nim_duilib-<版本>-macos-x64-examples-debug.tar.gz \
  --run-examples --out-dir ./temp
python3 build/pack.py --with-examples --with-cef
python3 build/testing/sdk_package_test.py \
  --package dist/nim_duilib-<版本>-macos-x64-cef-examples.tar.gz --out-dir ./temp
```

- [ ] `arm64-osx` 真机运行（此前仅交叉编译通过，缺少真机运行记录）：

```bash
# 在 Apple Silicon 真机上，按 Vcpkg-Support-Plan §6.3 构建/安装 arm64-osx 后：
# 确认 test_package 真实运行，而非只完成编译链接
./test_package
```

  - 验收：`duilib version:`、`GlobalManager address:`、`resources ok:` 输出正常，
    退出码 0；记录真机芯片型号、macOS 版本、CMake/编译器/vcpkg 版本。
  - 同时按需复测 macOS App Bundle（C11）与 UTI/rpath 相关场景
    （见 [sdk-package-test.md](sdk-package-test.md)）。

验收：x64 构建/出包/包测试（含 C10、`basic.app`）通过；`arm64-osx` 真机消费端运行 exit 0。

### T3 FreeBSD x64 真机 / 虚拟机

参考：[test-matrix.md](test-matrix.md) §4（旧基线 2026-10-29 已通过，最新分支需复测）。

- [ ] 自检与单元测试：

```bash
python3 build/build.py doctor
python3 build/build.py test
```

- [ ] Release / Debug 构建、出包与包测试：

```bash
python3 build/build.py
python3 build/pack.py --with-examples
python3 build/testing/sdk_package_test.py \
  --package dist/nim_duilib-<版本>-freebsd-x64-examples.tar.gz \
  --run-examples --out-dir ./temp
python3 build/build.py --config Debug
python3 build/pack.py --config Debug --with-examples
python3 build/testing/sdk_package_test.py \
  --package dist/nim_duilib-<版本>-freebsd-x64-examples-debug.tar.gz \
  --run-examples --out-dir ./temp
```

- [ ] 负向验证：`python3 build/pack.py --with-cef` 必须报错退出（FreeBSD 不支持 CEF，预期结果）。
- 说明：vcpkg 不支持 FreeBSD（未列入 `supports`），无需执行 vcpkg 步骤。

验收：doctor/test 无错误；Release/Debug 示例包 `sdk_package_test.py`（含 C10）通过；
`--with-cef` 按预期失败。

### T4 干净机器验证（Windows / Linux / macOS）

目标：确认新机器不依赖本机缓存，按文档即可一次完成环境预检、依赖准备、构建与测试。

- [ ] 在未安装项目依赖、无 `out/`、`lib/`、`bin/`、`../skia`、`../SDL3`、`../cef_binary`
      缓存的干净虚拟机/机器上操作。
- [ ] 环境预检负向检查：只装 Git 与 Python，先运行 `python3 build/build.py doctor`
      或直接 `python3 build/build.py build`，确认错误信息能列出缺少的编译器/CMake/系统包
      及安装指引（参见 `docs/environment.md` 对应平台）。
- [ ] 按 `docs/environment.md` 安装工具与系统包后执行：

```bash
python3 build/build.py doctor
python3 build/build.py                      # 首次会准备 Skia/SDL3/CEF，耗时较长
python3 build/build.py test
python3 build/pack.py --with-examples
python3 build/testing/sdk_package_test.py --package dist/<对应平台压缩包> --out-dir ./temp
```

- [ ] Windows 额外验证：`python3 build/build.py --config Debug`、`pack.py --with-examples`、
      `sdk_package_test.py --run-examples`；若需 CEF/SDL 组合，按 `docs/Release-Checklist.md`
      对应章节打包验证。
- [ ] 记录新机器的系统版本、工具链路径/版本、首次依赖准备耗时、任何需要补充的文档缺口。

验收：无缓存机器按文档一次完成 release 构建、单元测试、出包与包测试；预检负向检查给出
可读缺失清单和安装命令。

### T5 真实远端发布流程（人工执行，禁止随意触发）

参考：[Release-Checklist.md](../../../docs/Release-Checklist.md) 第 1–11 节、
[Release-Publishing.md](../../../docs/Release-Publishing.md)；Windows 自动主线为
`python3 build/release.py flow --yes`。

> 本机只在 `develop` 执行过 `flow --dry-run`：按设计被拒绝（flow 仅允许在 `main` 运行）。
> 未执行真实发布；`flow --yes` 会打 tag、push 并同步配方，必须由维护者在确认发版后执行。

- [ ] 确认发布决策与版本号，完成 [Release-Checklist.md](../../../docs/Release-Checklist.md)
      第 1–4 节（版本写入、合并到 `main`、同步远端）。
- [ ] 在 `main` 上先执行 `python3 build/release.py flow --dry-run` 核对计划；
      确认无误后再按检查单第 5–8 节构建、出包、验证并打 tag/推送。
- [ ] 手工补齐 `flow` 不覆盖的 Debug 包与特性包（`--with-sdl`、`--with-cef`/`--cef109`、
      `--with-examples` 等），逐一执行 `pack.py --verify` 与 `sdk_package_test.py`。
- [ ] 按 [Release-Publishing.md](../../../docs/Release-Publishing.md) 在 GitHub 网页创建
      Release，上传 `dist/<版本>/` 全部压缩包与 `SHA256SUMS.txt`。
- [ ] 下载 release 资产复核 SHA256 与包内容；完成检查单第 9 节包管理器配方同步、
      第 11 节归档清理。

验收：tag 指向正确的 main 提交；Release 页面资产齐全且 SHA256 校验通过；下载的 SDK
可解包并运行示例；配方/基线已同步；无未提交的发布产物进入 git。

### T6 向 microsoft/vcpkg 提交 PR

参考：[Vcpkg-Support-Plan.md](../../../docs/misc/Vcpkg-Support-Plan.md)、
[Package-Manager-Recipes.md](../../../docs/misc/Package-Manager-Recipes.md)。

- [ ] 确认当前版本 tag（`v<版本>`）已存在，且 `packaging/vcpkg/ports/nim-duilib/portfile.cmake`
      的 `REF` 与 `SHA512`、`vcpkg.json` 版本和 `packaging/vcpkg/versions/` 基线一致；
      如有修改先执行 `python build/vcpkg_versions.py --check` / `--update`。
- [ ] fork `microsoft/vcpkg`，将 `packaging/vcpkg/ports/nim-duilib` 合入 `ports/nim-duilib`，
      将 `versions/n-/nim-duilib.json` 与 `baseline.json` 条目合入 fork 的 `versions/`；
      注意保持 LF 换行与文件可执行位，避免 git-tree 不一致。
- [ ] 在完整 registry 布局上执行：

```bash
vcpkg x-ci-verify-versions --vcpkg-root=<fork 根目录> --verbose
```

- [ ] 提交 PR 并等待上游 CI/审阅；PR 描述附本地验证摘要（完整 registry 校验、git registry
      manifest 消费、`test_package` 运行、Windows x86/arm64/Linux/macOS x64 结果；
      若 T2 的 `arm64-osx` 已完成则补充真机运行记录）。

验收：`x-ci-verify-versions` 通过，PR 上游 CI 通过并处理审阅意见；合并后记录 port 版本。

### T7 Windows on ARM 真机运行（有设备时执行）

此前 x86/arm64 产物仅在本机（x64）完成编译/链接，缺少 arm64 真机运行记录；无设备时标记
`SKIP（无设备）`，不阻塞发版说明。

- [ ] SDK 包：在 Windows ARM64 真机解包 `-win-arm64*` 示例包，执行
      `python build/testing/sdk_package_test.py --package <包> --run-examples`。
- [ ] vcpkg：在 ARM64 真机安装 `arm64-windows-static-rel` 并运行 `test_package.exe`。
- [ ] NuGet：在 ARM64 真机运行 `python build/testing/nuget_consumer_regression.py --archs arm64`；
      确认脚本检测到主机架构后实际运行并输出 `GlobalManager address:`。
- 验收：上述运行退出码 0、输出 `duilib version:` 与 `resources ok:`（或对应成功标识）；
  记录设备型号与 Windows 版本。

---

## 2. 交接记录模板

每完成一项，在对应复选框打 `[x]`，并在下表追加一行：

| 日期 | 环境（OS/架构/工具链） | 提交/版本 | 验证项 | 结果与日志位置 | 执行人 |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 2026-12-31 | Windows x64 / MSVC 14.44 / vcpkg | `f4c5df49` / 1.0.2026.1230 | 本机单元测试、属性检查、文档检查、NuGet/vcpkg 回归 | 全部通过（见第 0 节） | AI |
