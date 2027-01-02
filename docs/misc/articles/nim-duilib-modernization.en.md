# Modernizing a Win32 UI Framework: from duilib to nim_duilib

> Note for readers: this is the maintainer's technical retrospective — how a 2010s Windows UI library moved to Skia rendering and cross-platform support while keeping its XML layout contract. All numbers and commands below are reproducible from the repository.
>
> Suggested channels: Reddit r/cpp, Hacker News (Show HN), dev.to, Medium. Chinese version: `nim-duilib-modernization.md`.

## 1. Why write desktop UI in C++ in 2026?

Not every desktop app should ship a browser engine.

C++ desktop UI still wins when you need:

- **A single double-clickable executable**, without a 100+ MB runtime;
- **Offline or air-gapped deployment**, where running a local HTTP server is not acceptable;
- **Heavy interaction** — large tables, trees, editors — with precise control over painting and input;
- **Fast startup and small memory footprint**, e.g. tray-resident utilities.

These requirements are common in industrial tools, internal ops clients and IM applications. On Windows, one of the traditional answers is **duilib**: describe the UI in XML, write logic in C++, get a small native window application.

## 2. Three inherited constraints

duilib's design is elegant: window, layout, controls and skin resources are all described in XML, while business code only handles events and data. But it stayed in the GDI/GDI+ era and carried three constraints:

1. **Limited rendering** — rounded corners, shadows, gradients, transparency and animation had to be assembled from images and custom painting; high DPI scaling looked blurry.
2. **Windows only** — window messages, drag & drop, tray and IME were bound to Win32, so no reuse on Linux or macOS.
3. **Primitive build and delivery** — an aged Visual Studio solution plus manual DLL copying, with no dependency management or SDK distribution.

NIM_Duilib_Framework improved things (more controls, a style system, CEF integration), but those three constraints remained.

nim_duilib's goal is to remove them one by one **without breaking the XML layout contract**, since for existing projects XML and resource files are the largest migration cost.

## 3. Change 1: rendering on Skia

Rendering is the foundation. Every control now paints onto an **offscreen Skia canvas**:

- the control tree is rendered to a Skia surface and submitted to the window as one unit, which gives natural double buffering and no flicker;
- anti-aliasing, rounded corners, shadows, gradients, layer blending and alpha become primitives — skin resources no longer need one image per effect;
- text goes through Skia's font backend, so **mixed-DPI multi-monitor setups** stay sharp.

The price is building Skia once (budget ~10 GB disk and 8 GB RAM for the first build; incremental builds afterwards). That is why `build.py` caches dependencies next to the repository.

## 4. Change 2: a thin platform layer — SDL3 outside Windows

Cross-platform does not mean rewriting the UI. It means **containing platform-specific code in a thin layer**:

| Capability | Windows | Linux / macOS / FreeBSD |
| :--- | :--- | :--- |
| Window & message loop | Win32 | SDL3 |
| Drag & drop, tray, notifications | Native APIs | Platform adapters |
| Rendering | Skia | Skia |
| Layout & styles | XML | XML (same files) |

The same XML and C++ logic builds for Windows 7/10/11 (x86/x64/arm64), Linux x64, macOS x64/arm64 and FreeBSD x64. Windows 7 remains supported through the CEF 109 branch.

An underrated benefit: **a thinner platform layer turns "add a platform" into "add a backend"**, instead of writing another UI framework.

## 5. Change 3: engineering the build and delivery

Legacy projects often compile, but nobody dares touch the build. nim_duilib collapses it into one command:

```bash
git clone https://github.com/rhett-lee/nim_duilib.git
cd nim_duilib
python3 build/build.py doctor   # environment check only, no repo changes
python3 build/build.py          # build library + examples
```

All four platforms share the same entry point: CMake + Visual Studio on Windows, CMake + Ninja on Unix, with Skia, SDL3, CEF and WebView2 downloaded and cached on demand. `doctor` reports compiler, CMake, Ninja and dependency root one by one, separating "environment problems" from "code problems".

