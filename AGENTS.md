# AGENTS.md — Quantra

Guidance for AI agents and contributors working in this repository.

## What this is

**Quantra** is a cross-platform desktop app framework: **C++20 backend + OS-native WebView + Vite frontend**, positioned as a lightweight alternative to Electron/Tauri (~250 KB–1.8 MB binaries, ~20–30 MB RAM).

## Repository layout

```
include/quantra/          # Public C++ API headers (app.hpp, window.hpp, webview.hpp,
                          # ipc.hpp, event.hpp, thread_pool.hpp, types.hpp,
                          # logger.hpp, platform_services.hpp, builtin_commands.hpp, version.hpp)
src/                      # Core implementation (app.cpp, ipc.cpp, thread_pool.cpp,
                          # builtin_commands.cpp = ~40 `quantra:*` internal IPC commands,
                          # platform_services_stub.cpp for Linux/macOS)
src/platform/windows/     # Win32 + WebView2 implementation
                          # (webview2_impl, win32_window, platform_services_win32.cpp
                          #  = dialogs/clipboard/tray/toast/menus/paths/single-instance)
src/platform/linux/       # GTK3 + WebKitGTK implementation (untested)
src/platform/macos/       # Cocoa + WKWebView implementation, Obj-C++ (untested)
cmake/FindOrFetchWebView2.cmake  # Downloads WebView2 SDK via NuGet on Windows
tests/                    # quantra_smoke_test — core IPC/eventbus smoke test (no webview)
packages/api/             # quantra-api — frontend TS SDK (invoke/emit/listen)
packages/cli/             # quantra-cli — `quantra dev|build|package` commands
packages/create-quantra/  # create-quantra — scaffolder + templates + framework/
                          # framework/ = VENDORED copy of the whole C++ core
                          # (include/, src/, cmake/, CMakeLists.txt, third_party/nlohmann)
                          # copied into every generated app as src-cpp/quantra/
                          # KEEP IN SYNC with include/ + src/ when the core changes!
templates/                # Mirror of create-quantra/templates (keep in sync!)
examples/hello_world/     # Example app built by root CMakeLists
docs/                     # VitePress docs site (deployed to GitHub Pages)
```

## Naming conventions

- C++: `namespace quantra`, `include/quantra/*.hpp`, static lib `quantra_core`
- JS bridge: `window.__quantra__`, ready event `quantra:ready`
- Config file: `quantra.config.json`
- npm packages: `quantra-api`, `quantra-cli`, `create-quantra`
- CLI binary name: `quantra`

## Build & test

### C++ core (Windows)

```bash
# CMake is bundled with Visual Studio (not on PATH by default):
CMAKE="/c/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
"$CMAKE" -B build -A x64          # ALWAYS pass -A x64 (32-bit cache breaks the build)
"$CMAKE" --build build --config Release
# Output: build/Release/quantra_core.lib + build/examples/hello_world/Release/hello_world.exe
```

If CMake config breaks, delete `build/` and re-run — stale cache is a known failure mode.

### Frontend SDK

```bash
cd packages/api && npm install && npm run build   # emits dist/index.js (CJS) + index.mjs (ESM) + index.d.ts
```

### End-to-end test (scaffold a real app)

```bash
cd /tmp   # or any empty dir
node /path/to/repo/packages/create-quantra/bin/index.js test-app --template vanilla-ts
cd test-app && npm install
# deps resolve to file:../repo/packages/* when run from the repo
npm run dev      # Vite HMR + compiled C++ window
npm run package  # produces out/*.zip release artifact
```

## Gotchas learned along the way

- **`shell: true` breaks `spawn(cmake)`** on Windows (path has spaces) — never use it for cmake calls.
- **WebView2 init needs COM**: `CoInitializeEx` in window ctor, `CoUninitialize` in dtor (else `0x800401f0`).
- **Vite watcher must ignore `build/`** (`server.watch.ignored`) or it crashes with EBUSY.
- **Docs package needs `"type": "module"`** (VitePress is ESM-only).
- `pwsh.exe` is NOT available on the dev machine — PowerShell copy steps fail non-fatally; keep them optional.
- `templates/` and `packages/create-quantra/templates/` are two copies — **edit both or keep them in sync**.
- **Generated apps are fully standalone**: the scaffolder vendors the entire C++ core into `src-cpp/quantra/`. No FetchContent, no git clone at configure time. If you change `include/` or `src/`, mirror it into `packages/create-quantra/framework/`.
- `packages/api` build emits both CJS (`dist/index.js`) and ESM (`dist/index.mjs`) via `tsconfig.esm.json` — don't break the two-step `npm run build`.

## Publishing (npm)

Packages publish with `--access public`. New package names go through npm's staged review (temporary `0.0.0-stage` placeholder) before going live. README.md files are auto-included in tarballs.

## Git

- Default branch: `main`
- Releases: tag `v*.*.*` triggers `.github/workflows/release.yml` (multi-platform builds → GitHub Release artifacts)
- Docs: push to `main` triggers `.github/workflows/docs.yml` → GitHub Pages deploy
