简体中文 | [English](Release-Checklist.en.md)

# 发布 checklist

本清单是发版**唯一的可执行主线**：维护者从第 1 节做到第 11 节即可完成一次发布，
不需要再翻其他文档。自动化部分由 `build/release.py` 提供；`git commit`、`tag`、
`push` 默认由维护者手动执行（Windows 上也可交给 `release.py flow --yes` 代劳）。

> Windows 上若只想跑自动化主线，可用 `python3 build/release.py flow --yes` 替代第 4–9 节
> （前置条件：在 `main` 上、工作区干净、已与 `origin/main` 同步；不加 `--yes` 时只打印
> tag/push 命令，`--dry-run` 只打印全部计划命令）。注意 flow 只出 **Release** 的 SDK 包与
> `--with-examples` 体验包，Debug 包以及 `--with-sdl`、`--with-cef`/`--cef109` 等特性包仍
> 需按第 6、7 节手工打包与校验；其余平台仍按本清单逐节手工执行。

整体顺序：先在 `develop` 上提交版本改动（第 2 节），合并到 `main`（第 3 节），
再在 `main` 上预检、构建、打包与校验（第 4–7 节），然后在 `main` 上打 tag（第 8 节），
最后同步包管理器配方（第 9 节）、上传发布（第 10 节）与归档（第 11 节）。
先合并再打包，可以保证 `dist/` 产物与 tag 指向的提交天然同源（`dist/` 已被 `.gitignore`
忽略，产物不落在任何分支上）。

规则与判据（为什么这样做、产物长什么样、平台差异）见 [发布与打包](Release.md)；
GitHub 网页侧的操作见 [GitHub Release 操作指导](Release-Publishing.md)。
`docs/misc/` 下的 Release-* 与 vcpkg 文档只是开发过程记录，发版时不必阅读。

## 1. 准备

本节在 `develop` 上执行：只确认与登记，不提交、不产生 tag。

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

本节在 `develop` 上执行：版本头与两份 CHANGELOG 的改动都在这里提交并推送。

- [ ] 修改 `duilib/duilib_version.h` 的四个数字宏（`DUILIB_VER_MAJOR`、
      `DUILIB_VER_MINOR`、`DUILIB_VER_PATCH`、`DUILIB_VER_BUILD`）；
      `DUILIB_VER_BUILD` 按 `MMDD` 书写且**不补零**：1 月 5 日写 `105`，
      写 `0105` 会被编译器当成八进制。
- [ ] 在 `CHANGELOG.md` 与 `CHANGELOG.en.md` 同时加入相同版本标题
      （`## [<版本>] - <日期>`）并填写变更内容；两份文件的版本标题必须完全一致。
- [ ] 包管理器配方的版本本节不动：`packaging/vcpkg/ports/nim-duilib/vcpkg.json` 的
      `version-string`、`portfile.cmake` 的 `REF`/`SHA512`、`packaging/conan/conanfile.py`
      的 `version` 都在打完 tag 之后才同步（见第 9 节），这里只确认它们仍指向上一版。
- [ ] 在 `develop` 上提交并推送版本改动：`check` 要求工作区无未提交修改，所以提交
      必须在预检之前完成；tag 则要等到第 7 节校验通过之后，在第 8 节再打。文件都已在
      版本库中，不需要 `git add` 逐个列出：

  ```
  git switch develop
  git status                    # 确认只改了版本头与两份 CHANGELOG
  git commit -a -m "release: <版本>"
  git push origin develop
  ```

## 3. 合并到 main

本节把 `develop` 上的版本改动合并到 `main`：本节从 `develop` 切到 `main`，
正常情况下之后都在 `main` 上操作，直到第 9 节同步配方才回到 `develop`。

合并前先 `fetch`，否则本地 `main` 落后于远端时推送会被拒绝。
`main` 平时是受保护分支、禁止直接推送，发版前需在 GitHub 的 Branch protection 中
临时放开（第 9 节把配方合并回 `main` 也要推送），发版结束后恢复：

```
git fetch origin --prune
git switch main
git pull --ff-only                  # 本地 main 落后时先快进到远端
git merge --ff-only develop         # 不能快进说明两侧已分叉，先解决再继续
git push origin main
git log --oneline -1 main           # 与 origin/main 一致后再进入第 4 节
```