Delivery does two things:

1. **SDK package** — headers, static libraries, a CMake package config (`find_package(nim_duilib)`) and MSVC `props/targets`, so downstream projects do not deal with library paths;
2. **Examples package** — 23 sample apps in an archive that runs without compiling, for quick evaluation.

The latest release switched both Windows archives from zip to solid 7z: the SDK went from 38.9 MB to 16.4 MB, and the examples package from 139.4 MB to 33.1 MB.

## 6. Change 4: the unglamorous essentials

Whether a UI framework is usable often depends on these:

- **High-DPI awareness** — render at the monitor's scale factor and adapt when the window moves across displays;
- **i18n and dynamic theming** — language, fonts and colors come from XML skin resources under `bin/resources`; swap resources, get a new look;
- **Embedded web content** — WebView2 and CEF on Windows, with both CEF 156 and 109 maintained (the latter for Windows 7);
- **Control breadth** — 50+ added controls and containers (virtual list, rich text, tree, tab bar, message bubbles, …) with 23 examples;
- **AI assistance** — three same-origin skills (Claude / WorkBuddy / TRAE) that let an assistant generate windows, XML layouts and event code.

## 7. Migrating from duilib or NIM_Duilib_Framework

The practical path, in order:

1. **XML and resources** — mostly reusable; the skin directory layout is unchanged;
2. **Control APIs** — class names and interfaces deliberately stay close to upstream; differences are concentrated in rendering and platform code and documented in `docs/Differences.md`;
3. **Toolchain** — projects pinned to VS2017/VS2019 use the `develop-cpp17` branch (C++17);
4. **Windows 7** — use the CEF 109 build path;
5. **Incremental replacement** — migrate base windows and common controls first, then the modules with heavy custom painting.

## 8. Scope and boundaries

Stating boundaries is more useful than listing features:

- It is a **UI layer**: networking, storage and business logic stay in your code or third-party libraries;
- **No visual designer** — layouts are written in XML and tuned by hot reload;
- The first build compiles Skia, so **disk and RAM matter**; use the examples package to evaluate without building;
- It is a poor fit for teams that want to avoid the C++ toolchain entirely — Electron or web stacks fit better there.

## 9. Five-minute start

```xml
<!-- A window with a title bar and a button (excerpt) -->
<Window caption="0,0,0,32" size="800,600" bkcolor="#FFFFFFFF">
  <VBox>
    <HBox height="32">
      <Label text="Hello nim_duilib" />
    </HBox>
    <Button name="btn_hello" text="Click me" width="120" height="32" />
  </VBox>
</Window>
```

```cpp
Button* btn = static_cast<Button*>(FindControl("btn_hello"));
btn->AttachClick([this](const EventArgs&) {
    ShowMsgBox(m_pWindow, _T("Hello from nim_duilib"));
    return true;
});
```

Or skip the build: download the Windows examples package and run `bin\basic.exe`.

## 10. Closing

The value of modernizing an old framework is not inventing a new wheel — it is **keeping existing assets usable**. If your team owns a pile of duilib-era XML and control code, moving to Skia and adding cross-platform plus proper engineering is usually far cheaper than a rewrite.

The project is MIT-licensed; code, docs and examples are all in the repository. If you maintain similar legacy UI code, drop by Discussions and share what broke for you.

- Repository: https://github.com/rhett-lee/nim_duilib
- Website (EN): https://rhett-lee.github.io/en/
- Releases: https://github.com/rhett-lee/nim_duilib/releases
- Docs index: https://github.com/rhett-lee/nim_duilib/blob/main/docs/Summary.md

## Appendix: publishing checklist

- Use the site hero screenshot (`controls.webp`) as the cover, and the theme-switching shot as the second image;
- Suggested tags: C++, Skia, desktop, UI framework, cross-platform;
- After publishing, add the article link to the README "Community and contributing" section for a backlink.
