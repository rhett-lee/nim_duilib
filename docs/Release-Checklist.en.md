English | [简体中文](Release-Checklist.md)

# Release checklist

This checklist is the **single executable main line** for a release: working
through sections 1 to 11 completes one release, without consulting any other
document. The automation lives in `build/release.py`; `git commit`, `tag` and
`push` are executed by the maintainer by hand by default (on Windows they can also
be delegated to `release.py flow --yes`).

> On Windows the automated main line is available as
> `python3 build/release.py flow --yes`, which replaces sections 4-9
> (preconditions: on `main`, clean working tree, in sync with `origin/main`;
> without `--yes` it only prints the tag/push commands, and `--dry-run` prints the
> whole plan). Note that `flow` only produces the **Release** SDK package and the
> `--with-examples` demo package; the Debug package and the feature packages
> (`--with-sdl`, `--with-cef`/`--cef109`, ...) still have to be packaged and
> verified by hand per sections 6 and 7. Other platforms still follow this
> checklist step by step.

Overall order: commit the version changes on `develop` (section 2), merge into
`main` (section 3), then run the pre-flight check, build, packaging and
verification on `main` (sections 4-7), tag on `main` (section 8), and finally
sync the package-manager recipes (section 9), upload and publish (section 10) and
archive (section 11). Merging before packaging guarantees that the `dist/`
artifacts and the commit the tag points at come from the same source by
construction (`dist/` is ignored by `.gitignore`, so artifacts never land on any
branch).

The rules and criteria (why it is done this way, what the artifacts look like,
platform differences) are in [Release and Packaging](Release.en.md); the GitHub
web-side operations are in the [Publishing guide](Release-Publishing.en.md).
The Release-* and vcpkg documents under `docs/misc/` are development records only
and need not be read for a release.

## 1. Preparation

Branch: `develop`. This section only confirms and registers; nothing is committed
and no tag is created.

- [ ] Confirm the target platforms and architectures: Windows `x64`/`x86`/`arm64`,
      Linux/macOS/FreeBSD `x64`/`arm64`; the supported range and known limitations
      per platform are in the "Platform differences" section of
      [Release and Packaging](Release.en.md), and the arm64 verification records
      are in `build/testing/docs/arm64-test-plan.md`.
- [ ] Confirm the packages to produce in this release (SDK package,
      `--with-examples` demo package, `--with-sdl`, `--with-cef`, ...); how to
      choose assets is described in section 2 of the
      [Publishing guide](Release-Publishing.en.md).
- [ ] Confirm the dependency artifacts are fully built for the target configuration:
  - the five `duilib` libraries (`duilib`, `duilib-cximage`, `duilib-webp`,
    `duilib-png`, `duilib-zlib`);
  - the Skia static library directory;
  - when needed: SDL3, CEF and the example programs.
- [ ] Confirm the library directory follows the convention: Windows
      `lib/<arch>/<Config>/`, Unix `lib/<Config>/`.
- [ ] Confirm `dist/` is not committed (it is already listed in `.gitignore`).
- [ ] License compliance (register a newly bundled component with the four steps
      below; if one of them is missing, do not ship):
  - [ ] Export the artifact list of this release with
        `python3 build/pack.py --config <Config> --arch <arch> [feature switches] --list`
        and confirm item by item that no third-party component is unregistered;
  - [ ] When a bundled component is added (binary library, font, image, web
        library, ...), put its license text into `licenses/` at the repository
        root; inside the package it becomes `LICENSES/`;
  - [ ] Add one row to each of `THIRD-PARTY-NOTICES.md` and
        `THIRD-PARTY-NOTICES.en.md` (component name, version, license, source);
        the Chinese and the English file must correspond one to one;
  - [ ] Re-check the optional notices: libpag is not part of the default SDK
        configuration; when it is enabled, every file under
        `duilib/third_party/libpag/licenses/` (including `libpag.LICENSE.txt`
        and `tgfx.LICENSE.txt`) must be distributed with the program, and lz4
        (GPLv2) and Qt (GPLv3) must be confirmed unused. When the CEF package has
        to restate the Chromium component notices, additionally copy
        `LICENSES.chromium.html` from the Chrome/Chromium build matching the CEF
        major version into the package's `LICENSES/CEF/` and register it (not
        done by default).

