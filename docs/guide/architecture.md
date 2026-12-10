# Architecture & Internals

Quantra is designed from first principles to solve the bloat and memory consumption issues inherent to traditional web-based desktop application frameworks.

---

## High-Level Architecture

```
┌─────────────────────────────────────────────────────────┐
│                    Web Frontend UI                      │
│             (Vite, React, Vue, TypeScript)              │
└───────────────────────────┬─────────────────────────────┘
                            │
               window.__quantra__.invoke()
               window.__quantra__.listen()
                            │
┌───────────────────────────▼─────────────────────────────┐
│                   System WebView                        │
│   Windows: WebView2 | Linux: WebKitGTK | macOS: WKWebView│
└───────────────────────────┬─────────────────────────────┘
                            │
                  Native WebMessage IPC
                            │
┌───────────────────────────▼─────────────────────────────┐
│                 Quantra C++20 Core                        │
│  ┌───────────────────────┐   ┌────────────────────────┐ │
│  │     IPCDispatcher     │   │   EventBus (Pub/Sub)   │ │
│  └───────────┬───────────┘   └────────────────────────┘ │
│              │                                          │
│  ┌───────────▼───────────┐   ┌────────────────────────┐ │
│  │  ThreadPool Workers   │   │   Virtual Host Server  │ │
│  └───────────────────────┘   └────────────────────────┘ │
└─────────────────────────────────────────────────────────┘
```

---

## 1. System WebView Engine

Unlike Electron, which ships a private copy of the Chromium browser (~120 MB), Quantra utilizes the operating system's built-in modern webview:

- **Windows 10 & 11**: **Microsoft Edge WebView2** (`ICoreWebView2`). Evergreen and updated automatically by Windows Update.
- **Linux**: **WebKitGTK** (`WebKitWebView`), standard across modern Linux desktop distributions (Ubuntu, Fedora, Arch).
- **macOS**: **Apple WebKit** (`WKWebView`), integrated directly into the Cocoa framework.

### Benefits:
- **Zero browser payload**: The application executable is measured in kilobytes, not hundreds of megabytes.
- **Shared memory**: The system web runtime shares resources with the OS, lowering idle memory to ~20 MB.
- **Native OS security**: Leverages operating system security patches automatically.

---

## 2. Multi-Threaded Asynchronous IPC

Quantra features a non-blocking IPC architecture:

1. **Synchronous RPC (`app.handle`)**:
   For quick queries (reading a configuration, checking system state, getting a timestamp), the command is processed immediately and the Promise resolves without delay.

2. **Asynchronous Tasks (`app.handle_async`)**:
   Long-running tasks (file I/O, database queries, cryptography, image processing, complex computations) are automatically dispatched to Quantra's internal **ThreadPool**.
   The C++ UI event loop is never blocked, keeping animations and user interactions butter-smooth at 60/120 FPS.

---

## 3. Virtual Host Asset Resolution

In production mode, Quantra maps your compiled `dist/` directory to a local secure origin:

- On Windows: `ICoreWebView2_3::SetVirtualHostNameToFolderMapping("app.localhost", dist_path, ...)`
- Standard URL: `https://app.localhost/index.html`

### Why is this better than a local HTTP server?
- **No port collisions**: You don't have to worry about port `3000` or `8080` being occupied by another program.
- **Security**: Local processes cannot access your application's private files over localhost sockets.
- **Zero network stack overhead**: Files are loaded directly from disk/memory streams into the WebView engine.
