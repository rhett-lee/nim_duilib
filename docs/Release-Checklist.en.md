English | [简体中文](Release-Checklist.md)

# Release checklist

This checklist takes a clean working tree all the way to a reproducible release.
The automation lives in `build/release.py`; `git commit`, `tag` and `push` are
always executed by the maintainer by hand.

Options and integration details are in
[Release and Packaging](Release.en.md).

## 1. Preparation

- [ ] Confirm the target platforms and architectures (Windows `x64`/`x86`/`arm64`;
      Linux/macOS/FreeBSD `x64`/`arm64`).
      In this round arm64 is verified on Windows only (no physical machines for
      macOS / Linux / FreeBSD, so no testing is scheduled there); the Windows
      Release/Debug builds and the no-CEF / CEF / CEF109 as well as DLL-mode
      packages have all been produced and package-tested (re-run on 2026-12-03);
      only the Windows on ARM run-time verification is still missing (no device).
      All three platforms can ship CEF in the package (prebuilt `windowsarm64`
      packages for CEF 156 and 109 on Windows, `linuxarm64` on Linux,
      `macosarm64` on macOS); the steps and results are in
      `build/testing/docs/arm64-test-plan.md`.
- [ ] Confirm the dependency artifacts are fully built for the target configuration:
  - the five `duilib` libraries (`duilib`, `duilib-cximage`, `duilib-webp`,
    `duilib-png`, `duilib-zlib`);
  - the Skia static library directory;
  - when needed: SDL3, CEF and the example programs.
- [ ] Confirm the library directory follows the convention: Windows
      `lib/<arch>/<Config>/`, Unix `lib/<Config>/`.
- [ ] Confirm `dist/` is not committed (it is already listed in `.gitignore`).
- [ ] If this release adds bundled binary components or third-party assets
      (fonts, images, web libraries), they have gone through the registration
      process of the [license compliance table](misc/License-Compliance.md)
      (Chinese):
      - cross-check the artifact list printed by
        `python3 build/pack.py --config <Config> --arch <arch> [feature switches] --list`
        against the table item by item and confirm there is no unregistered entry;
      - add the license text under `licenses/`, and add one row each to the
        Chinese and English `THIRD-PARTY-NOTICES` (`.md` / `.en.md`) and to the
        table;
      - record the source (project / external asset library / official
        distribution) in the table's "update log".
- [ ] If libpag is enabled this time (it is not part of the default SDK
      configuration), every file under `duilib/third_party/libpag/licenses/`
      (including `libpag.LICENSE.txt` and `tgfx.LICENSE.txt`) has been shipped
      with the programs, and lz4 (GPLv2) and Qt (GPLv3) are confirmed unused.
- [ ] (Optional) When the CEF package has to restate the Chromium component
      notices, `LICENSES.chromium.html` has been copied from the Chrome/Chromium
      build matching the CEF major version into the package's `LICENSES/CEF/` and
      registered; this is not done by default (rationale and size estimate are in
      the [license compliance table](misc/License-Compliance.md), Chinese).

## 2. Update the version and the changelogs

- [ ] Update the four numeric macros in `duilib/duilib_version.h`; write
      `DUILIB_VER_BUILD` as `MMDD` with **no leading zero**.
- [ ] Add the same version heading (`## [<version>] - <date>`) to both
      `CHANGELOG.md` and `CHANGELOG.en.md` and fill in the changes; the version
      headings of the two files must be identical.
- [ ] If the package-manager recipes in this repository have to follow this
      release (update them only after tagging, see section 7): `version` in
      `packaging/conan/conanfile.py`, `version-string`/`REF`/`SHA512` in
      `packaging/vcpkg/ports/nim-duilib/`, plus
      `python3 build/vcpkg_versions.py --update`.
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

## 4. Packaging

Run this once per target: use `--dry-run` first to review the command and the
package name, then drop that flag to package for real. Artifacts always go to
`dist/<version>/`.

Windows (on a machine that has built the Release/Debug artifacts):

```
python3 build/release.py package --config Release --arch x64 --dry-run
python3 build/release.py package --config Release --arch x64

python3 build/release.py package --config Debug   --arch x64
python3 build/release.py package --config Release --arch x64 --with-examples
python3 build/release.py package --config Release --arch x64 --with-sdl
python3 build/release.py package --config Release --arch x64 --with-cef
python3 build/release.py package --config Release --arch x64 --with-cef --cef-version 109
```

Linux / macOS / FreeBSD (run the matching build script first):

```
python3 build/release.py package --config Release
python3 build/release.py package --config Debug
```

- [ ] Execute the items of the release plan one by one; the package-name suffix
      must be `[-mingw-gcc|-mingw-llvm][-sdl][-cef|-cef109][-examples][-dll][-debug]`,
      so packages of the same version never overwrite each other; the MinGW gcc
      and llvm packages must both be produced.
- [ ] Spot-check the warnings in the packaging output (missing Skia, missing CEF
      headers, ...) and confirm they are acceptable.

## 5. Artifact verification

```
python3 build/release.py finalize
```

This runs for every archive under `dist/<version>/`:

- [ ] The full `SHA256SUMS` verification passes after extraction;
- [ ] `MANIFEST.txt`, `VERSION` and `include/duilib/duilib.h` are present;
- [ ] The content of `VERSION` matches the current version;
- [ ] No relative link in the packaged documentation is broken;
- [ ] The packaged `licenses/` covers every bundled component (against the
      [license compliance table](misc/License-Compliance.md), Chinese); re-check
      the optional libpag/CEF additional notices against what the package
      actually ships;
- [ ] `dist/<version>/SHA256SUMS.txt` is generated;
- [ ] `dist/<version>/RELEASE-NOTES.md` and `RELEASE-NOTES.en.md` are generated.

If any item fails, the release notes are not generated; fix it as the output
suggests and run the step again.

## 6. Commit and tag (manual)

```
git add duilib/duilib_version.h CHANGELOG.md CHANGELOG.en.md
git commit -m "release: <version>"
git tag -a v<version> -m "release <version>"
git push origin --tags
```

- [ ] The commit and the tag have been pushed to the remote;
- [ ] The tag is named `v<version>` and matches the version in the package names.

## 7. Sync the package-manager recipes (optional, vcpkg / Conan)

This repository ships `packaging/vcpkg/ports/nim-duilib/` and
`packaging/conan/conanfile.py`, and their versions are tied to the tag: **they
keep pointing at the old tag until they are updated after `v<version>` exists**.

- [x] `packaging/vcpkg/ports/nim-duilib/vcpkg.json`: set `version-string` to the
      new version and reset `port-version` to 0 (bump it only for small
      port-content changes);
- [x] `packaging/vcpkg/ports/nim-duilib/portfile.cmake`: make `REF` match the new
      tag (`REF "v${VERSION}"` follows it automatically) and replace `SHA512` with
      the real checksum of the new tag archive (compute it with `sha512sum`, do
      not reuse the old value);
- [x] `packaging/conan/conanfile.py`: keep `version` in sync with the new release;
- [x] `python3 build/vcpkg_versions.py --update` recomputes `versions/` and
      `baseline.json`; then run `--check` and confirm they agree;
- [ ] Reinstall once with `--overlay-ports` and run `test_package` (steps are in
      [Package manager recipes](misc/Package-Manager-Recipes.md), Chinese).

## 8. Archiving and cleanup

- [ ] Upload every archive under `dist/<version>/`, `SHA256SUMS.txt` and the
      Chinese/English release notes (the fields to fill in and the click order on
      the GitHub web page are in the
      [GitHub Release guide](Release-Publishing.en.md)).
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
