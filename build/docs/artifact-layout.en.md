# Artifact Directory Layout (SDL3 / Skia / lib)

> Navigation: [build documentation index](../README.md)

This document lists the expected directory layout of the SDL3 dependency, the Skia
dependency, and this project's library artifacts for each toolchain, configuration,
and link mode, so build results can be verified quickly. Chinese version:
[artifact-layout.md](artifact-layout.md).

## 1. Conventions

| Token | Meaning |
| :--- | :--- |
| `<repo>` | Repository root, i.e. the `nim_duilib` directory containing this file |
| `<deps>` | Dependency root, defaults to `<repo>/..`; override with `build.py --deps-root` or `DUILIB_DEPS_ROOT` |
| `<arch>` | `x86` / `x64` / `arm64`; VS `Win32` maps to `x86`, `ARM64` maps to `arm64` |
| `<Config>` | `Debug` / `Release`; CMake also supports `RelWithDebInfo` / `MinSizeRel` |
| `MT` / `MD` | MSVC runtime; `DUILIB_DLL=ON` implies `/MD` (`/MDd` for Debug) |
| DLL mode | `DUILIB_DLL=ON`, Windows MSVC only; all other modes use a static duilib |

SDL3 and Skia installation directories depend only on "toolchain + architecture +
configuration + runtime/link mode", not on the current working directory. Configuration
names in directory names use lowercase `debug` / `release`.

## 2. SDL3: `<deps>/SDL3`

When SDL is disabled (`DUILIB_ENABLE_SDL=OFF`, the `build.py` default), the
directories in this section are not required and no `SDL3.dll` is produced. When SDL
is enabled, check them according to the rules below.

### 2.1 Windows + MSVC (including clang-cl)

| Build mode | Configuration | Runtime | Install directory | Library | Runtime requirement |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Static duilib | Release | `/MT` | `SDL3/msvc.<arch>.release` | `lib/SDL3-static.lib` | none |
| Static duilib | Debug | `/MTd` | `SDL3/msvc.<arch>.debug` | `lib/SDL3-static.lib` | none |
| Static duilib + `DUILIB_MD=ON` | Release | `/MD` | `SDL3/msvc.<arch>.release.md` | `lib/SDL3-static.lib` | none |
| Static duilib + `DUILIB_MD=ON` | Debug | `/MDd` | `SDL3/msvc.<arch>.debug.mdd` | `lib/SDL3-static.lib` | none |
| DLL duilib | Release | `/MD` | `SDL3/msvc.<arch>.release.md` | `lib/SDL3.lib` (import library) | `bin/SDL3.dll` |
| DLL duilib | Debug | `/MDd` | `SDL3/msvc.<arch>.debug.mdd` | `lib/SDL3.lib` (import library) | `bin/SDL3.dll` |

Notes:

- The four static CRT combinations use separate directories, so `/MT` and `/MD`
  artifacts never mix.
- Static `/MD` and DLL mode share the `.md` / `.mdd` directory, but their contents
  differ (static library vs import library + DLL). Switching modes makes the
  dependency stamp rebuild and replace the directory; both variants cannot coexist.
- A multi-configuration generator prepares both Debug and Release variants in one
  `deps` run; a single-configuration generator prepares only the current configuration.

### 2.2 Windows + MinGW (always static SDL3)

| Environment | Compiler | Install directory | Library |
| :--- | :--- | :--- | :--- |
| Standalone MinGW-w64 | gcc | `SDL3/mingw64-gcc.<arch>.release` (fallback `gcc.<arch>.release`) | `lib/libSDL3.a` |
| Standalone MinGW-w64 | llvm | `SDL3/mingw64-llvm.<arch>.release` (fallback `llvm.<arch>.release`) | `lib/libSDL3.a` |
| MSYS2 MINGW64 | gcc | `SDL3/gcc.msvcrt.<arch>.release` (preferred, fallback `gcc.<arch>.release`) | `lib/libSDL3.a` |
| MSYS2 UCRT64 | gcc | `SDL3/gcc.<arch>.release` | `lib/libSDL3.a` |
| MSYS2 CLANG64 | llvm | `SDL3/llvm.<arch>.release` | `lib/libSDL3.a` |

