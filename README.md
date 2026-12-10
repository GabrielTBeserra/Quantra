# CppWebRender

A lightweight, high-performance cross-platform desktop application framework inspired by **Tauri** and **Electron**, using **modern C++20** for the backend, the **system WebView** for rendering, and native support for the **Vite** ecosystem (Vanilla TypeScript, React, Vue, etc.).

---

## Benchmark Comparison: Electron vs Tauri vs CppWebRender

| Feature | Electron | Tauri | **CppWebRender** |
| :--- | :--- | :--- | :--- |
| **Backend Language** | Node.js (JavaScript) | Rust | **Modern C++20** |
| **Rendering Engine** | Bundled Chromium | System WebView | **System WebView** (WebView2 / WebKit) |
| **Executable Size** | ~120 MB - 180 MB | ~5 MB - 15 MB | **~250 KB - 1.8 MB** |
| **Memory Footprint (Idle)** | ~150 MB - 300 MB | ~30 MB - 50 MB | **~20 MB - 30 MB** |
| **Frontend Framework** | Any | Any (Vite) | **Any (Vite, React, Vue, TS, etc.)** |
| **Hot Module Replacement** | Complex setup | Built-in | **Built-in (`cppwebrender dev`)** |
| **Packaging & Distribution**| Electron Forge | Tauri Bundler | **Built-in (`cppwebrender package`)** |

---

## Quickstart (Create a New Project)

Create a production-ready application in seconds using the interactive CLI generator:

```bash
# Interactive scaffolding
npm create cppwebrender my-app

# Or select a framework directly:
npx create-cppwebrender my-app --template react-ts
npx create-cppwebrender my-app --template vue-ts
npx create-cppwebrender my-app --template vanilla-ts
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
4. Any modifications to HTML, CSS, TypeScript, React or Vue components are reflected **instantly** via **Hot Module Replacement (HMR)**!

---

## Production Build (`build`)

To generate the standalone optimized release binary:

```bash
npm run build
```

This will:
1. Run `vite build` to bundle and minify your frontend into `dist/`.
2. Compile the C++20 backend in `Release` mode with full compiler optimizations (`/O2` or `-O3`).
3. Bundle assets alongside the executable ready to run offline.

---

## Packaging for Distribution (Electron Forge style)

Just like `electron-forge make`, package a compressed, standalone release ready to distribute or upload to GitHub Releases:

```bash
npm run package
```

Outputs:
- Distribution directory: `out/<app-name>-<platform>-<arch>/`
- Distribution archive: `out/<app-name>-v<version>-<platform>-<arch>.zip` (under **200 KB** compressed!)

---

## Pre-Configured GitHub Actions CI/CD (`.github/workflows/release.yml`)

Every project generated with `create-cppwebrender` comes with a GitHub Actions workflow. When you push a git tag (e.g. `v1.0.0`), GitHub automatically builds binaries for **Windows, Linux, and macOS** and attaches the distributable archives to a GitHub Release!

```bash
git tag v1.0.0
git push origin v1.0.0
```

---

## Code Examples

### 1. Frontend (TypeScript with `@cppwebrender/api`)

```typescript
import { invoke, listen, emit } from '@cppwebrender/api';

// Synchronous command invocation
const res = await invoke<{ greeting: string }>('greet', { name: 'World' });
console.log(res.greeting);

// Asynchronous background computation in C++ worker thread
const primes = await invoke<{ count: number }>('compute_primes', { limit: 100000 });
console.log(`Primes calculated: ${primes.count}`);

// Listen to native events from C++
const unlisten = listen<{ message: string }>('system_event', (payload) => {
    console.log('Event received from C++:', payload.message);
});

// Emit events to backend
emit('user_action', { action: 'button_clicked' });
```

### 2. Backend (C++20 - `src-cpp/main.cpp`)

```cpp
#include <cppwebrender/app.hpp>
#include <chrono>

int main(int argc, char* argv[]) {
    cppwebrender::App app;

    // 1. Synchronous Command
    app.handle("greet", [](const cppwebrender::json& args) -> cppwebrender::json {
        std::string name = args.value("name", "World");
        return {
            {"greeting", "Hello " + name + "! Greetings from C++20."}
        };
    });

    // 2. Asynchronous Command (Runs on dedicated worker thread pool)
    app.handle_async("compute_primes", [](const cppwebrender::json& args, auto resolve, auto reject) {
        int limit = args.value("limit", 10000);
        if (limit <= 0) {
            reject("Invalid limit parameter");
            return;
        }

        // Heavy computation runs in background without freezing the UI loop
        int count = sieve_of_eratosthenes(limit);

        resolve({ {"count", count} });
    });

    // 3. Emit Events to Frontend
    app.handle("send_alert", [&app](const cppwebrender::json& args) -> cppwebrender::json {
        app.emit("system_event", {
            {"message", "Native event triggered from C++"}
        });
        return { {"success", true} };
    });

    // Create window from cppwebrender.config.json
    auto window = app.create_window_from_config("cppwebrender.config.json");

    return app.run();
}
```

---

## Configuration (`cppwebrender.config.json`)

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

## Supported Platforms

- **Windows 10 / 11**: Microsoft Edge WebView2 (`ICoreWebView2`) + Win32.
- **Linux**: WebKitGTK (`WebKitWebView`) + GTK3/4.
- **macOS**: Apple WebKit (`WKWebView`) + Cocoa.

---

## License

MIT License
