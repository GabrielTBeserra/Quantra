# Getting Started with Quantra

Learn how to scaffold, develop, and build your first Quantra desktop application from scratch in under two minutes.

---

## Prerequisites

Before starting, ensure you have the following installed on your machine:

- **Node.js**: Version 18+ or 20+ (with `npm` or `pnpm`)
- **C++ Compiler**:
  - **Windows**: Visual Studio 2022/2026 with "Desktop development with C++" or MSVC / Clang
  - **Linux**: GCC 11+ or Clang 14+ with GTK3 and WebKitGTK (`sudo apt install libgtk-3-dev libwebkit2gtk-4.1-dev build-essential cmake`)
  - **macOS**: Xcode or Command Line Tools (`xcode-select --install`)
- **CMake**: Version 3.25 or higher

---

## 1. Create a New Project

Use the `create-quantra` scaffolding tool:

```bash
# Interactive template selector
npm create quantra my-app

# Or specify a framework template directly:
npx create-quantra my-app --template react-ts
npx create-quantra my-app --template vue-ts
npx create-quantra my-app --template vanilla-ts
```

---

## 2. Install Dependencies

Navigate into your newly created project folder and install dependencies:

```bash
cd my-app
npm install
```

> **Fully self-contained**: the generated project carries the entire Quantra C++ framework vendored inside `src-cpp/quantra/`. There is no git clone, no `FetchContent`, and no extra setup step — `npm install` is all it takes.

---

## 3. Run in Development Mode with Hot Reload

Start the development environment:

```bash
npm run dev
```

### What happens when you run `dev`?
1. The **Vite dev server** starts at `http://localhost:5173`.
2. The **C++ backend** is compiled using CMake in Debug mode.
3. A native desktop window appears showing your web frontend.
4. Any change saved in your frontend code (HTML, CSS, TypeScript, React, or Vue) is applied **instantly** via Vite Hot Module Replacement (HMR) without restarting the C++ application!

---

## 4. Build for Production

To produce an optimized release build:

```bash
npm run build
```

This will:
1. Run `vite build` to bundle your frontend into `dist/`.
2. Compile the C++20 backend with full compiler optimizations (`Release`).
3. Bundle the application into `build/Release/`.

---

## 5. Package for Distribution

To generate standalone distributable archives (.zip) ready for end users:

```bash
npm run package
```

The output will be placed in `out/`, containing:
- Standalone folder: `out/<app-name>-<platform>-<arch>/`
- Compressed archive: `out/<app-name>-v<version>-<platform>-<arch>.zip`