- MinGW has no `/MT` or `/MD` switch; Debug and Release share the same release
  variant, and no DLL is required.
- `DUILIB_DLL=ON` is supported only by MSVC; MinGW never uses shared SDL3.

### 2.3 Non-Windows (Linux / macOS / other Unix)

| Platform | Install directory | Library | Runtime requirement |
| :--- | :--- | :--- | :--- |
| Linux | `SDL3/` (single prefix) | `lib/libSDL3.so`, possibly installed under `lib64/libSDL3.so` | system library / rpath |
| macOS | `SDL3/` | `lib/libSDL3.dylib` | system library / rpath |
| Other Unix | `SDL3/` | `lib/libSDL3.so` | system library / rpath |

Non-Windows platforms have a single Release shared library shared by Debug and Release.

### 2.4 Directory contents and check points

```text
<deps>/SDL3/<variant>/          # variant directory; non-Windows uses <deps>/SDL3/ directly
├── include/SDL3/SDL.h          # public header entry
├── lib/SDL3-static.lib         # static mode (MinGW: libSDL3.a)
├── lib/SDL3.lib                # DLL mode: import library
├── bin/SDL3.dll                # DLL mode: runtime DLL
├── cmake/                      # SDL3 CMake configuration
├── share/                      # pkgconfig etc.
├── licenses/
└── .duilib-sdl                 # dependency stamp
```

Check points:

- Static mode must contain `include/SDL3/SDL.h` and `lib/SDL3-static.lib`
  (`lib/libSDL3.a` for MinGW), and must **not** require `bin/SDL3.dll`.
- DLL mode must contain `include/SDL3/SDL.h`, `lib/SDL3.lib`, and `bin/SDL3.dll`;
  all three are required.
- `build.py doctor --sdl` checks the variant matching the current mode and
  configuration; `--dll` checks DLL mode.

## 3. Skia: `<deps>/skia/out/<variant>`

Skia is always provided as static libraries; Debug and Release are distinguished by
directory. Variant names are similar to SDL3, but Windows MSVC always uses the
`llvm.` prefix.

### 3.1 Windows + MSVC (including clang-cl)

| Build mode | Configuration | Runtime | Variant directory | Library |
| :--- | :--- | :--- | :--- | :--- |
| Static duilib | Release | `/MT` | `skia/out/llvm.<arch>.release` | `skia.lib` plus companion static libraries |
| Static duilib | Debug | `/MTd` | `skia/out/llvm.<arch>.debug` | `skia.lib` plus companion static libraries |
| Static duilib + `DUILIB_MD=ON` | Release | `/MD` | `skia/out/llvm.<arch>.release.md` | `skia.lib` plus companion static libraries |
| Static duilib + `DUILIB_MD=ON` | Debug | `/MDd` | `skia/out/llvm.<arch>.debug.mdd` | `skia.lib` plus companion static libraries |
| DLL duilib | Release | `/MD` | `skia/out/llvm.<arch>.release.md` | `skia.lib` plus companion static libraries |
| DLL duilib | Debug | `/MDd` | `skia/out/llvm.<arch>.debug.mdd` | `skia.lib` plus companion static libraries |

- Static `/MD` and DLL mode share the `.md` / `.mdd` directory; Skia is always static,
  so both modes can reuse the same artifacts.
- Multi-configuration generators prepare both Debug and Release; single-configuration
  generators prepare only the current configuration.

### 3.2 Windows + MinGW (Debug and Release share the release variant)

