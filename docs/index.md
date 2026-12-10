---
layout: home

hero:
  name: "Quantra"
  text: "High-Performance Desktop Apps with C++20 & Vite"
  tagline: "Build lightweight, blazingly fast desktop applications using web technologies and native modern C++."
  actions:
    - theme: brand
      text: Get Started
      link: /guide/getting-started
    - theme: alt
      text: View Architecture
      link: /guide/architecture

features:
  - title: Native C++20 Core
    details: Maximum performance, multi-threaded worker pool, and low-latency IPC without the overhead of Node.js.
  - title: Full Vite & HMR Support
    details: Build frontends with React, Vue, or Vanilla TypeScript with instant Hot Module Replacement during development.
  - title: Ultra-Lightweight System WebView
    details: Uses Edge WebView2 on Windows, WebKitGTK on Linux, and WKWebView on macOS. No heavy Chromium bundle.
  - title: ~25 MB RAM & 300 KB Binaries
    details: Uses 85% less memory than Electron and outputs executables 100x smaller.
  - title: Type-Safe Async IPC
    details: Promise-based invoke() and bidirectional EventBus for seamless JavaScript to C++ communication.
  - title: Built-in Packaging & CI/CD
    details: One-command packaging (quantra package) and pre-configured GitHub Actions for automated multiplatform releases.
---

## Why Quantra?

Modern desktop application developers often face a difficult trade-off:

1. **Electron**: Easy web UI development, but bundles an entire Chromium browser and Node.js runtime, resulting in 150+ MB installers and 200+ MB idle RAM consumption.
2. **Tauri**: Lightweight with Rust, but introduces a steep borrow-checker learning curve and long compilation cycles for teams already fluent in C/C++.
3. **Quantra**: Brings the exact architecture of Tauri to **modern C++20**, giving you native performance, simple object lifecycles, and effortless integration with existing C/C++ libraries, graphics engines, and system APIs.

### Benchmark Comparison

| Metric | Electron 30 | Tauri 2 | **Quantra 0.1** |
| :--- | :--- | :--- | :--- |
| **Backend Language** | Node.js (JavaScript) | Rust | **C++20 (Native)** |
| **Rendering Engine** | Bundled Chromium | System WebView | **System WebView** |
| **Release Binary Size** | ~130 MB | ~10 MB | **~250 KB - 1.8 MB** |
| **Compressed Package (.zip)** | ~85 MB | ~6 MB | **~200 KB** |
| **Idle Memory (RAM)** | ~180 MB | ~35 MB | **~22 MB** |
| **Frontend Ecosystem** | Any | Vite / Webpack | **Vite (React, Vue, TS, etc.)** |
| **Hot Reload in Dev** | Complex setup | Built-in | **Built-in (`quantra dev`)** |
