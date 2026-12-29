简体中文 | [English](Release-Checklist.en.md)

# 发布 checklist

本清单是发版**唯一的可执行主线**：维护者从第 1 节做到第 10 节即可完成一次发布，
不需要再翻其他文档。自动化部分由 `build/release.py` 提供；`git commit`、`tag`、
`push` 始终由维护者手动执行。

规则与判据（为什么这样做、产物长什么样、平台差异）见 [发布与打包](Release.md)；
GitHub 网页侧的操作见 [GitHub Release 操作指导](Release-Publishing.md)。
`docs/misc/` 下的 Release-* 与 vcpkg 文档只是开发过程记录，发版时不必阅读。

## 1. 准备

- [ ] 确认目标平台与架构：Windows `x64`/`x86`/`arm64`，Linux/macOS/FreeBSD `x64`/`arm64`；
      各平台的支持范围与已知限制见 [发布与打包](Release.md) 的“四平台差异”一节，
      arm64 的验证记录见 `build/testing/docs/arm64-test-plan.md`。
- [ ] 确认本次要出的包（SDK 包、`--with-examples` 体验包、`--with-sdl`、`--with-cef` 等），
      资产的选择口径见 [GitHub Release 操作指导](Release-Publishing.md) 第 2 节。
- [ ] 确认依赖产物已按目标配置完整编译：
  - `duilib` 5 个库（`duilib`、`duilib-cximage`、`duilib-webp`、`duilib-png`、`duilib-zlib`）；
  - Skia 静态库目录；
  - 需要时：SDL3、CEF、示例程序。
- [ ] 确认库目录符合约定：Windows `lib/<arch>/<Config>/`，Unix `lib/<Config>/`。
- [ ] 确认 `dist/` 不参与提交（已在 `.gitignore` 中）。
- [ ] 许可合规核对（新增随包组件时按下述四步登记，缺一项就不要出包）：
  - [ ] 用 `python3 build/pack.py --config <Config> --arch <arch> [特性开关] --list`
        导出本次将收集的产物清单，逐项确认没有未登记的第三方组件；
  - [ ] 新增随包组件（二进制库、字体、图片、网页库等）时，把许可文本放进仓库根的
        `licenses/`，随包后即为包内的 `LICENSES/`；
  - [ ] 在 `THIRD-PARTY-NOTICES.md` 与 `THIRD-PARTY-NOTICES.en.md` 各补一行
        （组件名、版本、许可、来源），中英两份内容一一对应；
  - [ ] 复核可选声明：libpag 不是 SDK 默认配置，启用时需随程序分发
        `duilib/third_party/libpag/licenses/` 下的全部文件（含 `libpag.LICENSE.txt`、
        `tgfx.LICENSE.txt`），并确认未使用 lz4（GPLv2）与 Qt（GPLv3）；
        需要 CEF 覆盖 Chromium 组件声明时，另从与 CEF 主版本一致的 Chrome/Chromium
        复制 `LICENSES.chromium.html` 到包内 `LICENSES/CEF/` 并登记（默认不做）。

## 2. 更新版本与变更记录

- [ ] 修改 `duilib/duilib_version.h` 的四个数字宏（`DUILIB_VER_MAJOR`、
      `DUILIB_VER_MINOR`、`DUILIB_VER_PATCH`、`DUILIB_VER_BUILD`）；
      `DUILIB_VER_BUILD` 按 `MMDD` 书写且**不补零**：1 月 5 日写 `105`，
      写 `0105` 会被编译器当成八进制。
- [ ] 在 `CHANGELOG.md` 与 `CHANGELOG.en.md` 同时加入相同版本标题
      （`## [<版本>] - <日期>`）并填写变更内容；两份文件的版本标题必须完全一致。
- [ ] 包管理器配方的版本本节不动：`packaging/vcpkg/ports/nim-duilib/vcpkg.json` 的
      `version-string`、`portfile.cmake` 的 `REF`/`SHA512`、`packaging/conan/conanfile.py`
      的 `version` 都在打完 tag 之后才同步（见第 8 节），这里只确认它们仍指向上一版。
- [ ] 提交以上改动后再执行预检（`check` 要求工作区无未提交修改）。

## 3. 预检

```
python3 build/release.py check
```

- [ ] 工作区无已跟踪文件的未提交修改；
- [ ] 版本号可解析；
- [ ] 当前 `v<版本>` tag 不存在，且版本号相对最近的 `v*` tag 严格递增；
- [ ] 中英 CHANGELOG 都包含当前版本条目。

任一项失败时按输出修正，不要跳过。

## 4. 构建

前置条件：依赖已就绪（Skia、需要时的 SDL3/CEF），库目录为第 1 节确认的布局。
打包脚本不触发编译，缺库时 `pack.py` 直接以退出码 1 失败。

