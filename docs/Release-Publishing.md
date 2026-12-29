简体中文 | [English](Release-Publishing.en.md)

# GitHub Release 发布操作指导

> 文档日期：2026-12-25
> 适用对象：维护者手工在 GitHub 网页上创建 Release 并上传产物
> 关联文档：[发布与打包](Release.md)（打包参数与产物结构）、[发布 checklist](Release-Checklist.md)（本地打包步骤）、[GitHub 项目曝光方案](misc/GitHub-Project-Discovery-Plan.md)（为什么要有 Release）

本文只讲**在 GitHub 上发一个 Release 需要准备什么、按什么顺序点**。打包本身由
`build/release.py` 完成，不在这里重复。

---

## 1. 一个 Release 由四部分组成

| 组成 | 内容要求 | 谁产出 |
| :--- | :--- | :--- |
| Tag | `v<版本号>`，与 `duilib/duilib_version.h` 一致，例如 `v1.0.2026.1225` | `git tag` 或网页新建 |
| 标题 | `nim_duilib <版本号>`，必要时加日期，例如 `nim_duilib 1.0.2026.1225` | 手工 |
| 说明（Release Notes） | 概览 + 变更分类 + 下载与校验 + 平台验证口径 + 已知限制 | `release.py finalize` 生成正文，手工加摘要 |
| 资产（Assets） | 体验包 / SDK 包 / `SHA256SUMS.txt`，命名见第 4 节 | `release.py package` |

四项缺任何一个都会让新用户卡住：没有资产的 Release 等于一个只有 tag 的公告，
没有校验文件的资产等于让用户盲装。

---

## 2. 发版前：本地必须准备好的东西

### 2.1 版本号与变更记录（必须在打包前完成）

- [ ] `duilib/duilib_version.h` 的四个宏已是本次版本（`DUILIB_VER_BUILD` 按 `MMDD`
      书写且**不补零**，如 `1210`；写成 `0105` 会被当成八进制）
- [ ] `CHANGELOG.md` 与 `CHANGELOG.en.md` 都有同名版本标题
      `## [<版本>] - <YYYY-MM-DD>`，两份标题完全一致
- [ ] 以上改动已提交（`release.py check` 要求工作区没有已跟踪文件的未提交修改）

### 2.2 构建与打包（顺序不能颠倒）

```bash
# 1) 预检：版本可解析、CHANGELOG 有该版本条目、v<版本> tag 尚不存在
python3 build/release.py check

# 2) 构建（打包脚本不触发编译，必须先构建）
python3 build/build.py --config Release

# 3) 打包：先 dry-run 核对包名，再去掉 --dry-run 实际执行
python3 build/release.py package --config Release --arch x64 --dry-run
python3 build/release.py package --config Release --arch x64

# 4) 校验并生成说明与压缩包级 SHA256
python3 build/release.py finalize
```

`finalize` 通过后在 `dist/<版本>/` 下应有：

```
nim_duilib-<版本>-win-x64.zip                    # SDK 包
nim_duilib-<版本>-win-x64-examples.zip           # 体验包（不含 CEF，体积小）
nim_duilib-<版本>-win-x64-cef.zip                # SDK + CEF 运行时
nim_duilib-<版本>-win-x64-cef-examples.zip       # 完整体验包（含 CEF）
SHA256SUMS.txt                                   # 压缩包级 SHA256
RELEASE-NOTES.md                                 # 中文发布说明正文
RELEASE-NOTES.en.md                              # 英文发布说明正文
```

具体产出哪些包由实际执行的 `package` 命令决定，包名后缀按实际特性追加
（`[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug]`）。

### 2.3 资产选择：第一次发 Release 至少给这两个

| 资产 | 命令 | 给谁 |
| :--- | :--- | :--- |
| 轻量体验包（推荐必传） | `--with-examples`（不含 CEF） | 想 3 分钟内看到界面、暂不写代码的人 |
| SDK 包（推荐必传） | 默认（不带特性开关） | 准备接入到自己工程的人 |
| 完整体验包 | `--with-examples --with-cef` | 要试网页控件的人 |
| SDK + CEF | `--with-cef` | 需要 CEF 开发文件的人 |
| Debug 包 | `--config Debug` | 一般不发 Release，按需 |

CEF 相关包体积大（运行时数百 MB），首次发布可以只发前两个，把 CEF 包留到
需要时说清楚“该包体积较大”。

---

## 3. Release 说明的内容规范

### 3.1 结构（固定六段）

