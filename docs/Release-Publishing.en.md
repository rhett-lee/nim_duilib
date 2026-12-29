English | [简体中文](Release-Publishing.md)

# GitHub Release Guide

> Document date: 2026-12-25
> Audience: maintainers creating a Release by hand on the GitHub web UI and uploading the artifacts
> Related docs: [Release and Packaging](Release.en.md) (packaging options and package layout), [Release checklist](Release-Checklist.en.md) (local packaging steps), [GitHub project discovery plan](misc/GitHub-Project-Discovery-Plan.md) (Chinese; why a Release is needed at all)

This document only covers **what has to be prepared for a Release on GitHub and
in which order to click through it**. Packaging itself is done by
`build/release.py` and is not repeated here.

---

## 1. A Release consists of four parts

| Part | Required content | Produced by |
| :--- | :--- | :--- |
| Tag | `v<version>`, matching `duilib/duilib_version.h`, for example `v1.0.2026.1225` | `git tag` or created on the web page |
| Title | `nim_duilib <version>`, with the date when helpful, for example `nim_duilib 1.0.2026.1225` | Manual |
| Notes (Release Notes) | Overview + change categories + download and verification + platform verification scope + known limitations | `release.py finalize` generates the body, the summary is written by hand |
| Assets | Demo package / SDK package / `SHA256SUMS.txt`, named as in section 4 | `release.py package` |

Missing any one of the four leaves new users stuck: a Release without assets is
just an announcement with a tag, and assets without a checksum file make users
install blind.

---

## 2. Before the release: what must be ready locally

### 2.1 Version number and changelogs (must be done before packaging)

- [ ] The four macros in `duilib/duilib_version.h` already carry this release's
      version (`DUILIB_VER_BUILD` written as `MMDD` with **no leading zero**, such
      as `1210`; writing `0105` would make it an octal literal)
- [ ] Both `CHANGELOG.md` and `CHANGELOG.en.md` carry the same version heading
      `## [<version>] - <YYYY-MM-DD>`, identical in both files
- [ ] The changes above are committed (`release.py check` requires that no tracked
      file has uncommitted modifications)

### 2.2 Build and package (the order must not be swapped)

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

Once `finalize` succeeds, `dist/<version>/` should contain:

```
nim_duilib-<版本>-win-x64.zip                    # SDK 包
nim_duilib-<版本>-win-x64-examples.zip           # 体验包（不含 CEF，体积小）
nim_duilib-<版本>-win-x64-cef.zip                # SDK + CEF 运行时
nim_duilib-<版本>-win-x64-cef-examples.zip       # 完整体验包（含 CEF）
SHA256SUMS.txt                                   # 压缩包级 SHA256
RELEASE-NOTES.md                                 # 中文发布说明正文
RELEASE-NOTES.en.md                              # 英文发布说明正文
```

Which packages actually appear depends on the `package` commands you ran; the
name suffix is appended per feature enabled
(`[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug]`).

### 2.3 Choosing assets: a first Release needs at least these two

| Asset | Command | For whom |
| :--- | :--- | :--- |
| Light demo package (recommended, always upload) | `--with-examples` (no CEF) | People who want to see the UI within 3 minutes and are not writing code yet |
| SDK package (recommended, always upload) | default (no feature switches) | People about to integrate it into their own project |
| Full demo package | `--with-examples --with-cef` | People who want to try the web control |
| SDK + CEF | `--with-cef` | People who need the CEF development files |
| Debug package | `--config Debug` | Normally not published; on demand only |

CEF packages are large (hundreds of MB of runtime), so the first release can ship
only the first two and leave the CEF packages until they are needed, stating
clearly that "that package is large".

---

## 3. Content rules for the release notes

### 3.1 Structure (six fixed parts)

1. **One-sentence overview**: the highlight of this version, two lines at most
2. **Changes**: paste the body of `dist/<version>/RELEASE-NOTES.md` (extracted
   automatically from the matching section of `CHANGELOG.md`); do not rewrite it
   by hand, so the notes cannot drift away from the CHANGELOG
3. **Download and installation**: which package is for whom, what to run right
   after extracting, how to integrate the SDK (link to the Deployment document)
4. **Platform verification scope**: list only combinations that have evidence;
   state "not verified" explicitly for platforms that have none
5. **Known limitations**: for example macOS arm64 unverified, Windows 7 needs
   `--cef-version 109`, Linux system dependencies, no CEF on FreeBSD
