English | [简体中文](Release-Checklist.md)

# Release checklist

This checklist is the **single executable main line** for a release: working
through sections 1 to 10 completes one release, without consulting any other
document. The automation lives in `build/release.py`; `git commit`, `tag` and
`push` are always executed by the maintainer by hand.

The rules and criteria (why it is done this way, what the artifacts look like,
platform differences) are in [Release and Packaging](Release.en.md); the GitHub
web-side operations are in the [Publishing guide](Release-Publishing.en.md).
The Release-* and vcpkg documents under `docs/misc/` are development records only
and need not be read for a release.

## 1. Preparation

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
      section 8); here you only confirm that they still point at the previous
      version.
- [ ] Commit the changes above before running the pre-flight check (`check`
      requires a working tree without uncommitted modifications).

## 3. Pre-flight check

```
python3 build/release.py check
```

- [ ] No uncommitted modifications to tracked files in the working tree;
- [ ] The version number parses;
- [ ] The `v<version>` tag does not exist yet, and the version is strictly greater
      than the most recent `v*` tag;
- [ ] Both the Chinese and the English CHANGELOG contain an entry for the current
      version.

If any item fails, fix it as the output suggests; do not skip it.

## 4. Build

Prerequisites: the dependencies are ready (Skia, plus SDL3/CEF when needed) and
the library directory uses the layout confirmed in section 1. The packaging
scripts do not trigger compilation, so with missing libraries `pack.py` fails
with exit code 1.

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

## 5. Packaging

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

## 6. Artifact verification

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

If any item fails, the release notes are not generated; fix it as the output
suggests and run the step again.

## 7. Commit and tag

```
git add duilib/duilib_version.h CHANGELOG.md CHANGELOG.en.md
git commit -m "release: <version>"
git tag -a v<version> -m "release <version>"
git push origin --tags
```

- [ ] The commit and the tag have been pushed to the remote (the vcpkg portfile
      fetches its `v${VERSION}` sources from there);
- [ ] The tag is named `v<version>` and matches the version in the package names.

## 8. Sync the package-manager recipes

This repository ships `packaging/vcpkg/ports/nim-duilib/` and
`packaging/conan/conanfile.py`, and their versions are tied to the tag: **tagging
`v<version>` without syncing leaves the recipes pointing at the old tag**.
All commands below run from the repository root.

- [ ] `packaging/vcpkg/ports/nim-duilib/vcpkg.json`: set `version-string` to the
      new version and reset `port-version` to 0 (bump it only when the port
      content changes without a version change).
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

## 9. Upload and publish

- [ ] Create the Release on the web page as described in section 4 of the
      [Publishing guide](Release-Publishing.en.md), and upload every archive
      under `dist/<version>/` plus `SHA256SUMS.txt` (a Release must have assets;
      a Release without assets is just an announcement with a tag).

## 10. Archiving and cleanup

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