## 2. Update the version and the changelogs

Branch: `develop`. Both the version header and the two CHANGELOGs are committed
and pushed here.

- [ ] Update the four numeric macros in `duilib/duilib_version.h`
      (`DUILIB_VER_MAJOR`, `DUILIB_VER_MINOR`, `DUILIB_VER_PATCH`,
      `DUILIB_VER_BUILD`); write `DUILIB_VER_BUILD` as `MMDD` with **no leading
      zero**: January 5 is written `105`, while `0105` is read as an octal
      literal by the compiler.
- [ ] Add the same version heading (`## [<version>] - <date>`) to both
      `CHANGELOG.md` and `CHANGELOG.en.md` and fill in the changes; the version
      headings of the two files must be identical.
- [ ] Leave the package-manager recipe versions untouched in this section:
      `version-string` in `packaging/vcpkg/ports/nim-duilib/vcpkg.json`,
      `REF`/`SHA512` in `portfile.cmake`, and `version` in
      `packaging/conan/conanfile.py` are synced only after tagging (see
      section 9); here you only confirm that they still point at the previous
      version.
- [ ] Commit and push the version changes on `develop`: `check` requires a working
      tree without uncommitted modifications, so the commit must happen before the
      pre-flight check; the tag waits until section 7 passes. All files are already
      tracked, so there is no need to list them one by one with `git add`:

  ```
  git switch develop
  git status                    # confirm only the version header and the two CHANGELOGs changed
  git commit -a -m "release: <version>"
  git push origin develop
  ```

## 3. Merge into main

Branch: `develop` → `main`. This section merges the version changes on `develop`
into `main`: it switches from `develop` to `main`, and from then on everything
runs on `main` until section 9 returns to `develop` for the recipe sync.

Fetch before merging, otherwise the push is rejected when the local `main` is
behind the remote. `main` is protected by default and rejects direct pushes, so a
release temporarily allows them in the GitHub branch protection settings (section 9
also has to push the recipe merge back to `main`) and restores the setting
afterwards:

```
git fetch origin --prune
git switch main
git pull --ff-only                  # fast-forward to the remote when the local main is behind
git merge --ff-only develop         # a failed fast-forward means the two sides diverged; resolve that first
git push origin main
git log --oneline -1 main           # only continue into section 4 once it matches origin/main
```

- [ ] `git rev-parse main origin/main` prints the same commit twice (the merge
      result has been pushed);
- [ ] The merge completed as a fast-forward (`--ff-only` reported no error); when
      it cannot fast-forward, go back to `develop`, resolve the divergence and
      retry — do not force the two sides together with `--no-ff` or a force push;
- [ ] Note the short hash of the release commit (`git rev-parse --short HEAD`); it
      is needed to verify the tag in section 8.

## 4. Pre-flight check (on main)

Branch: `main`. From this section on every command runs on `main`, and `main`
must not be left with uncommitted changes.

```
python3 build/release.py check
```

- [ ] No uncommitted modifications to tracked files in the working tree;
- [ ] The version number parses;
- [ ] The `v<version>` tag does not exist yet, and the version is strictly greater
      than the most recent `v*` tag;
- [ ] Both the Chinese and the English CHANGELOG contain an entry for the current
      version.

If any item fails, fix it as the output suggests; do not skip it. Fixes are made
on `develop` only: go back to `develop`, change the code, commit and push again,
merge into `main` per section 3, then rerun the pre-flight check from this section
(packaging and verification have to be redone as well). Do not edit code directly
on `main` (online hotfixes are out of scope here).

## 5. Build (on main)

Branch: `main`. The sources are exactly the commit that will be tagged.

Prerequisites: the dependencies are ready (Skia, plus SDL3/CEF when needed) and
the library directory uses the layout confirmed in section 1. The packaging
scripts do not trigger compilation, so with missing libraries `pack.py` fails
with exit code 1. The first build after switching to `main` recompiles because
the sources changed; that is expected.

- [ ] Windows (the configuration follows the packages to produce) and
      Linux / macOS / FreeBSD use the same entry point:

  ```
  python3 build/build.py --config Release
  python3 build/build.py --config Debug
  ```