6. **Verification and feedback**: how to check `SHA256SUMS.txt`, and the Issue /
   Discussions entry points

### 3.2 Handling the Chinese/English pair

Put the Chinese body first and wrap the English one in a collapsible block, so
the first screen of the page does not double in length:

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

The English change body likewise comes from `RELEASE-NOTES.en.md` and goes into
the same `<details>` block.

### 3.3 A template you can use as is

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
  `msvc\nim_duilib.targets`，详见 [SDK guide](https://github.com/rhett-lee/nim_duilib/blob/main/docs/Release-Deployment.md)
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

The `<version>` and `<paste ...>` placeholders in the template must be replaced;
read the notes through before publishing and leave no placeholder behind.

---

## 4. Asset naming and size limits

- **Naming**: use the original file names under `dist/<version>/` unchanged. The
  name already encodes platform, architecture and features (`-cef`, `-examples`,
  `-dll`, `-debug`); renaming breaks the match with `SHA256SUMS.txt` and
  `MANIFEST.txt`
- **Per-file limit**: a single Release asset on GitHub is at most 2 GB. When a
  full CEF package approaches that, check the actual size under `dist/<version>/`
  first; if it exceeds the limit, split it into an "SDK package" and a "CEF
  runtime package" and upload them separately
- **Always upload together**: `SHA256SUMS.txt` (archive-level hashes), otherwise
  users cannot verify anything
- **Do not upload**: `RELEASE-NOTES.md` / `RELEASE-NOTES.en.md` can be pasted into
  the notes body and do not have to be assets; intermediate directories under
  `dist/` and temporary extraction directories must not be uploaded either
- **Debug symbols**: `.pdb` files are not shipped in packages; when they have to
  be provided separately, add a `-symbols.zip` and explain what it is for

---

## 5. Creating a Release on the GitHub web page (step by step)

### 5.1 A normal release (new tag)

1. Open `https://github.com/rhett-lee/nim_duilib/releases/new`
2. **Choose a tag** → type `v1.0.2026.1225` → select `Create new tag: v1.0.2026.1225 on publish`
3. **Target**: prefer `main` (which matches what the README states), that is,
   merge `develop` into `main` first and release afterwards. If the merge cannot
   happen in time and you have to release straight from `develop`, pick `develop`
   here and add a sentence to the "known limitations": this version corresponds to
   `v<version>` on `develop`, and `main` will be synced to the same commit at the
   next merge (the tag remains valid after a fast-forward merge)
4. **Release title**: `nim_duilib 1.0.2026.1225`
5. **Describe this release**: paste the template from section 3 and replace the
   placeholders
6. **Attach binaries**: drag the archives under `dist/<version>/` and
   `SHA256SUMS.txt` into "Attach binaries by dropping them here"
7. Options:
   - **Set as the latest release**: always tick it for a stable release
   - **Create a discussion for this release**: the repository has Discussions
     enabled, so ticking it is recommended; choose the Announcements category
   - **This is a pre-release**: tick it only when the build really is not fit for
     production use (for example when only experimental packages were shipped)
8. Click **Publish release**, then run the self-check below

| Self-check | Expected |
| :--- | :--- |
| Page title and tag | The title contains the version; the tag is `v<version>` and matches `duilib_version.h` |
| Asset count and names | Identical to `dist/<version>/`, including `SHA256SUMS.txt` |
| Notes rendering | Code blocks, tables and `<details>` blocks all render correctly, no placeholder left behind |
| Download works | Download at least one package and extract it; the content of `VERSION` must equal this release's version |
| Verification works | `sha256sum -c SHA256SUMS` passes in the extracted directory |

### 5.2 Tagging locally first (equivalent flow)

```bash
git tag -a v1.0.2026.1225 -m "release 1.0.2026.1225"
git push origin v1.0.2026.1225
```

Then select that existing tag in `Choose a tag` on the web page (do not create it
a second time); the remaining steps are the same.

### 5.3 Back-filling a Release for a historical tag (optional, at most one is recommended)

The five tags currently in the repository are all date-formatted and contain
parentheses; **do not rename or delete them**, and do not delete and re-tag them
either. Before back-filling, check the version number inside that tag locally:

```bash
# 新代码（2026-12-10 之后）
git show "2026-10-30(main):duilib/duilib_version.h" | grep DUILIB_VER

# 旧代码：版本宏在 msvc/dllRes/version.h
git show "2026-10-30(main):msvc/dllRes/version.h" | grep DUILIB_VER
```

Measured results (for reference; they show that the CHANGELOG version numbers
cannot simply be carried over):

| Tag | Version macros inside the tag | Notes |
| :--- | :--- | :--- |
| `2026-10-30(main)` | `1.0.2026.0416` | Old format, `BUILD` with a leading zero |
| `2026-06-08(main)` | Old format, older than what the CHANGELOG still keeps | Historical snapshot only |

Recommended approaches (pick one):

- **Option A (recommended)**: back-fill only the newest `2026-10-30(main)`, title
  it `Historical snapshot 2026-10-30`, and state in the notes that "this tag
  predates the current version-numbering rules, ships no binary assets and is a
  source archive only"; **upload no assets** (artifacts of an old tag are not
  comparable with the current version, and uploading them would mislead users)