| Environment | Compiler | Variant directory |
| :--- | :--- | :--- |
| Standalone MinGW-w64 | gcc | `skia/out/mingw64-gcc.<arch>.release` (fallback `gcc.<arch>.release`) |
| Standalone MinGW-w64 | llvm | `skia/out/mingw64-llvm.<arch>.release` (fallback `llvm.<arch>.release`) |
| MSYS2 MINGW64 | gcc | `skia/out/gcc.msvcrt.<arch>.release` (preferred, fallback `gcc.<arch>.release`) |
| MSYS2 UCRT64 | gcc | `skia/out/gcc.<arch>.release` |
| MSYS2 CLANG64 | llvm | `skia/out/llvm.<arch>.release` |

MinGW provides only a release Skia variant; Debug and Release share it.

### 3.3 Non-Windows (release variant only)

| Compiler | Variant directory |
| :--- | :--- |
| clang | `skia/out/llvm.<arch>.release` (fallback `gcc.<arch>.release`) |
| gcc | `skia/out/gcc.<arch>.release` |

### 3.4 Directory contents and check points

```text
<deps>/skia/out/<variant>/
├── skia.lib                    # libskia.a on MinGW / Unix
├── skcms.lib / svg.lib / skshaper.lib / skottie.lib /
│   sksg.lib / jsonreader.lib ...   # Skia companion static libraries (.lib or .a)
├── args.gn / build.ninja / toolchain.ninja
├── obj/ / gen/                 # GN/Ninja intermediate artifacts
├── .duilib-ref                 # Skia source revision stamp
└── .duilib-crt                 # MSVC runtime stamp (when applicable)
```

Check points:

- At least `skia.lib` must exist (`libskia.a` on MinGW / Unix).
- This project links `svg`, `skshaper`, `skottie`, `sksg`, `jsonreader`, and `skia`;
  missing libraries cause link errors.
- `obj/`, `gen/`, and `build.ninja` are Skia build intermediates, not project outputs.
  Packaging collects all `.lib` / `.a` files from this directory.

## 4. Project `lib` output: `<repo>/lib`

### 4.1 CMake build (Windows, MSVC / MinGW)

Library directory: `<repo>/lib/<arch>/<Config>/`

| Build mode | Main files |
| :--- | :--- |
| Static duilib | `duilib.lib`, `duilib-zlib.lib`, `duilib-png.lib`, `duilib-webp.lib`, `duilib-cximage.lib` |
| DLL duilib | `duilib.lib` (import library), `duilib.exp`, plus the third-party static libraries above |
| CEF enabled | Additionally `libcef_dll_wrapper.lib` (`libcef_dll_wrapper_109.lib` for CEF 109) |

- Library names do not carry `_d`; Debug and Release are separated by directory.
- On MinGW the extension is `.a` (for example `libduilib.a`, `libduilib-zlib.a`);
  target names are the same as on MSVC.
- MSVC usually also writes `*.pdb` files to the same directory.
- Skia libraries stay in `<deps>/skia/out/<variant>/`, and SDL3 libraries stay in
  `<deps>/SDL3/<variant>/lib/`; they are **not** copied here.

The CMake build tree defaults to `<repo>/out/<arch>/<Config>/`; it contains build
intermediates, not the final library directory.

### 4.2 CMake build (Linux / macOS)

Library directory: `<repo>/lib/<Config>/`

| Build mode | Main files |
| :--- | :--- |
| Static duilib | `libduilib.a`, `libduilib-zlib.a`, `libduilib-png.a`, `libduilib-webp.a`, `libduilib-cximage.a` |
| CEF enabled | Additionally `libcef_dll_wrapper.a` |

Linux / macOS do not support `DUILIB_DLL` (Windows MSVC only), so there is no import
library form.

### 4.3 Visual Studio solutions

Library directory: `<repo>/lib/<arch>/<Configuration>/`

- `<arch>` is determined by `DuilibLibPlatform`: `Win32` → `x86`, `x64` → `x64`,
  `ARM64` → `arm64`.
- Static mode: `duilib.lib` and third-party static libraries; names also have no `_d`.
- DLL mode: `duilib.lib` (import library) is in the same directory; the runtime DLL is
  in `<repo>/bin/`.