- [ ] (Optional) Use the Visual Studio solution instead: run
      `python3 build/build.py deps` first, then open `build\duilib.sln` and pick
      the configuration and platform.
- [ ] When a DLL-mode package is needed, add `--dll` (implies `/MD` and prepares
      the Skia `.md`/`.mdd` variants automatically):
      `python3 build/build.py --dll`.
- [ ] Confirm the artifacts land in `lib/<arch>/<Config>/` (Windows) or
      `lib/<Config>/` (Unix), and that the main `duilib` library is present.

## 6. Packaging (on main)

Branch: `main`. The artifacts go to `dist/<version>/` and never enter the
repository.

Use `--dry-run` first to review the command and the package name, then drop that
flag to package for real; artifacts always go to `dist/<version>/`.

Windows (on a machine that has built the matching configuration):

```
python3 build/release.py package --config Release --arch x64 --dry-run
python3 build/release.py package --config Release --arch x64

python3 build/release.py package --config Debug   --arch x64
python3 build/release.py package --config Release --arch x64 --with-examples
python3 build/release.py package --config Release --arch x64 --with-sdl
python3 build/release.py package --config Release --arch x64 --with-cef
python3 build/release.py package --config Release --arch x64 --with-cef --cef-version 109
```

Linux / macOS / FreeBSD (build the matching configuration first):

```
python3 build/release.py package --config Release
python3 build/release.py package --config Debug
```

- [ ] Execute the items of the release plan one by one; the package-name suffix
      must be `[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug]`,
      so feature packages of the same version never overwrite each other; the
      MinGW gcc and llvm packages must both be produced.
- [ ] Spot-check the warnings in the packaging output (missing Skia, missing CEF
      headers, ...) and confirm they are acceptable.
- [ ] Convert the zips to solid 7z (the release assets): `flow` does this
      automatically (and deletes the zips); when running by hand, convert each one
      before section 7 (`finalize` unpacks and verifies the 7z files and builds
      `SHA256SUMS.txt` from them):

  ```powershell
  7z a -t7z -m0=lzma2 -mx=9 -ms=on nim_duilib-<version>-win-x64.7z nim_duilib-<version>-win-x64
  ```

  Unpack the zip into a temporary directory first and pass the unpacked root
  directory name as the second argument of `7z a` (keeps the single-root layout);
  run `7z t <archive>` afterwards and delete the zip only when it passes.

## 7. Artifact verification

Branch: `main`. This section produces no commit; it verifies the `dist/<version>/`
artifacts packaged in section 6.

```
python3 build/release.py finalize
```

This runs for every archive under `dist/<version>/`:

- [ ] The full `SHA256SUMS` verification passes after extraction;
- [ ] `MANIFEST.txt`, `VERSION` and `include/duilib/duilib.h` are present;
- [ ] The content of `VERSION` matches the current version;
- [ ] No relative link in the packaged documentation is broken;
- [ ] The packaged `LICENSES/` covers every bundled component (matching the
      registration done in section 1); the optional libpag / CEF additional
      notices are re-checked against what the package actually ships;
- [ ] `dist/<version>/SHA256SUMS.txt` has been generated;
- [ ] `dist/<version>/RELEASE-NOTES.md` and `RELEASE-NOTES.en.md` have been
      generated.

If any item fails, the release notes are not generated. In that case **do not
continue into section 8 and tag**: go back to `develop`, fix it, commit and push
again, merge into `main` per section 3, then rerun the pre-flight check, the
build, the packaging and the verification from section 4 (do not edit code
directly on `main`; hotfixes are out of scope here).

## 8. Tagging (on main)

Branch: `main`, and only after section 7 has fully passed.
**The tag must be placed on this verified commit**: `main` is the branch declared
in the README and used by the GitHub Release Target, so tagging on `develop`
would make the published sources differ from `main`; do not tag when verification
failed.

Record and check the commit before tagging:

```
git rev-parse --short HEAD          # record it in the release log; must match the hash noted in section 3
git status                          # must be clean (no uncommitted changes)
git log --oneline -1                # must match the tip commit of origin/main
```

Tag the latest commit on `main` and push it (the vcpkg portfile fetches its
`v${VERSION}` sources from there):

```
git tag -a v<version> -m "release <version>"
git push origin v<version>
```

