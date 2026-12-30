[简体中文](Package-Manager-Usage.md) | English

# Using nim_duilib via vcpkg / Conan

> Document date: 2026-12-30
> Audience: projects that already manage third-party dependencies with vcpkg or Conan
> Related: [SDK guide](Release-Deployment.en.md) (extract the SDK archive instead),
> [recipe maintenance](misc/Package-Manager-Recipes.md) (changing recipes, bumping
> versions, running the verification)

This page is the **consumer** view: how to install, how to wire it into CMake, and
which constraints are non-negotiable. The commands below can be copied in order; only
two placeholders need replacing:

- `<nim_duilib repo>`: the path of this repository on your machine
- `<vcpkg root>`: your vcpkg directory (the one containing `vcpkg.exe` and `scripts/`)

---

## 1. Pick one integration path

| Path | Good for | Requires | Status |
| :--- | :--- | :--- | :--- |
| SDK archive (7z) | Getting started without touching the build | Extract + CMake/VS | Shipped with each Release |
| vcpkg (overlay port) | Projects already using vcpkg | vcpkg + overlay config | Recipe in this repo; **not in the vcpkg registry** |
| Conan 2 | Projects using Conan, or needing CI caching | conan >= 2, ninja | Recipe in this repo; **not published to ConanCenter or any public remote** |
| NuGet (Windows / VS) | Visual Studio only, no vcpkg/Conan | `.nupkg` + local folder or private feed | Usable; maintainers build it with `packaging/nuget`, **not published to nuget.org** |
| Source-level (FetchContent / CPM) | CI builds from source, or you need to modify the library | git + first Skia build | Usable, see section 7 |
| Build from source | Modifying the library itself | Compiler + first Skia build | See [build/README](../build/README.en.md) |

**In short**: just want to use the library -> take the SDK archive
([SDK guide](Release-Deployment.en.md)); your project already uses a package manager ->
follow this page; neither applies -> do not add vcpkg/Conan just for this library.

---

## 2. Constraints shared by both paths

1. **C++20** on the consumer side.
2. **`/MT` (static CRT) on Windows**: both the library and Skia are built with `/MT`, so
   the consumer must match, otherwise the link fails with
   `LNK2038: RuntimeLibrary mismatch`. A static vcpkg triplet or Conan's
   `-s compiler.runtime=static` is how you align this.
3. **Runtime resources**: `bin/resources/` (themes, images, fonts) must be shipped next to
   the executable; on Windows, when using WebView2 with a duilib built with the dynamic
   loader (the CMake-built vcpkg/Conan packages in this repository are), also copy
   `WebView2Loader.dll` next to the executable. vcpkg can use
   `nim_duilib_copy_runtime()` to copy it automatically (see 3.1); with Conan copy it
   manually from the package's `bin/` (see 5.4).
4. **CEF is not shipped**: for web controls use the SDK `-cef` package, or wire CEF up
   yourself as described in [CEF](CEF.en.md).
5. **Debug and Release are separate packages** on Windows.
6. **Prefer a single-config generator** (Ninja / Unix Makefiles): the CMake package is
   installed single-config, so multi-config generators (Visual Studio solutions) emit a
   "single-config package" warning and may mix runtime libraries.

---

## 3. A minimal runnable project (used by both paths)

Create these two files in an empty directory; both vcpkg and Conan build the same project.

### 3.1 `CMakeLists.txt`

```cmake
cmake_minimum_required(VERSION 3.25)
project(myapp CXX)

find_package(nim_duilib CONFIG REQUIRED)
add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE nim_duilib::duilib)
target_compile_features(myapp PRIVATE cxx_std_20)

# Copies runtime resources (themes/images/fonts, plus WebView2Loader.dll on Windows)
include("${nim_duilib_DIR}/nim_duilibHelpers.cmake")
nim_duilib_copy_runtime(myapp RESOURCES)
```

### 3.2 `main.cpp`

```cpp
#include "duilib/duilib.h"
#include "duilib/duilib_version.h"
#include "duilib/Core/GlobalManager.h"

#include <cstdio>

int main()
{
    std::printf("duilib version: %d.%d.%d.%d\n",
                DUILIB_VER_MAJOR, DUILIB_VER_MINOR, DUILIB_VER_PATCH, DUILIB_VER_BUILD);
    ui::GlobalManager& manager = ui::GlobalManager::Instance();
    std::printf("GlobalManager address: %p\n", static_cast<const void*>(&manager));
    return 0;
}
```