- [ ] `git rev-parse main origin/main` 两行一致（合并结果已推送）；
- [ ] 合并是快进完成的（`--ff-only` 未报错）；不能快进时回到 `develop` 解决分叉后重试，
      不要用 `--no-ff` 或强推把两侧硬合并；
- [ ] 记下发版提交的短哈希（`git rev-parse --short HEAD`），第 8 节打 tag 前要用它核对。

## 4. 预检（在 main 上）

本节在 `main` 上执行。从本节起，所有命令都在 `main` 分支上执行；
`main` 上不要留下未提交修改。

```
python3 build/release.py check
```

- [ ] 工作区无已跟踪文件的未提交修改；
- [ ] 版本号可解析；
- [ ] 当前 `v<版本>` tag 不存在，且版本号相对最近的 `v*` tag 严格递增；
- [ ] 中英 CHANGELOG 都包含当前版本条目。

任一项失败时按输出修正，不要跳过。修正只在 `develop` 上做：回到 `develop` 改代码 →
重新提交并推送 → 按第 3 节重新合并到 `main` → 再从本节重跑预检（后续打包与校验一并重做）。
不要在 `main` 上直接改代码（线上 hotfix 另论，不在本文范围）。

## 5. 构建（在 main 上）

本节在 `main` 上执行：源码就是即将打 tag 的那个提交。

前置条件：依赖已就绪（Skia、需要时的 SDL3/CEF），库目录为第 1 节确认的布局。
打包脚本不触发编译，缺库时 `pack.py` 直接以退出码 1 失败。
首次切到 `main` 构建时，构建目录会因源码变化重新编译，属正常。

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

## 6. 打包（在 main 上）

本节在 `main` 上执行：产物输出到 `dist/<版本>/`，不会进入版本库。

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
- [ ] 把 zip 转成 7z 固实压缩（发布资产）：`flow` 会自动做这一步（转换后删除 zip），
      手工执行时逐个转换，再进入第 7 节（`finalize` 会解包校验 7z 并按 7z 生成
      `SHA256SUMS.txt`）：

  ```powershell
  7z a -t7z -m0=lzma2 -mx=9 -ms=on nim_duilib-<版本>-win-x64.7z nim_duilib-<版本>-win-x64
  ```

  转换前先在临时目录解包 zip，`7z a` 的第二个参数用解包出的根目录名（保持单根布局）；
  转换后 `7z t <包>` 校验一次，通过再删掉对应 zip。

## 7. 产物校验

本节仍在 `main` 上执行，不产生提交；校验对象是第 6 节打出的 `dist/<版本>/` 产物。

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

任一项失败时不会生成发布说明。此时**不要进入第 8 节打 tag**：回到 `develop` 修正
→ 重新提交并推送 → 按第 3 节重新合并到 `main` → 从第 4 节重新预检、重新构建、
重新打包与校验（不要在 `main` 上直接改代码，hotfix 另论，不在本文范围）。

## 8. 打 tag（在 main 上）

本节在 `main` 上执行，且只在第 7 节全部通过后执行。
**tag 必须打在已校验的这个提交上**：`main` 是 README 声明与 GitHub Release Target
使用的分支，在 `develop` 上打 tag 会让发布源码与 `main` 不一致；校验失败时不要打 tag。

打 tag 前先记录并核对提交：

```
git rev-parse --short HEAD          # 写入发布记录，与第 3 节记下的哈希一致
git status                          # 应为干净（无未提交修改）
git log --oneline -1                # 与 origin/main 的末端提交一致
```

在 `main` 的最新提交上打 tag 并推送（vcpkg portfile 从这里拉取 `v${VERSION}` 源码）：

```
git tag -a v<版本> -m "release <版本>"
git push origin v<版本>
```

网络不稳定时：flow 可重复执行（已完成的步骤自动跳过，失败后修好网络重跑同一条
命令即可）；也可先用浏览器/迅雷等下载 tag 归档，再用 `--source-archive` 指定本地文件。

- [ ] 提交哈希已记入发布记录，且 `git status` 干净、`git log --oneline -1` 与
      `origin/main` 一致；
- [ ] tag 打在已通过第 7 节校验的提交上（校验未通过时没有打 tag）；
- [ ] tag 打在 `main` 的最新提交上，已推送到远端；
- [ ] tag 内含 `cmake/duilib_install.cmake` 与 `cmake/sdk_headers.json`
      （`git cat-file -e v<版本>:cmake/duilib_install.cmake`，不存在说明 tag 打早了）；
