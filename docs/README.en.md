English | [简体中文](README.md)

> Last synced: 2026-12-30

# nim_duilib Documentation Map

This is the entry page for `docs/`. It helps you get started in order and find the reference you need.

> Note: `docs/misc/` holds internal developer material (design specs, code reviews, performance analyses, roadmaps). Regular users do not need it; this page and the document map below list user-facing documents only.

## First Time Here? Read These 5 in Order

1. **Prepare the environment and run the samples**: building from source is the only case that needs the build environment. Install commands and requirements for every platform (Windows / macOS / Linux distributions / FreeBSD) are maintained only in the source repository's [Environment Setup](../build/docs/environment.en.md) (not shipped in SDK packages); afterwards run `python3 build/build.py doctor` and make sure there is no `[ERROR]`. Then follow [Quick Start (Windows + Visual Studio)](Getting-Started.en.md) or [Quick Start (CMake)](Getting-Started-CMake.en.md) to build and run the samples.
   Building your own app with the SDK package does not need that build environment — only a C++20 compiler, plus CMake 3.25+ when integrating through CMake (Windows MSVC can also use the `.vcxproj` integration directly); on Linux the X11, Freetype and Fontconfig development packages are still required. If you just want to see it running, download the experience package from GitHub Releases; no build required.
2. **Build your own app**: [Your First App: From a Window to a Distributable Program](FirstApp.en.md) — starting from an empty window, add an edit box, buttons, events, a list, multi-language and packaging/distribution, and see how the same code works with both "source-tree link" and "SDK package" projects.
3. **Look up references as needed**: [Window](Window.en.md), [Containers and Layouts](Box.en.md), [Control Reference](Control.en.md), [Events](Events.en.md), [Global Styles](Global.en.md).
4. **Adapt a sample**: [Sample Programs](Examples.en.md) — pick the sample closest to what you want to build.
5. **Ship to others**: [SDK Guide](Release-Deployment.en.md) (runtime files to ship, installation, upgrades and FAQ).

## Find by Task

| I want to... | Read these |
| :--- | :--- |
| Set up the environment and build the library and samples | [Environment Setup](../build/docs/environment.en.md) (run `python3 build/build.py doctor` first), [Quick Start (VS)](Getting-Started.en.md), [Quick Start (CMake)](Getting-Started-CMake.en.md), [Sample Programs](Examples.en.md) |
| Create my own project (source tree or SDK package) | [Your First App](FirstApp.en.md), [Quick Start (VS)](Getting-Started.en.md), [Quick Start (CMake)](Getting-Started-CMake.en.md), [SDK Guide](Release-Deployment.en.md), [Using via vcpkg / Conan](Package-Manager-Usage.en.md) |
| Build windows and layouts | [Window](Window.en.md), [Containers and Layouts](Box.en.md), [Self-Drawn Title Bar Guidelines](TitleBar.en.md), [Window Shadow](WindowShadow.en.md) |
| Use controls and handle events | [Control Reference](Control.en.md), [XML Node Names](XmlNode.en.md), [Events](Events.en.md), [XML Events](XmlEvents.en.md) |
| Change fonts, colors, images and shared styles | [Global Styles](Global.en.md), [Theme](Theme.en.md), [Theme Color Specification](ThemeColor.en.md) |
| Add Chinese/English support | [Multi-Language](MultiLang.en.md), [Global Styles](Global.en.md), and the multi-language attributes in [Control Reference](Control.en.md) |
| Message boxes, Toast, system notifications | [Message Box](MessageBox.en.md), [Toast](Toast.en.md), [System Notification](SystemNotification.en.md) |
| Embed web pages (CEF / WebView2) | [CEF Control](CEF.en.md), [Sample Programs](Examples.en.md) (WebView2 sections) |
| Menus, browser address bar, panel containers | [Menu](Menu.en.md), [Browser Address Bar](UrlBar.en.md), [Containers and Layouts](Box.en.md) |
| Validate XML and get editor completion | [XML Editing Helper Tools](XmlTools.en.md), [XML Node Names](XmlNode.en.md), [XML Events](XmlEvents.en.md) |
| Migrate from legacy DuiLib / upstream duilib | [Differences from Legacy DuiLib](Differences.en.md), [SDK Guide](Release-Deployment.en.md) |
| Package, publish and maintain SDK packages | [Release and Packaging](Release.en.md), [Release Checklist](Release-Checklist.en.md), [Publishing Guide](Release-Publishing.en.md) |

## Document Map

**Getting Started**

- [Quick Start (Windows + Visual Studio)](Getting-Started.en.md)
- [Quick Start (CMake, Windows/Linux/macOS/FreeBSD)](Getting-Started-CMake.en.md)
- [Your First App: From a Window to a Distributable Program](FirstApp.en.md)
- [Sample Programs](Examples.en.md)
- [Multi-Language (UI Text and Language Switching)](MultiLang.en.md)

**UI Basics**

- [Window](Window.en.md) | [Self-Drawn Title Bar Guidelines](TitleBar.en.md) | [Window Shadow](WindowShadow.en.md)
- [Containers and Layouts](Box.en.md) | [Control Reference](Control.en.md) | [Menu](Menu.en.md) | [Browser Address Bar](UrlBar.en.md)
- [Events](Events.en.md) | [XML Events](XmlEvents.en.md) | [XML Node Names](XmlNode.en.md) | [XML Editing Helper Tools](XmlTools.en.md)

**Styles and Themes**

- [Global Styles (fonts, colors, images and other resources)](Global.en.md) | [Theme](Theme.en.md) | [Theme Color Specification](ThemeColor.en.md)

**Built-in Components**

- [Modal Message Box](MessageBox.en.md) | [Non-Modal Toast](Toast.en.md) | [Native System Notification](SystemNotification.en.md) | [CEF Control](CEF.en.md)

**Integration, Build and Release**

- Building nim_duilib from source (maintained only in the source repository, not shipped in SDK packages): [Environment Setup](../build/docs/environment.en.md) | [Build Reference](../build/docs/build-reference.en.md) | [Artifact Layout](../build/docs/artifact-layout.en.md)
- [SDK Guide (installation, upgrade, migration and FAQ)](Release-Deployment.en.md)
- [Using nim_duilib via vcpkg / Conan](Package-Manager-Usage.en.md)
- [Release and Packaging](Release.en.md) | [Release Checklist](Release-Checklist.en.md) | [Publishing Guide (GitHub Release)](Release-Publishing.en.md)

**Overview and Differences**

- [Summary and Main Class Table](Summary.en.md) | [Differences from Legacy DuiLib](Differences.en.md)

## Documentation Conventions

- Chinese and English come in pairs: `X.md` is Simplified Chinese, `X.en.md` is English; each file has a language switch link at the top, and English files also carry a `Last synced` date.
- Code snippets in the docs are trimmed versions; complete runnable versions live in `examples/`, and UI/language resources live in `bin/resources/`. See [Sample Programs](Examples.en.md).
- Static checkers for UI XML are described in [XML Editing Helper Tools](XmlTools.en.md): `python docs/Tools/lint_xml.py`, `python docs/Tools/check_theme.py`.
- If a document disagrees with actual program behavior, the source code and the package's `MANIFEST.txt` take precedence; please report issues on GitHub Issues.
