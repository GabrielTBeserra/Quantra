<p align="center">
  <img src="assets/logo.svg" width="128" height="128" alt="Quantra logo">
</p>

<h1 align="center">Quantra</h1>

<p align="center">
  A lightweight, high-performance cross-platform desktop application framework inspired by <strong>Tauri</strong> and <strong>Electron</strong>, powered by <strong>modern C++20</strong>, the <strong>OS-native WebView</strong>, and first-class <strong>Vite</strong> integration.
</p>

---

## Benchmark Comparison: Electron vs Tauri vs Quantra

| Feature | Electron | Tauri | **Quantra** |
| :--- | :--- | :--- | :--- |
| **Backend Language** | Node.js (JavaScript) | Rust | **Modern C++20** |
| **Rendering Engine** | Bundled Chromium | System WebView | **System WebView** (WebView2 / WebKit) |
| **Executable Size** | ~120 MB - 180 MB | ~5 MB - 15 MB | **~250 KB - 1.8 MB** |
| **Memory Footprint (Idle)** | ~150 MB - 300 MB | ~30 MB - 50 MB | **~20 MB - 30 MB** |
| **Frontend Framework** | Any | Any (Vite) | **Any (Vite, React, Vue, TS, etc.)** |
| **Hot Module Replacement** | Complex setup | Built-in | **Built-in (`quantra dev`)** |
| **Packaging & Distribution**| Electron Forge | Tauri Bundler | **Built-in (`quantra package`)** |

---

## Prerequisites

- **Node.js** 18 or higher
- **CMake** 3.20+
- **C++20 compiler**:
  - Windows: Visual Studio 2022+ (Desktop development with C++)
  - Linux: `sudo apt install build-essential cmake libgtk-3-dev libwebkit2gtk-4.1-dev`
  - macOS: Xcode Command Line Tools (`xcode-select --install`)

---

## Quickstart (Create a New Project)

Create a production-ready application in seconds using the interactive CLI generator:

```bash
# Interactive scaffolding
npm create quantra my-app

# Or select a framework directly:
npx create-quantra my-app --template react-ts
npx create-quantra my-app --template vue-ts
npx create-quantra my-app --template vanilla-ts
```

Then install dependencies and start developing:

```bash
cd my-app
npm install
npm run dev
```

---

## Development Mode with Vite HMR (`dev`)

```bash
npm run dev
```

What happens under the hood:
1. Starts the **Vite dev server** at `http://localhost:5173`.
2. Automatically configures and compiles the **C++20 backend** with CMake in Debug mode.
3. Launches the native desktop window connected to Vite.
4. Any modifications to HTML, CSS, TypeScript, React or Vue components are reflected **instantly** via **Hot Module Replacement (HMR)** — no need to restart the app or recompile C++.

---

## Production Build (`build`)

To generate the standalone optimized release binary:

```bash
npm run build
```

This will:
1. Run `vite build` to bundle and minify your frontend into `dist/`.
2. Compile the C++20 backend in `Release` mode with full compiler optimizations (`/O2` or `-O3`).
3. Bundle assets alongside the executable, ready to run offline.

---

## Packaging for Distribution (Electron Forge style)

Just like `electron-forge make`, package a compressed, standalone release ready to distribute or upload to GitHub Releases:

```bash
npm run package
```

Outputs:
- Distribution directory: `out/<app-name>-<platform>-<arch>/`
- Distribution archive: `out/<app-name>-v<version>-<platform>-<arch>.zip` (under **300 KB** compressed!)

---

## Pre-Configured GitHub Actions CI/CD (`.github/workflows/release.yml`)

Every project generated with `create-quantra` comes with a GitHub Actions workflow. When you push a git tag (e.g. `v1.0.0`), GitHub automatically builds binaries for **Windows, Linux, and macOS** and attaches the distributable archives to a GitHub Release.

```bash
git tag v1.0.0
git push origin v1.0.0
```

---

## Project Structure

```text
my-app/
├── quantra.config.json       # Window title, size, dev server URL, etc.
├── package.json            # dev / build / package scripts
├── src/                    # Frontend (Vite + React / Vue / Vanilla TS)
└── src-cpp/                # Native C++20 backend — fully self-contained
    ├── CMakeLists.txt
    ├── main.cpp              # Your IPC command handlers
    └── quantra/              # Vendored Quantra framework (headers + sources)
                              # — no git clone or network fetch needed to build
```