- Third-party library file names follow each `.vcxproj`, but the directory rule is the
  same as above.

### 4.4 Runtime `bin/` directory

CMake and VS place executables, DLLs, and resources in `<repo>/bin/` (no per-config
subdirectory).

| Build mode | x64 / arm64 | x86 |
| :--- | :--- | :--- |
| DLL duilib (Release) | `bin/duilib.dll` | `bin/duilib32.dll` |
| DLL duilib (Debug) | `bin/duilib_d.dll` | `bin/duilib32_d.dll` |
| Static duilib | no `duilib*.dll` | no `duilib*.dll` |

Other files:

- `bin/SDL3.dll`: present only in DLL mode with SDL enabled; static mode does not copy it.
- `bin/WebView2Loader.dll`: copied when building CMake WebView2 examples; also shipped in Windows SDK packages (needed at runtime by the dynamic loader).
- `bin/resources/`: runtime resources such as themes and language files.
- On macOS, examples are emitted as `bin/<target>.app` bundles.

### 4.5 Common misjudgements

- `duilib_d.lib` is missing under `lib/<arch>/<Config>/`: library names do not carry
  `_d`; check `duilib.lib` instead.
- `SDL3.dll` is missing in static mode: this is expected; static mode does not use the DLL.
- `SDL3.dll` is missing in DLL mode: make sure SDL is enabled and
  `build.py deps --sdl --dll` has run. DLL mode and static `/MD` share the variant
  directory, so switching modes requires re-preparing dependencies.
- `build.ninja`, `obj/`, etc. under the Skia directory are Skia build artifacts and do
  not affect usage.
- A static package is named `-dll` or reports a missing runtime DLL: a leftover
  `duilib*.dll` from another architecture/configuration is in `bin/`. Static builds
  remove such files automatically (retrying and warning on failure); you can also delete
  `bin/duilib*.dll` and `bin/SDL3.dll` and repack. `pack.py` matches the DLL name
  exactly for the target architecture and configuration (x86 Debug uses
  `duilib32_d.dll`).

## 5. `lib/` inside the SDK package (release form)

In SDK packages produced by `pack.py`, `lib/` is **flat** and no longer split by
architecture or configuration; architecture, configuration, and toolchain are encoded
in the package name (e.g. `-x64`, `-debug`, `-mingw-gcc`).

```text
<package>/
├── include/duilib/
├── lib/
│   ├── duilib.lib                 # libduilib.a on MinGW / Unix
│   ├── duilib-zlib.lib            # third-party static libraries
│   ├── duilib-png.lib
│   ├── duilib-webp.lib
│   ├── duilib-cximage.lib
│   ├── turbojpeg-static.lib       # Windows MSVC static packages only (DLL packages ship bin/turbojpeg.dll)
│   ├── WebView2LoaderStatic.lib   # Windows without MinGW; MinGW ships only the .dll.lib
│   ├── libcef_dll_wrapper.lib     # when CEF is enabled
│   ├── skia.lib and other Skia static libraries  # Skia build artifacts (svg/
│   │                              #   skshaper/skottie/sksg/jsonreader/expat/
│   │                              #   skcms/skresources/bentleyottmann; the config
│   │                              #   script appends them as needed)
│   ├── SDL3-static.lib            # static mode with SDL enabled
│   ├── SDL3.lib                   # DLL mode with SDL enabled
│   └── cmake/nim_duilib/          # CMake package configuration (share/nim_duilib/ in an install tree)
├── bin/
│   ├── duilib.dll                 # DLL mode
│   ├── SDL3.dll                   # DLL mode with SDL enabled
│   ├── WebView2Loader.dll         # when the dynamic loader is used
│   └── resources/
└── msvc/
```

When checking an SDK, rely on the package name suffix and `MANIFEST.txt` rather than
whether `lib/` contains configuration subdirectories.