### 3.3 Expected output

```
duilib version: <version>
GlobalManager address: 0x...
```

Those two lines mean headers, the static library and every link dependency
(Skia / SDL3 / system libs) resolved. Resource placement can be checked in the
`resources/` folder created by `nim_duilib_copy_runtime`.

---

## 4. vcpkg

### 4.1 One-time: point the overlay at this repository

The recipe is not in the official registry yet, so vcpkg must read it from
`packaging/vcpkg/ports` in this repository. Create (or merge into) a
`vcpkg-configuration.json` in **your project root**:

```json
{
  "overlay-ports": [
    "<nim_duilib repo>/packaging/vcpkg/ports"
  ]
}
```

> An absolute path is the safest choice; if your project and this repository are
> siblings, a relative path such as `../nim_duilib/packaging/vcpkg/ports` also works —
> relative paths resolve against the directory holding this configuration file.

### 4.2 Declare the dependency

Manifest mode (recommended) — `vcpkg.json`:

```json
{
  "name": "myapp",
  "version": "0.1.0",
  "dependencies": [
    "nim-duilib"
  ]
}
```

The overlay port supplies the version from this repository; for the SDL feature write
`"nim-duilib[sdl3]"` (off by default on Windows, pulled in automatically elsewhere).

### 4.3 Install the dependency

```bash
vcpkg install --triplet x64-windows-static
```

- A **static triplet** is required (matches `/MT`); `x64-windows` fails at link time
  with `LNK2038`
- The first run compiles Skia (about 30-60 min); later projects hit the binary cache

### 4.4 Configure and build

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=<vcpkg root>/scripts/buildsystems/vcpkg.cmake \
  -DVCPKG_TARGET_TRIPLET=x64-windows-static
cmake --build build
./build/myapp          # Windows: .\build\myapp.exe
```

On Windows run this from an "x64 Native Tools" or Visual Studio developer prompt so
`cl.exe` is available.

### 4.5 Platforms and triplets

| Platform | Triplet | Notes |
| :--- | :--- | :--- |
| Windows x64 | `x64-windows-static` | verified |
| Windows x86 | `x86-windows-static` | verified (overlay `-rel` triplet, see the recipe doc) |
| Windows arm64 | `arm64-windows-static` | not verified |
| Linux | static triplets such as `x64-linux` | static only; `gn` at build time, freetype/fontconfig/X11 dev packages for consumers |
| macOS | `x64-osx` / `arm64-osx` static | `brew install gn` at build time; fonts via CoreText |

The full verification matrix and the overlay triplet details are in
[recipe maintenance](misc/Package-Manager-Recipes.md).

---

## 5. Conan 2

### 5.1 One-time: build the package locally

```bash
# Toolchain (user-level pip installs land in ~/.local/bin)
python3 -m pip install --user conan ninja
export PATH="$HOME/.local/bin:$PATH"

# Builds the package; Skia (plus SDL3 outside Windows) is prepared automatically
# (30-60 min the first time, reused afterwards)
conan create "<nim_duilib repo>/packaging/conan" \
  -s build_type=Release -s compiler.cppstd=20
```

On Windows add the runtime setting that matches `/MT` and run it from a Visual Studio
developer prompt:

```powershell
conan create "<nim_duilib repo>\packaging\conan" -s build_type=Release `
  -s compiler.runtime=static -s compiler.cppstd=20
```

Dependencies are cached in `~/.nim_duilib/deps` (override with
`NIM_DUILIB_DEPS_ROOT`), so Skia is not rebuilt on every create.

### 5.2 Declare the dependency

`conanfile.txt` in your project root:

```
[requires]
nim-duilib/<version>

[generators]
CMakeDeps
CMakeToolchain

[layout]
cmake_layout
```

> Replace `<version>` with the one built on your machine: check
> `conan list "nim-duilib/*"` (it matches `duilib/duilib_version.h`).

### 5.3 Install the dependency

```bash
# Linux / macOS
conan install . --build=missing -s build_type=Release -s compiler.cppstd=20

# Windows: add the runtime setting
conan install . --build=missing -s build_type=Release `
  -s compiler.runtime=static -s compiler.cppstd=20