---

## Code Examples

### 1. Frontend (TypeScript with `quantra-api`)

```typescript
import { invoke, listen, emit } from 'quantra-api';

// Synchronous command invocation
const res = await invoke<{ greeting: string }>('greet', { name: 'World' });
console.log(res.greeting);

// Asynchronous background computation in a C++ worker thread
const primes = await invoke<{ count: number }>('compute_primes', { limit: 100000 });
console.log(`Primes calculated: ${primes.count}`);

// Listen to native events from C++
const unlisten = listen<{ message: string }>('system_event', (payload) => {
    console.log('Event received from C++:', payload.message);
});

// Emit events to the backend
emit('user_action', { action: 'button_clicked' });
```

### 2. Backend (C++20 - `src-cpp/main.cpp`)

```cpp
#include <quantra/app.hpp>
#include <chrono>

int main(int argc, char* argv[]) {
    quantra::App app;

    // 1. Synchronous command
    app.handle("greet", [](const quantra::json& args) -> quantra::json {
        std::string name = args.value("name", "World");
        return {
            {"greeting", "Hello " + name + "! Greetings from C++20."}
        };
    });

    // 2. Asynchronous command (runs on a dedicated worker thread pool)
    app.handle_async("compute_primes", [](const quantra::json& args, auto resolve, auto reject) {
        int limit = args.value("limit", 10000);
        if (limit <= 0) {
            reject("Invalid limit parameter");
            return;
        }

        // Heavy computation runs in background without freezing the UI loop
        int count = sieve_of_eratosthenes(limit);

        resolve({ {"count", count} });
    });

    // 3. Emit events to the frontend
    app.handle("send_alert", [&app](const quantra::json& args) -> quantra::json {
        app.emit("system_event", {
            {"message", "Native event triggered from C++"}
        });
        return { {"success", true} };
    });

    // Create a window from quantra.config.json
    auto window = app.create_window_from_config("quantra.config.json");

    return app.run();
}
```

---

## Configuration (`quantra.config.json`)

```json
{
  "name": "my-app",
  "title": "My Desktop App",
  "width": 1024,
  "height": 720,
  "minWidth": 400,
  "minHeight": 300,
  "resizable": true,
  "frameless": false,
  "devTools": true,
  "devUrl": "http://localhost:5173",
  "distPath": "dist",
  "customSchemeHost": "app.localhost"
}
```

---

## How It Works

1. The **frontend** runs in the OS-native WebView (WebView2 on Windows, WebKitGTK on Linux, WKWebView on macOS) — no bundled Chromium.
2. Quantra injects a `window.__quantra__` bridge into every page.
3. `invoke()` serializes calls as JSON messages; the C++ **IPC dispatcher** routes them to registered handlers and resolves the Promise with the result.
4. `handle_async` commands run on a C++ **thread pool**, so heavy work never blocks the UI thread.
5. In production, `dist/` assets are served through a secure virtual host mapping — no local HTTP server needed.

---

## Supported Platforms

- **Windows 10 / 11**: Microsoft Edge WebView2 (`ICoreWebView2`) + Win32.
- **Linux**: WebKitGTK (`WebKitWebView`) + GTK3/4.
- **macOS**: Apple WebKit (`WKWebView`) + Cocoa.

---

## Real-World Testing

- **[QuantraTortureChamber](https://github.com/GabrielTBeserra/QuantraTortureChamber)** — a stress-test app built with Quantra that exercises the framework's IPC, window, filesystem, and event APIs in a real project.

---

## Documentation

Full documentation is available in the [`docs/`](docs/) directory (VitePress, deployed to GitHub Pages via `.github/workflows/docs.yml`).

- [Getting Started](docs/guide/getting-started.md)
- [Architecture](docs/guide/architecture.md)
- [Configuration](docs/guide/configuration.md)
- [Packaging & Distribution](docs/guide/packaging.md)
- [Frontend API Reference](docs/api/frontend.md)
- [Backend C++ API Reference](docs/api/backend.md)

---

## License

MIT License