1. **一句话概览**：本次版本的重点，2 行以内
2. **变更**：直接粘贴 `dist/<版本>/RELEASE-NOTES.md` 的正文（由 `CHANGELOG.md`
   对应版本段自动抽取），不要手工重写，避免与 CHANGELOG 漂移
3. **下载与安装**：哪个包给谁、解压后先运行什么、SDK 如何接入（链接 Deployment 文档）
4. **平台验证口径**：只写有证据的组合，未验证平台明确写“未验证”
5. **已知限制**：例如 macOS arm64 未验证、Windows 7 需 `--cef-version 109`、
   Linux 系统依赖、FreeBSD 不支持 CEF
6. **校验与反馈**：`SHA256SUMS.txt` 的校验方法、Issue / Discussions 入口

### 3.2 中英双语的处理方式

正文中文在前，英文用折叠块包住，页面首屏不翻倍变长：

```markdown
## 下载 / Downloads

- 轻量体验包：`nim_duilib-<版本>-win-x64-examples.zip`（不含 CEF，解压后运行 `bin/basic.exe`）
- SDK 包：`nim_duilib-<版本>-win-x64.zip`（接入见 docs/Release-Deployment.md）
- 校验：`SHA256SUMS.txt`（`sha256sum -c SHA256SUMS.txt`）

<details>
<summary>English</summary>

- Light demo package: `...-examples.zip` (no CEF; run `bin/basic.exe` after extracting)
- SDK package: `....zip` (see docs/Release-Deployment.en.md)
- Verify: `SHA256SUMS.txt` (`sha256sum -c SHA256SUMS.txt`)

</details>
```

英文变更正文同样来自 `RELEASE-NOTES.en.md`，放进同一个 `<details>` 块里。

### 3.3 可直接套用的模板

````markdown
## 概览

<2 行以内的版本重点，例如：新增 XX 控件、修复 macOS 标题栏点击无响应>

## 变更

<粘贴 dist/<版本>/RELEASE-NOTES.md 正文>

## 下载与安装

- **Windows 轻量体验包**：`nim_duilib-<版本>-win-x64-examples.zip`
  解压后运行 `bin\basic.exe`；其余示例见 `bin\` 目录
- **SDK 包（Windows x64）**：`nim_duilib-<版本>-win-x64.zip`
  CMake：`find_package(nim_duilib CONFIG REQUIRED)`；VS：导入包内
  `msvc\nim_duilib.targets`，详见 [SDK 使用说明](https://github.com/rhett-lee/nim_duilib/blob/main/docs/Release-Deployment.md)
- **从源码构建**：`git clone` → `python3 build/build.py`（首次需编译 Skia，
  建议 10 GB 磁盘 / 8 GB 内存）

## 平台验证状态

| 平台 | 状态 |
| :--- | :--- |
| Windows 10/11 x64 | 已验证（VS 2022/2026） |
| Windows 7 x64 | 已验证（CEF 109） |
| macOS x64 | 已验证 |
| Linux x64 | 已验证（Ubuntu；其余发行版待确认） |
| FreeBSD x64 | 已验证 |
| macOS arm64 / Linux arm64 | 未验证 |

## 已知限制

- macOS arm64 与 Linux arm64 无验证记录，不承诺可用
- Windows 7 使用网页控件需 `--cef-version 109` 构建；CEF 156 要求 Windows 10+
- FreeBSD 与 MinGW 不支持 CEF
- macOS 的 CEF 开发文件不随 SDK 包，需从源码树构建

## 校验与反馈

```bash
sha256sum -c SHA256SUMS.txt
```

- 缺陷与需求：<https://github.com/rhett-lee/nim_duilib/issues>
- 用法讨论：<https://github.com/rhett-lee/nim_duilib/discussions>

<details>
<summary>English</summary>

## Overview

<2-line summary>

## Changes

<paste dist/<version>/RELEASE-NOTES.en.md body>

## Downloads

- Light demo package: `nim_duilib-<version>-win-x64-examples.zip` — run `bin\basic.exe`
- SDK (Windows x64): `nim_duilib-<version>-win-x64.zip` — see docs/Release-Deployment.en.md
- Build from source: `python3 build/build.py` (first build compiles Skia)

## Platform verification

Verified: Windows 7 x64 (CEF 109), Windows 10/11 x64, macOS x64, Linux x64 (Ubuntu),
FreeBSD x64. Not verified: macOS arm64, Linux arm64, Linux distributions other than Ubuntu.

## Known limitations

- No verification records for macOS arm64 / Linux arm64
- Windows 7 web controls require `--cef-version 109`; CEF 156 needs Windows 10+
- CEF is not supported on FreeBSD or MinGW
- macOS CEF development files are not shipped in the SDK package

## Verify

```bash
sha256sum -c SHA256SUMS.txt
```

</details>
````

模板里的 `<版本>`、`<粘贴…>` 必须替换，发布前通读一遍，不要留占位符。

---

## 4. 资产命名与体积要求

- **命名**：直接用 `dist/<版本>/` 下的原始文件名，不要改名。包名已经编码了
  平台、架构、特性（`-cef`、`-examples`、`-dll`、`-debug`），改名会让用户
  对不上 `SHA256SUMS.txt` 与 `MANIFEST.txt`
- **单文件上限**：GitHub 单个 Release 资产最大 2 GB。CEF 完整包接近这个量级时
  先看 `dist/<版本>/` 的实际大小，超限就拆成“SDK 包”和“CEF 运行时包”分别上传
- **必须一起上传**：`SHA256SUMS.txt`（压缩包级哈希），否则用户无法校验
- **不要上传**：`RELEASE-NOTES.md` / `RELEASE-NOTES.en.md` 可以直接贴进说明正文，
  不必作为资产；`dist/` 下的中间目录、解压后的临时目录也不要上传
- **调试符号**：`.pdb` 不随包分发；需要单独提供时另建一个 `-symbols.zip` 并说明用途

---

## 5. 在 GitHub 网页上创建 Release（逐步）

### 5.1 正常发版（新 tag）

1. 打开 `https://github.com/rhett-lee/nim_duilib/releases/new`
2. **Choose a tag** → 输入 `v1.0.2026.1225` → 选择 `Create new tag: v1.0.2026.1225 on publish`
3. **Target**：优先选 `main`（与 README 声明一致），即先把 `develop` 合并到
   `main` 再发版。若本次**来不及合并**、需要直接从 `develop` 发布，则这里选
   `develop`，并在说明的“已知限制”里加一句：本版本对应 `develop` 上的
   `v<版本>`，`main` 会在下一次合并时同步到同一提交（快进合并后 tag 仍然有效）