When the network is unstable: `flow` is repeatable (finished steps are skipped, so
fix the network and rerun the same command); alternatively download the tag archive
with a browser / download manager and pass it through `--source-archive`.

- [ ] The commit hash is recorded in the release log, `git status` is clean and
      `git log --oneline -1` matches `origin/main`;
- [ ] The tag sits on the commit that passed the section 7 verification (no tag
      was created when verification failed);
- [ ] The tag sits on the latest commit of `main` and has been pushed to the
      remote;
- [ ] The tag contains `cmake/duilib_install.cmake` and
      `cmake/sdk_headers.json`
      (`git cat-file -e v<version>:cmake/duilib_install.cmake`; if it does not
      exist, the tag was created too early);
- [ ] The tag is named `v<version>` and matches the version in the package names.

## 9. Sync the package-manager recipes (after tagging)

Branch: `develop` → `main`. This section first returns to `develop` to change and
commit the recipes, then merges into `main`.
The recipe sync **must happen after the tag of section 8** — `SHA512` in
`portfile.cmake` is computed from the source archive of `v<version>`, and without
the tag there is nothing to compute. At this point `main` is one commit ahead of
the tag, which is expected and does not affect the tag (it still points at the
verified commit from section 8).

This repository ships `packaging/vcpkg/ports/nim-duilib/` and
`packaging/conan/conanfile.py`, and their versions are tied to the tag: **tagging
`v<version>` without syncing leaves the recipes pointing at the old tag**.
All commands below run from the repository root.

When the network is unstable: `flow` is repeatable (finished steps are skipped, so
fix the network and rerun the same command); alternatively download the tag archive
with a browser / download manager and point `--source-archive` at it
(`python3 build/release.py flow --yes --source-archive <file>`) to avoid downloading
it again.

On Windows, after the recipe sync and its push, `flow` **runs the install
verification of this section by default**: it picks `<arch>-windows-static` from
`--arch`, runs `vcpkg remove` and then `vcpkg install --no-binarycaching` (install
root `dist/<version>/recipe-test/installed`), configures and runs `test_package`
standalone as the consumer check, and finally runs `conan create` (including its
`test_package`) when the environment is available. Pass `--skip-recipe-test` to
skip it; the manual commands below are then still required.

- [ ] `packaging/vcpkg/ports/nim-duilib/vcpkg.json`: set `version-string` to the
      new version and reset `port-version` to 0 (bump it only when the port
      content changes without a version change). `flow` does this automatically:
      reset on a version change, and on a same-version rerun it uses the highest
      value recorded in `versions/` plus one.
- [ ] `packaging/vcpkg/ports/nim-duilib/portfile.cmake`: `REF` uses `v${VERSION}`
      and follows the new tag automatically; replace `SHA512` with the real
      checksum of the new tag archive, computed on the spot:

  ```
  curl -L https://github.com/rhett-lee/nim_duilib/archive/v<version>.tar.gz -o vcpkg_download_distfile_tmp.tar.gz
  sha512sum vcpkg_download_distfile_tmp.tar.gz
  ```

  ```powershell
  # Windows: Get-FileHash prints uppercase hex; lowercase it before filling in SHA512
  (Get-FileHash .\vcpkg_download_distfile_tmp.tar.gz -Algorithm SHA512).Hash.ToLower()
  ```

- [ ] `packaging/conan/conanfile.py`: keep `version` in sync with the new release.
- [ ] Recompute the registry version files and confirm they agree:

  ```
  python3 build/vcpkg_versions.py --update
  python3 build/vcpkg_versions.py --check
  ```

  When the content of the same version changes, bump `port-version` instead of
  overwriting the existing `git-tree`: `--update` refuses to overwrite by
  default, and `--force` is only for versions that have not been published yet.

