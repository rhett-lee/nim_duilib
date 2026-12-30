[简体中文](Package-Manager-Usage.md) | English

# Using nim_duilib via vcpkg / Conan

> Document date: 2026-12-30
> Audience: projects that already manage third-party dependencies with vcpkg or Conan
> Related: [SDK guide](Release-Deployment.en.md) (extract the SDK archive instead),
> [recipe maintenance](misc/Package-Manager-Recipes.md) (changing recipes, bumping
> versions, running the verification)

This page is the **consumer** view: how to install, how to wire it into CMake, and
which constraints are non-negotiable. Recipe internals, version baselines and the
verification flow live in [recipe maintenance](misc/Package-Manager-Recipes.md).

---

## 1. Pick one integration path

| Path | Good for | Requires | Status |
| :--- | :--- | :--- | :--- |
| SDK archive (7z) | Getting started without touching the build | Extract + CMake/VS | Shipped with each Release |
| vcpkg (overlay port) | Projects already using vcpkg | vcpkg + overlay config | Recipe in this repo; **not in the vcpkg registry** |
| Conan 2 | Projects using Conan, or needing CI caching | conan >= 2, ninja | Recipe in this repo; **not published to ConanCenter or any public remote** |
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
   the executable; Windows also needs `WebView2Loader.dll`. Both package managers provide
   a copy helper (see below).
4. **CEF is not shipped**: for web controls use the SDK `-cef` package, or wire CEF up
   yourself as described in [CEF](CEF.en.md).
5. **Debug and Release are separate packages** on Windows.

---

## 3. vcpkg

### 3.1 One-time: point the overlay at this repository

The recipe is not in the official registry yet, so vcpkg must read it from
`packaging/vcpkg/ports` in this repository. Create (or merge into) a
`vcpkg-configuration.json` in **your project root**:

```json
{
  "overlay-ports": [
    "E:/develop/nim_duilib/packaging/vcpkg/ports"
  ]
}
```

Use the absolute path of your checkout (or any path that resolves from your project).

### 3.2 Declare the dependency

Manifest mode (recommended) — add to your `vcpkg.json`:

```json
{
  "name": "myapp",
  "version": "0.1.0",
  "dependencies": [
    { "name": "nim-duilib", "version>=": "1.0.2026.1230" }
  ]
}
```

Then install (**a static triplet is required**):

```bash
vcpkg install --triplet x64-windows-static
```

For the SDL feature use `nim-duilib[sdl3]` (off by default on Windows; pulled in
automatically outside Windows).

### 3.3 CMake wiring

```cmake
find_package(nim_duilib CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE nim_duilib::duilib)

# Copies bin/resources (plus WebView2Loader.dll on Windows) next to the executable
include("${nim_duilib_DIR}/nim_duilibHelpers.cmake")
nim_duilib_copy_runtime(myapp RESOURCES)
```

### 3.4 Platforms and triplets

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

## 4. Conan 2

### 4.1 One-time: build the package locally

```bash
# Toolchain (user-level pip installs land in ~/.local/bin)
python3 -m pip install --user conan ninja
export PATH="$HOME/.local/bin:$PATH"

# Builds the package; Skia and SDL3 are prepared automatically
# (30-60 min the first time, reused afterwards)
conan create <repo>/packaging/conan -s build_type=Release -s compiler.cppstd=20
```

On Windows add the runtime setting that matches `/MT`:

```powershell
conan create <repo>\packaging\conan -s build_type=Release `
  -s compiler.runtime=static -s compiler.cppstd=20
```

Dependencies are cached in `~/.nim_duilib/deps` (override with
`NIM_DUILIB_DEPS_ROOT`), so Skia is not rebuilt on every create.

### 4.2 Consumer declaration

Add a `conanfile.txt` to your project:

```
[requires]
nim-duilib/1.0.2026.1230

[generators]
CMakeDeps
CMakeToolchain

[layout]
cmake_layout
```

Install:

```bash
conan install . --build=missing -s build_type=Release -s compiler.cppstd=20
```

### 4.3 CMake wiring

Identical to vcpkg (same CMake package name and helper):

```cmake
find_package(nim_duilib CONFIG REQUIRED)
target_link_libraries(myapp PRIVATE nim_duilib::duilib)
include("${nim_duilib_DIR}/nim_duilibHelpers.cmake")
nim_duilib_copy_runtime(myapp RESOURCES)
```

### 4.4 Multiple machines / CI

There is no public Conan remote, so the package only exists in the local cache of the
machine that created it. To reuse it elsewhere:

- run `conan create` once per machine (7-10 min once Skia is cached), or
- `conan upload nim-duilib/1.0.2026.1230 -r <your-remote>` to your own Artifactory /
  conan_server, then let consumers use `conan install --requires=nim-duilib/1.0.2026.1230`

---

## 5. Side-by-side comparison

| Item | vcpkg | Conan |
| :--- | :--- | :--- |
| Dependency source | official registry + overlay port from this repo | recipe from this repo + local or self-hosted remote |
| Who builds Skia / SDL3 | the port itself | the recipe prepares them (`~/.nim_duilib/deps`) |
| Windows runtime | static triplet | `-s compiler.runtime=static` |
| Binary reuse | global binary cache / CI cache | local cache + your own remote |
| First build cost | Skia ~30-60 min | same, once |
| CEF | not supported | not supported |

---

## 6. FAQ

| Symptom | Cause | Fix |
| :--- | :--- | :--- |
| `vcpkg install nim-duilib` cannot find the port | not in the official registry | configure `overlay-ports` as in 3.1 |
| `LNK2038: RuntimeLibrary mismatch` | consumer uses the dynamic CRT | static triplet for vcpkg; `-s compiler.runtime=static` for Conan |
| `Unknown requirement nim-duilib/...` (Conan) | no local package and no remote configured | run `conan create` first, or configure your own remote |
| No theme / missing resources at startup | `bin/resources` was not copied | call `nim_duilib_copy_runtime(myapp RESOURCES)` |
| Window opens but text is missing (Linux) | fontconfig or Chinese fonts missing | see [Linux dependencies](../build/docs/linux-dependencies.md) |
| `WebView2Loader.dll` not found (Windows) | runtime files not copied | same resource-copy line, or build without WebView2 |
| Need web controls | packages do not include CEF | use the SDK `-cef` package, see [CEF](CEF.en.md) |
| `conan: command not found` | user-level pip install is not on PATH | `export PATH="$HOME/.local/bin:$PATH"` |

---

## 7. Related documents

- [SDK guide](Release-Deployment.en.md): extract-and-use integration (best for first-time users)
- [Recipe maintenance](misc/Package-Manager-Recipes.md): changing recipes, bumping versions, running verification
- [Release checklist](Release-Checklist.en.md): maintainer self-checks (including vcpkg / Conan steps)
- [Linux system dependencies](../build/docs/linux-dependencies.md): gn, freetype, X11, wayland