- [ ] Windows（按本次要出的包决定配置）与 Linux / macOS / FreeBSD 使用同一入口：

  ```
  python3 build/build.py --config Release
  python3 build/build.py --config Debug
  ```

- [ ] （可选）改用 Visual Studio 解决方案：先 `python3 build/build.py deps`，
      再打开 `build\duilib.sln` 选配置与平台编译。
- [ ] 需要 DLL 模式包时加 `--dll`（隐式 `/MD`，会自动准备 Skia 的 `.md`/`.mdd` 变体）：
      `python3 build/build.py --dll`。
- [ ] 确认产物落在 `lib/<arch>/<Config>/`（Windows）或 `lib/<Config>/`（Unix），
      且主库 `duilib` 存在。

## 5. 打包

先 `--dry-run` 核对命令与包名，再去掉该参数实际打包；产物统一输出到 `dist/<版本>/`。

Windows（在已编译对应配置产物的机器上）：

```
python3 build/release.py package --config Release --arch x64 --dry-run
python3 build/release.py package --config Release --arch x64

python3 build/release.py package --config Debug   --arch x64
python3 build/release.py package --config Release --arch x64 --with-examples
python3 build/release.py package --config Release --arch x64 --with-sdl
python3 build/release.py package --config Release --arch x64 --with-cef
python3 build/release.py package --config Release --arch x64 --with-cef --cef-version 109
```

Linux / macOS / FreeBSD（先执行对应配置的构建）：

```
python3 build/release.py package --config Release
python3 build/release.py package --config Debug
```

- [ ] 按发布计划逐项执行，包名后缀应为
      `[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug]`，
      同一版本的不同特性包不互相覆盖；MinGW 的 gcc / llvm 包必须分别产出。
- [ ] 抽查打包输出中的告警（如缺少 Skia、CEF 头文件等），确认可接受。

## 6. 产物校验

```
python3 build/release.py finalize
```

对 `dist/<版本>/` 下每个压缩包执行：

- [ ] 解压后 `SHA256SUMS` 全量校验通过；
- [ ] 存在 `MANIFEST.txt`、`VERSION`、`include/duilib/duilib.h`；
- [ ] `VERSION` 内容与当前版本一致；
- [ ] 包内文档相对链接无断链；
- [ ] 包内 `LICENSES/` 覆盖所有随包组件（与第 1 节的登记一致），
      可选的 libpag / CEF 附加声明按实际是否随包复核；
- [ ] 已生成 `dist/<版本>/SHA256SUMS.txt`；
- [ ] 已生成 `dist/<版本>/RELEASE-NOTES.md` 与 `RELEASE-NOTES.en.md`。

任一项失败时不会生成发布说明，按输出修正后重跑。

## 7. 提交与打 tag

```
git add duilib/duilib_version.h CHANGELOG.md CHANGELOG.en.md
git commit -m "release: <版本>"
git tag -a v<版本> -m "release <版本>"
git push origin --tags
```

- [ ] commit 与 tag 已推送到远端（vcpkg portfile 从这里拉取 `v${VERSION}` 源码）；
- [ ] tag 名为 `v<版本>`，与包名中的版本一致。

## 8. 同步包管理器配方

本仓库自带 `packaging/vcpkg/ports/nim-duilib/` 与 `packaging/conan/conanfile.py`，
它们的版本与 tag 绑定：**只打了 `v<版本>` 而不同步，配方仍指向旧 tag**。
以下命令均在仓库根目录执行。

- [ ] `packaging/vcpkg/ports/nim-duilib/vcpkg.json`：`version-string` 改为新版本，
      `port-version` 归 0（仅端口内容微调、版本号不变时才递增）。
- [ ] `packaging/vcpkg/ports/nim-duilib/portfile.cmake`：`REF` 用 `v${VERSION}`
      自动跟随新 tag；`SHA512` 换成新 tag 归档的真实校验值，现算后替换：

  ```
  curl -L https://github.com/rhett-lee/nim_duilib/archive/v<版本>.tar.gz -o vcpkg_download_distfile_tmp.tar.gz
  sha512sum vcpkg_download_distfile_tmp.tar.gz
  ```

  ```powershell
  # Windows：Get-FileHash 输出为大写十六进制，转小写后填入 portfile 的 SHA512
  (Get-FileHash .\vcpkg_download_distfile_tmp.tar.gz -Algorithm SHA512).Hash.ToLower()
  ```

- [ ] `packaging/conan/conanfile.py`：`version` 同步为新版本。
- [ ] 重算 registry 版本文件并确认一致：

  ```
  python3 build/vcpkg_versions.py --update
  python3 build/vcpkg_versions.py --check
  ```

  同一版本的内容有变化时递增 `port-version`，不要覆盖已有 `git-tree`：
  `--update` 默认会拒绝覆盖，`--force` 只用于尚未发布的版本。