- [ ] Install once through the overlay and run the port's own `test_package`
      (vcpkg runs it during installation). Windows (`/MT` static package; use
      `x64-windows-static-md` for `/MD` and `x64-windows` for DLL):

  ```powershell
  <vcpkg root>\vcpkg.exe install nim-duilib `
    --overlay-ports=<repo root>\packaging\vcpkg\ports --triplet x64-windows-static
  ```

- [ ] The Windows Debug variant needs a second installation (`VCPKG_BUILD_TYPE`
      is a triplet variable, an environment variable has no effect, so it must
      go into an overlay triplet), with its own install root:

  ```cmake
  # <triplet dir>\x64-windows-static-dbg.cmake
  set(VCPKG_TARGET_ARCHITECTURE x64)
  set(VCPKG_CRT_LINKAGE dynamic)
  set(VCPKG_LIBRARY_LINKAGE static)
  set(VCPKG_BUILD_TYPE debug)
  ```

  ```powershell
  <vcpkg root>\vcpkg.exe install nim-duilib `
    --overlay-ports=<repo root>\packaging\vcpkg\ports `
    --overlay-triplets=<triplet dir> `
    --triplet x64-windows-static-dbg --x-install-root=<vcpkg root>\installed-debug
  ```

- [ ] Linux (the build machine needs `gn`, `pkg-config` and the freetype/fontconfig
      development packages):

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

- [ ] macOS (`brew install gn`; the font backend is CoreText, so no
      freetype/fontconfig is needed):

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

- [ ] Conan (Linux / macOS, manual verification): by design the recipe takes
      caller-provided Skia and SDL3 prefixes, so it is independent of vcpkg and
      needs no vcpkg installation. The whole flow has been verified on Linux x64
      (gcc 12); run the steps in order — **a missing prerequisite breaks every
      later step**.

  ```bash
  # 1) Toolchain: a user-level pip install puts the entry points in ~/.local/bin
  python3 -m pip install --user conan ninja
  export PATH="$HOME/.local/bin:$PATH"
  conan --version && ninja --version && cmake --version

  # 2) System development packages (Ubuntu 22.04 names; see the macOS note below)
  sudo apt install build-essential cmake pkg-config generate-ninja \
       libfreetype-dev libfontconfig1-dev libx11-dev libwayland-dev

  # 3) Dependencies: Skia and SDL3 go next to the repo (the deps root is the parent dir)
  python3 build/build.py deps --config Release      # add --arch for cross builds
  ls ../skia/out                                    # expect llvm.x64.release (llvm.arm64.release on macOS arm64)
  ls ../SDL3/include/SDL3/SDL.h
  ls ../SDL3/lib64/libSDL3.so ../SDL3/lib/libSDL3.so 2>/dev/null   # shared SDL3 outside Windows

  # 4) Point the recipe at those prefixes (env vars live only in this shell)
  export NIM_DUILIB_SKIA_ROOT=$(cd .. && pwd)/skia
  export NIM_DUILIB_SKIA_VARIANT=llvm.x64.release   # llvm.arm64.release on macOS arm64
  export NIM_DUILIB_SDL_ROOT=$(cd .. && pwd)/SDL3

  # 5) Detect a profile and run the recipe (builds and runs packaging/conan/test_package)
  conan profile detect --force
  conan create packaging/conan --build=missing -s build_type=Release -s compiler.cppstd=20

  # 6) Inspect the result: the package must carry the libs, SDL3 and CMake files
  conan list "nim-duilib/*"                       # confirm the version matches the CHANGELOG
  PKG=$(conan cache path nim-duilib/1.0.2026.1230)
  ls "$PKG/lib" | head        # libduilib.a plus libSDL3.so (shared) or libSDL3.a
  ls "$PKG/share/nim_duilib"  # nim_duilibConfig.cmake and friends
  ```

  - SDL3 is forced on outside Windows, and the recipe only honours
    `DUILIB_SDL_ROOT` (no `find_package`): `NIM_DUILIB_SDL_ROOT` must point at a
    prefix containing `include/SDL3/SDL.h`
  - Outside Windows the deps step builds **shared** SDL3 (`SDL_SHARED=ON`), so the
    prefix usually holds `lib64/libSDL3.so` (Fedora-like) or `lib/libSDL3.so`
    (Debian-like); the install rule ships the real file plus its symlinks (static
    `libSDL3.a` triplets work too) and the executable's rpath resolves it at runtime
  - `compiler.cppstd=20` is required: upstream needs C++20 and the detected Conan
    profile defaults lower; `compiler.runtime` is Windows-only (`/MT`) and not needed here
  - macOS: `brew install cmake ninja gn pkg-config`; fonts go through CoreText, so
    freetype/fontconfig are not needed
  - Expected output (test_package is built and run by `conan create`):
    `duilib version: <version>`, `GlobalManager address: 0x...`, `resources ok: ...`,
    exit code 0
  - `conan create` rebuilds duilib from source every time (about 7–10 min on Linux x64)

  | Symptom | Cause | Fix |
  | :--- | :--- | :--- |
  | `conan: command not found` | user-level pip install; entry point is in `~/.local/bin` | run the `export PATH=...` from step 1, or add it to `~/.bashrc` |
  | `Invalid: 请先设置 NIM_DUILIB_SDL_ROOT...` / `...NIM_DUILIB_SKIA_ROOT...` | that prefix is not exported or points elsewhere | redo step 4 (a new shell loses the env vars) |
  | `需要 Ninja` | step 1 did not install ninja | `python3 -m pip install --user ninja` |
  | `gn: command not found` (building Skia) | gn missing | Ubuntu: `generate-ninja`; macOS: `brew install gn` |
  | `Library 'SDL3' not found in package` | no `libSDL3.so`/`libSDL3.a` in the prefix, or the tree predates shared-library support in the install rule | recheck steps 3–4 (`ls ../SDL3/lib*/libSDL3.*`) and rerun |
  | `undefined reference to 'wl_compositor_interface'` (any `wl_*`) | the build machine had wayland-client, so `libduilib.a` references `wl_*`, but the consumer lacks the dev package | install `libwayland-dev` (keep it consistent with the build machine) |
  | `undefined reference to` X11/freetype/fontconfig symbols | matching dev package missing | install `libx11-dev`, `libfreetype-dev`, `libfontconfig1-dev` |
  | runtime `libSDL3.so.0: cannot open shared object file` | shared SDL3 not found at runtime | `LD_LIBRARY_PATH="$PKG/lib" ./test_package`, or use a static SDL3 prefix |