- [ ] tag 名为 `v<版本>`，与包名中的版本一致。

## 9. 同步包管理器配方（tag 之后）

本节先回到 `develop` 改配方并提交，再合并到 `main`：
配方同步**必须在第 8 节打 tag 之后**做——`portfile.cmake` 的 `SHA512` 要现算
`v<版本>` 的源码归档，没有 tag 就没有可算的对象。此时 `main` 会比 tag 多一个提交，
属正常，tag 不受影响（tag 仍指向第 8 节那个已校验的提交）。

本仓库自带 `packaging/vcpkg/ports/nim-duilib/` 与 `packaging/conan/conanfile.py`，
它们的版本与 tag 绑定：**只打了 `v<版本>` 而不同步，配方仍指向旧 tag**。
以下命令均在仓库根目录执行。

网络不稳定时：flow 可重复执行（已完成的步骤自动跳过，失败后修好网络重跑同一条
命令即可）；也可先用浏览器/迅雷等下载 tag 归档，再用 `--source-archive` 指定本地文件
（`python3 build/release.py flow --yes --source-archive <文件>`），避免重新下载。

Windows 上 `flow` 在配方同步与推送之后**默认执行本节的安装验证**：按 `--arch` 选
`<arch>-windows-static`，先 `vcpkg remove` 再 `vcpkg install --no-binarycaching`
（安装根在 `dist/<版本>/recipe-test/installed`），随后用 vcpkg 工具链单独配置并运行
`test_package` 做消费端验证，最后在环境具备时执行 `conan create`（含其
`test_package`）。不需要时用 `--skip-recipe-test` 跳过，本节的手工命令仍需照做。

- [ ] `packaging/vcpkg/ports/nim-duilib/vcpkg.json`：`version-string` 改为新版本，
      `port-version` 归 0（仅端口内容微调、版本号不变时才递增）。`flow` 会自动处理：
      换版本时归 0，同版本重发时按 `versions/` 基线里已记录的最大值 +1。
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