4. **Release title**：`nim_duilib 1.0.2026.1225`
5. **Describe this release**：粘贴第 3 节模板并替换占位符
6. **Attach binaries**：把 `dist/<版本>/` 下的压缩包与 `SHA256SUMS.txt` 拖进
   “Attach binaries by dropping them here”
7. 勾选项：
   - **Set as the latest release**：正式版必勾
   - **Create a discussion for this release**：仓库已开启 Discussions，建议勾选，
     分类选 Announcements
   - **This is a pre-release**：只有确实不适合生产使用时才勾（例如只发了实验包）
8. 点 **Publish release**，然后按下表自检

| 自检项 | 期望 |
| :--- | :--- |
| 页面标题与 tag | 标题含版本号；tag 为 `v<版本>` 且与 `duilib_version.h` 一致 |
| 资产数量与名称 | 与 `dist/<版本>/` 一致，含 `SHA256SUMS.txt` |
| 说明渲染 | 代码块、表格、`<details>` 折叠均正常，无残留占位符 |
| 下载可用 | 至少下载一个包并解压，确认 `VERSION` 内容等于本次版本 |
| 校验可用 | 在解压目录执行 `sha256sum -c SHA256SUMS` 通过 |

### 5.2 在本地先打好 tag 的流程（等价做法）

```bash
git tag -a v1.0.2026.1225 -m "release 1.0.2026.1225"
git push origin v1.0.2026.1225
```

之后在网页上 `Choose a tag` 选这个已存在的 tag（不要重复新建），其余步骤同上。

### 5.3 回填历史 tag 的 Release（可选，建议只做一个）

仓库现存 5 个 tag 都是日期格式且带括号，**不要重命名或删除**，也不要删了重打。
回填前先在本地核对那个 tag 里的版本号：

```bash
# 新代码（2026-12-10 之后）
git show "2026-10-30(main):duilib/duilib_version.h" | grep DUILIB_VER

# 旧代码：版本宏在 msvc/dllRes/version.h
git show "2026-10-30(main):msvc/dllRes/version.h" | grep DUILIB_VER
```

实测结果（供参考，说明不能硬套 CHANGELOG 版本号）：

