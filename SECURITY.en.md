# Security Policy

[简体中文](SECURITY.md)

## Supported versions

Security fixes land in `develop` and the latest release first, then ship with the next version:

| Version | Accepts security reports |
| :--- | :--- |
| Latest GitHub Release (and its `v*` tag) | ✅ |
| Latest commits on `main` / `develop` | ✅ |
| Older releases and date-only tags | ❌ upgrade to the latest version and retest first |

## Reporting a vulnerability

**Do not disclose vulnerability details through public issues, discussions, pull requests or social media.**

Use GitHub's private advisory flow:

1. Open <https://github.com/rhett-lee/nim_duilib/security/advisories/new>
2. Describe reproduction steps, impact and, if possible, the suggested fix
3. If that entry point is unavailable, contact the maintainer privately using the details on [@rhett-lee](https://github.com/rhett-lee)'s profile

Please include:

- affected version (`duilib/duilib_version.h`) and commit, platform / architecture / compiler
- vulnerability class and impact (arbitrary file read, heap overflow, code execution, denial of service, ...)
- a minimal reproduction: example name, XML snippet, image source, or SDK package name plus build flags
- whether the issue is already public or reported upstream (Skia, CEF, libjpeg-turbo, zlib, ...)
- optional fix suggestion or patch

## Process

1. Maintainers confirm and reproduce the report, asking for details when needed
2. Impact, fix approach and CVE need are assessed privately
3. The fix lands in `develop` and ships with the next release; release notes credit the reporter unless anonymity is requested
4. Technical details are discussed publicly only after the fix is released

## Usage guidance

nim_duilib parses untrusted input (XML layouts, images, resource packages, remote web content), so applications must bound that input themselves:

- **XML layouts**: load layouts only from trusted sources; never pass user-uploaded XML straight into `GlobalManager::CreateBox` or `XmlBox::LoadXmlData`.
- **Image decoding**: the framework ships decompression-bomb protection (`ImageLoadLimits`, adjustable via `GlobalManager` for dimension, pixel and file-size limits), but edge services should still cap upload sizes.
- **Resource and archive files**: verify origin and checksums before extracting; never auto-extract untrusted archives.
- **CEF / WebView2**: treat web content as untrusted, keep the browser subprocess sandbox enabled, never expose the local filesystem through custom schemes, and track upstream security advisories for the CEF runtime you bundle.
- **Third-party components**: bundled components and licenses are listed in [THIRD-PARTY-NOTICES.en.md](THIRD-PARTY-NOTICES.en.md); follow their advisories as well.

## Out of scope

- Issues caused by application code, deployment configuration or permission settings
- Issues already fixed in the latest version
- Issues that only affect combinations the project explicitly does not support (for example legacy CEF combinations outside Windows 7)
- Issues requiring local physical access or a user actively running a malicious script