- [ ] Conan（Linux / macOS，手动验证）：recipe 按设计由调用方预置 Skia 与 SDL3 前缀，
      与 vcpkg 完全独立，不需要 vcpkg 环境。整条流程已在 Linux x64（gcc 12）上跑通，
      下面按顺序执行；**任一步的前置没满足，后面都会失败**。

  ```bash
  # 1) 工具链：pip 的用户级安装会把入口放在 ~/.local/bin，默认不在 PATH
  python3 -m pip install --user conan ninja
  export PATH="$HOME/.local/bin:$PATH"
  conan --version && ninja --version && cmake --version

  # 2) 系统开发包（Ubuntu 22.04 包名；macOS 见下方说明）
  sudo apt install build-essential cmake pkg-config generate-ninja \
       libfreetype-dev libfontconfig1-dev libx11-dev libwayland-dev

  # 3) 依赖：Skia 与 SDL3 装到仓库同级（deps 根默认就是仓库的上级目录）
  python3 build/build.py deps --config Release      # 交叉/多架构时加 --arch
  ls ../skia/out                                    # 期望 llvm.x64.release（macOS arm64 为 llvm.arm64.release）
  ls ../SDL3/include/SDL3/SDL.h
  ls ../SDL3/lib64/libSDL3.so ../SDL3/lib/libSDL3.so 2>/dev/null   # 非 Windows 默认共享库

  # 4) 把依赖位置告诉 recipe（环境变量只在当前 shell 有效，换终端要重新 export）
  export NIM_DUILIB_SKIA_ROOT=$(cd .. && pwd)/skia
  export NIM_DUILIB_SKIA_VARIANT=llvm.x64.release   # macOS arm64 用 llvm.arm64.release
  export NIM_DUILIB_SDL_ROOT=$(cd .. && pwd)/SDL3

  # 5) 建 profile 并跑 recipe（连带构建并运行 packaging/conan/test_package）
  conan profile detect --force
  conan create packaging/conan --build=missing -s build_type=Release -s compiler.cppstd=20

  # 6) 结果自检：包内必须有库、SDL3 与 CMake 接入文件
  conan list "nim-duilib/*"                       # 确认版本号（与 CHANGELOG 当前版本一致）
  PKG=$(conan cache path nim-duilib/1.0.2026.1230)
  ls "$PKG/lib" | head        # libduilib.a，以及 libSDL3.so（共享）或 libSDL3.a
  ls "$PKG/share/nim_duilib"  # nim_duilibConfig.cmake 等接入文件
  ```

  - 非 Windows 平台上游强制开启 SDL3，配方只认 `DUILIB_SDL_ROOT`（不走 `find_package`），
    `NIM_DUILIB_SDL_ROOT` 必须指向带 `include/SDL3/SDL.h` 的前缀
  - 非 Windows 上 deps 构建的是**共享** SDL3（`SDL_SHARED=ON`），前缀里一般是
    `lib64/libSDL3.so`（Fedora 系）或 `lib/libSDL3.so`（Debian 系）；安装规则会把实体文件
    与符号链接一起装进包（vcpkg 那种静态 triplet 的 `libSDL3.a` 同样支持），运行期由
    可执行文件的 rpath 找到
  - `compiler.cppstd=20` 必须给：上游要求 C++20，Conan 默认档位更低；Linux/macOS 不需要
    `compiler.runtime`（那是 Windows 的 `/MT` 口径）
  - macOS：`brew install cmake ninja gn pkg-config`；字体走 CoreText，不需要 freetype/fontconfig
  - 期望输出（`test_package` 由 `conan create` 自动构建并运行）：
    `duilib version: <版本>`、`GlobalManager address: 0x…`、`resources ok: …`，退出码 0
  - `conan create` 每次都从源码重建 duilib（Linux x64 约 7–10 分钟），失败重跑不会复用构建目录

  | 现象 | 原因 | 处理 |
  | :--- | :--- | :--- |
  | `conan: command not found` | pip 用户级安装，入口在 `~/.local/bin`，不在 PATH | 执行第 1 步的 `export PATH=...`，或写进 `~/.bashrc` |
  | `Invalid: 请先设置 NIM_DUILIB_SDL_ROOT…` / `…NIM_DUILIB_SKIA_ROOT…` | 对应前缀没导出或路径不对 | 重新执行第 4 步（新终端会丢环境变量） |
  | `需要 Ninja` | 第 1 步没装 ninja | `python3 -m pip install --user ninja` |
  | `gn: command not found`（构建 Skia） | 缺 gn | Ubuntu：`generate-ninja`；macOS：`brew install gn` |
  | `Library 'SDL3' not found in package` | 前缀里没有 `libSDL3.so`/`libSDL3.a`，或仓库版本旧、安装规则还没支持共享库 | 校验第 3、4 步；确认 `ls ../SDL3/lib*/libSDL3.*` 有输出后重跑 |
  | `undefined reference to 'wl_compositor_interface'` 等 `wl_*` | 构建机装了 wayland-client，`libduilib.a` 里有 `wl_*` 直接引用，消费端缺开发包 | 装 `libwayland-dev`（与构建机保持一致） |
  | `undefined reference to` X11/freetype/fontconfig 符号 | 缺对应开发包 | 装 `libx11-dev`、`libfreetype-dev`、`libfontconfig1-dev` |
  | 运行期 `libSDL3.so.0: cannot open shared object file` | 共享 SDL3 未被运行期找到 | `LD_LIBRARY_PATH="$PKG/lib" ./test_package`，或改用静态 SDL3 前缀 |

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

- [ ] 配方的改动在 `develop` 上提交，再快进合并到 `main`（`main` 因此比 tag 多一个提交）：

  ```
  git switch develop
  git status                    # 确认只改了配方相关文件
  git commit -a -m "build: 同步 <版本> 的包管理器配方"
  git push origin develop
  git fetch origin --prune
  git switch main
  git pull --ff-only
  git merge --ff-only develop
  git push origin main
  ```

## 10. 上传与发布

本节在 GitHub 网页上执行，与本地分支无关（远端已推好 tag，`dist/` 产物来自第 6 节）。

- [ ] 按 [GitHub Release 操作指导](Release-Publishing.md) 第 4 节在网页上创建 Release，
      上传 `dist/<版本>/` 下的全部压缩包与 `SHA256SUMS.txt`（Release 必须有资产，
      没有资产的 Release 只是一个只有 tag 的公告）。

## 11. 归档与清理

本节只需本地仓库，与分支无关：`clean` 只操作 `dist/`，不产生提交。

- [ ] 查看历史产物：

  ```
  python3 build/release.py clean --list
  ```

- [ ] 需要时手动删除旧版本（脚本拒绝删除当前版本）：

  ```
  python3 build/release.py clean --version <旧版本> --yes
  ```

`clean` 默认只列出，不删除任何文件。