| Tag | tag 内版本宏 | 说明 |
| :--- | :--- | :--- |
| `2026-10-30(main)` | `1.0.2026.0416` | 旧格式，`BUILD` 带前导零 |
| `2026-06-08(main)` | 旧格式，早于 CHANGELOG 当前保留范围 | 只作为历史快照 |

推荐做法（二选一）：

- **方案 A（推荐）**：只回填最新一个 `2026-10-30(main)`，标题写
  `历史版本快照 2026-10-30`，说明里写明“该 tag 早于现行版本号规范，
  不提供二进制资产，仅作源码存档”，**不上传资产**（旧 tag 的产物与当前
  版本不可比，上传会误导）
- **方案 B**：不回填，直接从 `v1.0.2026.1225` 开始建立 Release 习惯，
  在 README/官网只说“从本版本起提供下载”

无论选哪个，都不要给旧 tag 挂当前版本的压缩包。

---

## 6. 发布后要做的事

- [ ] README 的“下载体验包 / Releases”链接可点且落到本次 Release（现在指向
      Releases 列表页，发布后自然生效；若想直接指向当前版本可改成 `/releases/latest`）
- [ ] 官网首页加/更新“下载体验包”按钮，指向本 Release
      （官网是独立仓库 `rhett-lee.github.io`，当前只有仓库与文档链接，没有下载入口）
- [ ] About 区的 Website 填写 `https://rhett-lee.github.io/`（若尚未填写）
- [ ] 在 Discussions 的 Announcements 发布一条说明（若第 5.1 步没有自动创建）
- [ ] 把本次实际发布的包名与哈希记到 `docs/Release-Checklist.md` 的归档项，
      下次发版可直接对照
- [ ] 同步包管理器配方（本仓库自带 vcpkg port 与 Conan recipe，版本与 tag 绑定）：
      `packaging/vcpkg/ports/nim-duilib/` 的 `version-string` / `REF` / `SHA512`、
      `packaging/conan/conanfile.py` 的 `version`，再跑
      `python3 build/vcpkg_versions.py --update`；步骤见
      [发布 checklist](Release-Checklist.md) 第 7 节与
      [包管理器接入](misc/Package-Manager-Recipes.md)
- [ ] 归档本地产物：`python3 build/release.py clean --list` 查看历史，
      确认无误后再决定是否清理（脚本拒绝删除当前版本）

---

## 7. 常见问题

| 现象 | 原因 | 处理 |
| :--- | :--- | :--- |
| 上传时报“文件过大” | 单资产上限 2 GB | 拆分资产：SDK 包与 CEF 运行时包分开上传 |
| 发完后发现说明有错字 | Release 说明可编辑 | 在 Release 页面点编辑（铅笔）修改后再保存，不必删掉重建 |
| 发完后发现资产传错 | 资产可单独删除/追加 | 编辑 Release 删除错误资产再上传正确文件；**不要**删除 tag 重打 |
| tag 打错了（版本号写错） | 已推送的 tag 影响他人 | 新增一个正确 tag 重新发 Release，旧 tag 保留并在说明里标注作废；不要 force push tag |
| 用户下载后提示缺 `libcef.dll` | 下载了不带 CEF 的包却运行 CEF 示例 | 说明里写清哪个包含 CEF；CEF 示例只在 `-cef` 包里可运行 |
| Windows 7 上网页控件白屏 | 用了 CEF 156（要求 Win10+） | 用 `--cef-version 109` 另出一个包，或在说明里注明限制 |
| 用户解压后界面无文字（Linux） | 缺 fontconfig / 中文字体 | 说明里链接 `build/docs/linux-dependencies.md` |
| `release.py check` 报工作区不干净 | 有未提交改动 | 先提交（含本次新增文档），再跑 `check` |
| `finalize` 报缺少发布说明 | CHANGELOG 里没有当前版本标题 | 补 `## [<版本>] - <日期>` 段，中英两份都要有 |

---

## 8. 待你确认的决策项

发第一个 Release 前，把下面几项定下来可以让后续发版不再犹豫：

1. **首批上传哪些包**：只发“轻量体验包 + SDK 包”，还是同时发 CEF 包
2. **历史 tag 是否回填**：按第 5.3 节方案 A 还是方案 B
3. **是否自动创建 Discussion 公告**：勾选后每次发版都会生成一条
4. **官网下载入口的文案**：需要与官网改版一起做，还是先放一个指向 Releases 的按钮
5. **Release 说明是否固定中英双语**：本指导默认双语（英文折叠），若只维护中文，
   需要同步修改第 3 节模板与 `RELEASE-NOTES.en.md` 的去留