```

### 5.4 Configure and build

`CMakeToolchain` generates CMake presets, so just use them:

```bash
cmake --preset conan-release
cmake --build --preset conan-release
./build/Release/myapp      # generator dependent; look under build/ if unsure
```

On Windows, when using WebView2, the CMake-built duilib uses the dynamic loader:
copy `bin/resources/` from the Conan package folder (`package_folder` in
`conanfile.py`) to `resources/` next to the executable, and copy
`bin/WebView2Loader.dll` next to the executable.

### 5.5 Multiple machines / CI

There is no public Conan remote, so the package only exists in the local cache of the
machine that created it. To reuse it elsewhere:

- run `conan create` once per machine (7-10 min once Skia is cached), or
- `conan upload nim-duilib/<version> -r <your-remote>` to your own Artifactory /
  conan_server, then let consumers use `conan install --requires=nim-duilib/<version>`

---

## 6. NuGet (Windows / MSVC)

For Visual Studio-only projects: one `PackageReference` line, no vcpkg/Conan needed.

### 6.1 Package ids

Each package carries exactly one architecture and one configuration (derived from the
SDK package name, see [packaging/nuget/README.md](../packaging/nuget/README.md)):

| SDK artifact | Package id |
| :--- | :--- |
| `-win-x64` | `nim_duilib.win-x64` |
| `-win-x64-debug` | `nim_duilib.win-x64.debug` |
| `-win-x86` | `nim_duilib.win-x86` |
| `-win-arm64` | `nim_duilib.win-arm64` |
| `-win-x64-dll` | `nim_duilib.win-x64.dll` |

### 6.2 Configure a package source

Maintainers build the package with
`python3 packaging/nuget/make_nuget.py <SDK package>` (output defaults to
`dist/<version>/`). To consume it from a local folder or private feed, add a
`nuget.config` in your project root:

```xml
<configuration>
  <packageSources>
    <add key="local" value="<folder containing the nupkg>" />
  </packageSources>
</configuration>
```

### 6.3 Reference it

In your `.vcxproj` (or search the package id under "Manage NuGet Packages"):

```xml
<ItemGroup>
  <PackageReference Include="nim_duilib.win-x64" Version="<version>" />