- [ ] Self-check the installation: `test_package` prints
      `duilib version: <version>`, `GlobalManager address: 0x...` and
      `resources ok: ...`, and the install tree contains
      `include/duilib/duilib.h`, `lib/duilib.lib` (`lib/libduilib.a` on Unix)
      and `share/nim_duilib`.
- [ ] Verify the consumer by hand (when `test_package` did not run or a separate
      check is wanted): the install root is the custom `--x-install-root`, so
      both `VCPKG_INSTALLED_DIR` and `VCPKG_TARGET_TRIPLET` must be passed:

  ```bash
  cmake -S packaging/vcpkg/ports/nim-duilib/test_package -B $HOME/consumer-build \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_TOOLCHAIN_FILE=$HOME/vcpkg/scripts/buildsystems/vcpkg.cmake \
    -DVCPKG_INSTALLED_DIR=$HOME/vcpkgtest/installed \
    -DVCPKG_TARGET_TRIPLET=x64-linux-rel
  cmake --build $HOME/consumer-build
  $HOME/consumer-build/test_package      # expect exit code 0
  ```

- [ ] Commit the recipe changes on `develop`, then fast-forward them into `main`
      (`main` therefore ends up one commit ahead of the tag):

  ```
  git switch develop
  git status                    # confirm only the recipe files changed
  git commit -a -m "build: sync the package-manager recipes for <version>"
  git push origin develop
  git fetch origin --prune
  git switch main
  git pull --ff-only
  git merge --ff-only develop
  git push origin main
  ```

## 10. Upload and publish

Branch: GitHub web page. This section is independent of the local branch (the tag
is already pushed, and the `dist/` artifacts come from section 6).

- [ ] Create the Release on the web page as described in section 4 of the
      [Publishing guide](Release-Publishing.en.md), and upload every archive
      under `dist/<version>/` plus `SHA256SUMS.txt` (a Release must have assets;
      a Release without assets is just an announcement with a tag).

## 11. Archiving and cleanup

Branch: local repository only, independent of any branch. `clean` only touches
`dist/` and creates no commit.

- [ ] List the historical artifacts:

  ```
  python3 build/release.py clean --list
  ```

- [ ] Delete old versions by hand when needed (the script refuses to delete the
      current version):

  ```
  python3 build/release.py clean --version <old-version> --yes
  ```

`clean` only lists by default and deletes nothing.