- **Option B**: do not back-fill at all; start the Release habit right away with
  `v1.0.2026.1225` and say in the README / on the website only that "downloads are
  provided from this version on"

Whichever you choose, never attach current-version archives to an old tag.

---

## 6. What to do after publishing

- [ ] The README "download demo package / Releases" link is clickable and lands on
      this Release (it points at the Releases list page now, which works
      automatically after publishing; change it to `/releases/latest` to point at
      the current version directly)
- [ ] Add or update the "download demo package" button on the website home page so
      that it points at this Release (the website is a separate repository,
      `rhett-lee.github.io`, which currently only links to the repository and the
      documentation and has no download entry)
- [ ] Fill in `https://rhett-lee.github.io/` as the Website in the About section
      (if that has not been done yet)
- [ ] Post an announcement in Discussions → Announcements (if step 5.1 did not
      create one automatically)
- [ ] Record the package names and hashes actually published in the archiving item
      of `docs/Release-Checklist.md`, so the next release can compare against them
- [ ] Sync the package-manager recipes (this repository ships a vcpkg port and a
      Conan recipe whose versions are tied to the tag): `version-string` / `REF` /
      `SHA512` in `packaging/vcpkg/ports/nim-duilib/` and `version` in
      `packaging/conan/conanfile.py`, then run
      `python3 build/vcpkg_versions.py --update`; the steps are in section 7 of the
      [release checklist](Release-Checklist.en.md) and in
      [Package manager recipes](misc/Package-Manager-Recipes.md) (Chinese)
- [ ] Archive the local artifacts: `python3 build/release.py clean --list` shows the
      history; decide whether to clean up after reviewing it (the script refuses to
      delete the current version)

---

## 7. FAQ

| Symptom | Cause | Fix |
| :--- | :--- | :--- |
| "File too large" on upload | 2 GB per-asset limit | Split the assets: upload the SDK package and the CEF runtime package separately |
| A typo in the notes after publishing | Release notes are editable | Click edit (pencil) on the Release page, fix the text and save; no need to delete and recreate the Release |
| Wrong asset uploaded | Assets can be removed or added individually | Edit the Release, delete the wrong asset and upload the correct file; **do not** delete the tag and re-tag |
| Wrong tag (bad version number) | A pushed tag affects other people | Create a correct new tag and publish the Release again; keep the old tag and mark it as void in the notes; never force push a tag |
| Users report a missing `libcef.dll` | They downloaded a package without CEF but ran a CEF example | State clearly in the notes which package contains CEF; CEF examples only run from a `-cef` package |
| Blank web control on Windows 7 | CEF 156 was used (it requires Windows 10+) | Produce another package with `--cef-version 109`, or note the limitation in the notes |
| No text in the UI after extracting (Linux) | fontconfig / Chinese fonts missing | Link `build/docs/linux-dependencies.md` in the notes |
| `release.py check` reports a dirty working tree | Uncommitted changes | Commit first (including the documents added by this release), then run `check` |
| `finalize` reports missing release notes | The CHANGELOG has no heading for the current version | Add the `## [<version>] - <date>` section to both the Chinese and the English file |

---

## 8. Decisions to confirm

Settling the following before the first Release saves hesitation on every later
release:

1. **Which packages to upload first**: only "light demo package + SDK package", or
   the CEF packages as well
2. **Whether to back-fill historical tags**: option A or option B from section 5.3
3. **Whether to create the Discussion announcement automatically**: once ticked,
   every release creates one
4. **The wording of the website download entry**: do it together with the website
   redesign, or put up a button pointing at Releases first
5. **Whether the release notes are always bilingual**: this guide assumes both
   languages (English folded); if only Chinese is maintained, section 3's template
   and the fate of `RELEASE-NOTES.en.md` have to be adjusted accordingly