</ItemGroup>
```

NuGet imports `build/native/<package id>.targets` automatically, which forwards to the
SDK property sheet: include/lib/manifest handling, MSVC runtime alignment and the
`bin/*.dll` copy rule are identical to extracting the SDK archive. Add the resource copy
when you need themes/images at runtime:

```xml
<PropertyGroup>
  <NimDuilibCopyResources>1</NimDuilibCopyResources>
</PropertyGroup>
```

### 6.4 Limitations

- **Windows + MSVC only** (NuGet auto-import applies to MSBuild projects only; MinGW and
  Linux/macOS use the SDK archive or vcpkg/Conan)
- **Single configuration**: Debug uses the `.debug` package, Release the default one;
  mixing them fails at link time with `LNK2038`
- **Single architecture**: VS `Win32` maps to SDK `x86`; a mismatch is reported by the
  property sheet during the validation target
- No CEF

---

## 7. Source-level: FetchContent / CPM

No package manager and no manual SDK extraction: let CMake pull this repository and build
it alongside your project. Skia is prepared by the dependency target. Good for CI builds
from source, or when you need to modify the library itself.

### 7.1 FetchContent

```cmake
include(FetchContent)
set(DUILIB_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)   # library only, no examples
set(DUILIB_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(DUILIB_DEPS_MODE auto CACHE STRING "" FORCE)     # prepare Skia during the build

FetchContent_Declare(nim_duilib
    GIT_REPOSITORY https://github.com/rhett-lee/nim_duilib.git
    GIT_TAG v<version>
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(nim_duilib)

add_executable(myapp main.cpp)
target_link_libraries(myapp PRIVATE nim_duilib::duilib)

# Copy runtime resources (themes/images/fonts) next to the executable
add_custom_command(TARGET myapp POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${nim_duilib_SOURCE_DIR}/bin/resources"
            "$<TARGET_FILE_DIR:myapp>/resources")
```

### 7.2 CPM.cmake

Include `CPM.cmake` first, then a single line:

```cmake
CPMAddPackage("gh:rhett-lee/nim_duilib@v<version>")
target_link_libraries(myapp PRIVATE nim_duilib::duilib)
```

Pass options through
`CPMAddPackage(... OPTIONS "DUILIB_DEPS_MODE auto" "DUILIB_BUILD_EXAMPLES OFF")`.

### 7.3 Notes

- The first build compiles Skia (30-60 min); artifacts land in a sibling `skia/` folder,
  point `DUILIB_DEPS_ROOT` at a cache directory to reuse them
- On Windows the library and Skia are built by the same toolchain, so there is no `/MT`
  mismatch with prebuilt packages
- Use `DUILIB_DEPS_MODE=auto`: `prepare` stops after creating the dependency target
  (`duilib_deps`) and never defines the `duilib` target, so the `nim_duilib::duilib`
  alias is unavailable
- Use the release tag created by the publishing flow as `GIT_TAG` / `@v<version>`
- If you only want to use the library without compiling it, take the SDK archive or NuGet
  instead of this path

---

## 8. Side-by-side comparison

| Item | vcpkg | Conan |
| :--- | :--- | :--- |
| Dependency source | official registry + overlay port from this repo | recipe from this repo + local or self-hosted remote |
| Who builds Skia / SDL3 | the port itself | the recipe prepares them (`~/.nim_duilib/deps`) |
| Windows runtime | static triplet | `-s compiler.runtime=static` |
| Binary reuse | global binary cache / CI cache | local cache + your own remote |
| First build cost | Skia ~30-60 min | same, once |
| CEF | not supported | not supported |

NuGet covers Windows + MSVC only (no dependency resolution, Skia already ships inside);
see section 6.

---

## 9. FAQ

| Symptom | Cause | Fix |
| :--- | :--- | :--- |
| `vcpkg install nim-duilib` cannot find the port | not in the official registry | configure `overlay-ports` as in 4.1 |
| `LNK2038: RuntimeLibrary mismatch` | consumer uses the dynamic CRT | static triplet for vcpkg; `-s compiler.runtime=static` for Conan |
| `Unknown requirement nim-duilib/...` (Conan) | no local package and no remote configured | run `conan create` first (5.1), or configure your own remote |
| CMake cannot find `nim_duilib` package config | vcpkg toolchain flag missing, or `conan install` not run | vcpkg: add `-DCMAKE_TOOLCHAIN_FILE=...`; Conan: run `conan install` then use `--preset conan-release` |
| No theme / missing resources at startup | `bin/resources` was not copied | make sure `nim_duilib_copy_runtime(myapp RESOURCES)` is in `CMakeLists.txt` |
| Window opens but text is missing (Linux) | fontconfig or Chinese fonts missing | see [Environment Setup](../build/docs/environment.en.md) (Linux section) |
| `WebView2Loader.dll` not found (Windows) | duilib uses the dynamic loader but runtime files were not copied | make sure `nim_duilib_copy_runtime()` is called (vcpkg), or copy `bin/WebView2Loader.dll` from the package manually (Conan) |
| Need web controls | packages do not include CEF | use the SDK `-cef` package, see [CEF](CEF.en.md) |
| `conan: command not found` | user-level pip install is not on PATH | `export PATH="$HOME/.local/bin:$PATH"` |
| `NU1101: unable to find package nim_duilib.win-x64` | no local feed configured, or the package was never built/uploaded | run `packaging/nuget/make_nuget.py` first, then configure `nuget.config` as in 6.2 |
| `LNK2038` after adding the NuGet reference | Debug project referencing the Release package (or vice versa), or an architecture mismatch | reference the `.debug` package for Debug; use `nim_duilib.win-x86` for x86 projects |

---

## 10. Related documents

- [SDK guide](Release-Deployment.en.md): extract-and-use integration (best for first-time users)
- [Recipe maintenance](misc/Package-Manager-Recipes.md): changing recipes, bumping versions, running verification
- [Release checklist](Release-Checklist.en.md): maintainer self-checks (including vcpkg / Conan steps)
- [Environment Setup](../build/docs/environment.en.md) (for building from source, not required for SDK use): system dependencies, gn, freetype, X11, wayland, etc.