- [ ] 用 overlay 安装一次并跑端口自带的 `test_package`（vcpkg 安装时自动执行）。
      Windows（`/MT` 静态包；`/MD` 静态包换 `x64-windows-static-md`，DLL 换 `x64-windows`）：

  ```powershell
  <vcpkg根>\vcpkg.exe install nim-duilib `
    --overlay-ports=<仓库根>\packaging\vcpkg\ports --triplet x64-windows-static
  ```

- [ ] Windows 的 Debug 版要另装一次（`VCPKG_BUILD_TYPE` 是 triplet 变量，
      环境变量无效，必须写进 overlay triplet），并给独立安装根：

  ```cmake
  # <triplet目录>\x64-windows-static-dbg.cmake
  set(VCPKG_TARGET_ARCHITECTURE x64)
  set(VCPKG_CRT_LINKAGE dynamic)
  set(VCPKG_LIBRARY_LINKAGE static)
  set(VCPKG_BUILD_TYPE debug)
  ```

  ```powershell
  <vcpkg根>\vcpkg.exe install nim-duilib `
    --overlay-ports=<仓库根>\packaging\vcpkg\ports `
    --overlay-triplets=<triplet目录> `
    --triplet x64-windows-static-dbg --x-install-root=<vcpkg根>\installed-debug
  ```

- [ ] Linux（构建机需自备 `gn`、`pkg-config`、freetype/fontconfig 开发包）：

  ```cmake
  # ~/triplets/x64-linux-rel.cmake
  set(VCPKG_TARGET_ARCHITECTURE x64)
  set(VCPKG_CRT_LINKAGE dynamic)
  set(VCPKG_LIBRARY_LINKAGE static)
  set(VCPKG_BUILD_TYPE release)
  set(VCPKG_CMAKE_SYSTEM_NAME Linux)
  ```

  ```bash
  ~/vcpkg/vcpkg install "sdl3[core,x11,wayland]" nim-duilib \
    --overlay-ports=$(pwd)/packaging/vcpkg/ports \
    --overlay-triplets=$HOME/triplets \
    --triplet x64-linux-rel \
    --x-install-root=$HOME/vcpkgtest/installed
  ```

- [ ] macOS（`brew install gn`；字体后端为 CoreText，不需要 freetype/fontconfig）：

  ```cmake
  # ~/triplets/x64-osx-rel.cmake
  set(VCPKG_TARGET_ARCHITECTURE x64)
  set(VCPKG_CRT_LINKAGE dynamic)
  set(VCPKG_LIBRARY_LINKAGE static)
  set(VCPKG_BUILD_TYPE release)
  set(VCPKG_CMAKE_SYSTEM_NAME Darwin)
  set(VCPKG_OSX_ARCHITECTURES x86_64)
  ```

  ```bash
  ~/vcpkg/vcpkg install nim-duilib \
    --overlay-ports=$(pwd)/packaging/vcpkg/ports \
    --overlay-triplets=$HOME/triplets \
    --triplet x64-osx-rel \
    --x-install-root=$HOME/vcpkgtest/installed
  ```

- [ ] 安装结果自检：`test_package` 打印 `duilib version: <版本>`、
      `GlobalManager address: 0x...`、`resources ok: ...`，安装树里有
      `include/duilib/duilib.h`、`lib/duilib.lib`（Unix 为 `lib/libduilib.a`）
      与 `share/nim_duilib`。
- [ ] 手工验证消费端（`test_package` 未跑或需单独验证时）：安装根是自定的
      `--x-install-root`，因此必须同时传 `VCPKG_INSTALLED_DIR` 与
      `VCPKG_TARGET_TRIPLET`：

  ```bash
  cmake -S packaging/vcpkg/ports/nim-duilib/test_package -B $HOME/consumer-build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=$HOME/vcpkg/scripts/buildsystems/vcpkg.cmake \
    -DVCPKG_INSTALLED_DIR=$HOME/vcpkgtest/installed \
    -DVCPKG_TARGET_TRIPLET=x64-linux-rel
  cmake --build $HOME/consumer-build
  $HOME/consumer-build/test_package      # 期望退出码 0
  ```

## 9. 上传与发布

- [ ] 按 [GitHub Release 操作指导](Release-Publishing.md) 第 4 节在网页上创建 Release，
      上传 `dist/<版本>/` 下的全部压缩包与 `SHA256SUMS.txt`（Release 必须有资产，
      没有资产的 Release 只是一个只有 tag 的公告）。

## 10. 归档与清理

- [ ] 查看历史产物：

  ```
  python3 build/release.py clean --list
  ```

- [ ] 需要时手动删除旧版本（脚本拒绝删除当前版本）：

  ```
  python3 build/release.py clean --version <旧版本> --yes
  ```

`clean` 默认只列出，不删除任何文件。
