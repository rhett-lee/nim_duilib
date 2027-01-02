# Contributing

[简体中文](CONTRIBUTING.md)

Thanks for your interest in nim_duilib. This document describes how to ask questions, report bugs, and contribute code or documentation so that review stays cheap for everyone. By participating you agree to follow the [Code of Conduct](CODE_OF_CONDUCT.en.md).

## 1. Pick the right channel

| What you want | Where to go |
| :--- | :--- |
| Usage questions, design advice, experience sharing | [Discussions](https://github.com/rhett-lee/nim_duilib/discussions) |
| Reproducible bugs | [Issues](https://github.com/rhett-lee/nim_duilib/issues/new?template=bug_report.md) |
| Well-defined feature requests | [Issues](https://github.com/rhett-lee/nim_duilib/issues/new?template=feature_request.md) |
| Security vulnerabilities | Report privately as described in [SECURITY.en.md](SECURITY.en.md); never open a public issue |

Search existing issues and discussions first, and make sure you are on the latest code — the bug may already be fixed. The documentation index is [docs/Summary.en.md](docs/Summary.en.md). For build problems, run `python3 build/build.py doctor` first.

## 2. Environment and build

Requirements and dependency installation are described in [README.en.md](README.en.md#requirements). All four platforms share one build entry point:

```bash
python3 build/build.py doctor     # environment self-check, does not touch the repo
python3 build/build.py            # Release build (the first run compiles Skia and takes a while)
python3 build/build.py test       # unit tests for build, docs and packaging scripts
```

On Windows run the same commands in cmd (`py -3` if `python3` is unavailable). The first build needs roughly 10 GB of disk and 8 GB of RAM; dependencies are cached next to the repository (relocate with `--deps-root`).

**What CI checks**: `.github/workflows/ci.yml` runs the XML attribute alias check (`build/check_attr_aliases.py --check`) plus every `test_*.py` module under `build/testing/` (7 today, discovered from the directory so new modules are picked up automatically) on ubuntu and windows; it does not compile Skia/CEF. A PR should at least pass `python3 build/build.py test` and the alias check locally.

**When you change these three places, regenerate the derived files**:

- **Public headers**: add/remove headers or change the "is it forwarded" rule only in [cmake/sdk_headers.json](cmake/sdk_headers.json) - both `build/pack.py` (release package) and `cmake/duilib_install.cmake` (install tree) read it, and editing anywhere else makes the two drift apart;
- **vcpkg port** (`packaging/vcpkg/ports/nim-duilib/`): any content change requires bumping `port-version` in `vcpkg.json` and then running `python3 build/vcpkg_versions.py --update` to recompute the `versions/` baseline; `--check` fails when the git-tree differs;
- **Skia patch archive** (`build/skia_patch/*.src.zip`): update `patchZipSha256` for that ref in `cmake/third_party_versions.json`, otherwise dependency preparation and `build.py doctor` report a hash mismatch.

## 3. Branches and commits

- **Open pull requests against `develop`**; `main` only collects release versions.
- One PR, one purpose: do not mix a bug fix, a new feature and a documentation cleanup in the same PR.
- Use `type(scope): summary` commit messages, in Chinese or English, matching the existing history:

  ```text
  fix(macos): fix unresponsive window buttons on custom title bars
  feat(ListCtrl): add cell editing callback
  docs(readme): add cross-platform build notes
  ```

  Common types: `feat`, `fix`, `docs`, `refactor`, `perf`, `test`, `build`, `chore`.
- Do not rewrite existing tags, and do not change the version number inside a PR (maintainers bump it at release time).

## 4. Code conventions

- **Language level**: C++20. New code must compile with MSVC on Windows and with gcc or clang on at least one Unix platform.
- **Formatting and static checks**: the repo ships [.clang-format](.clang-format) and [.clang-tidy](.clang-tidy); format the files you touch. XML attribute aliases are validated by `python3 build/check_attr_aliases.py --check`.
- **Scope**: only change files related to your goal — no drive-by refactors, no unrelated reformatting.
- **Cross-platform**: keep platform differences behind the existing platform branches and macros; never expose platform-private types in public headers.
- **Dependencies**: discuss new third-party dependencies in an issue or discussion first and state the license. Bundled components require an update to [THIRD-PARTY-NOTICES.en.md](THIRD-PARTY-NOTICES.en.md).
- **Compatibility**: headers reachable from `duilib/duilib.h` must stay usable directly by downstream projects. When renaming XML attributes, keep the historic aliases with the canonical spelling first.

## 5. Documentation requirements

- Documentation lives in [docs/](docs); the index is [docs/Summary.en.md](docs/Summary.en.md).
- **Keep both languages in sync**: `X.md` and `X.en.md` must be updated together; a one-sided change will be sent back during review.
- Relative links must resolve. After adding or moving documents, run `python3 build/build.py test`, which includes link and language-pairing checks.
- New controls or attributes require updates to [docs/Control.en.md](docs/Control.en.md) and to the matching example; put screenshots in `docs/Images/` and add `alt` text.

## 6. Pull request checklist

Before opening a PR:

- [ ] The PR targets `develop` and explains what changed and why
- [ ] `python3 build/build.py test` passes
- [ ] A Release build passes on at least one platform (Windows or Unix, include the command)
- [ ] Affected example programs run correctly
- [ ] Documentation is updated in both languages and links work
- [ ] No unrelated formatting, renames or leftover debug code
- [ ] No third-party code or assets, or their origin and license are stated

Review happens through PR comments; maintainers may ask you to split a PR or add tests. Once merged, your work appears in the [contributors list](https://github.com/rhett-lee/nim_duilib/graphs/contributors).

## 7. Platform verification

macOS arm64, Linux arm64 and distributions other than Ubuntu have no complete verification record yet (see [platform verification status](README.en.md#platform-verification-status)). If the build or examples work on such a platform, please report:

- platform and distribution version, CPU architecture
- compiler and version, CMake / Ninja / Python versions
- the exact build command and the `python3 build/build.py doctor` output
- which examples you ran and the result (logs or screenshots)

This project never documents an unverified platform as supported; please keep the same wording in your reports.

## 8. License

The project is MIT licensed, see [LICENSE](LICENSE). Your contributions are distributed under the same license; third-party code or assets must be attributed with their license.
