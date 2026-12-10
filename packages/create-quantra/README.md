# create-quantra

Scaffold a new [Quantra](https://github.com/GabrielTBeserra/Quantra) desktop application — modern C++20 backend + OS-native WebView + Vite frontend. The lightweight alternative to Electron.

## Usage

```bash
npm create quantra my-app
```

Interactive mode asks which Vite framework to use:

```
Select a Vite frontend framework:
  1) Vanilla TypeScript (Default)
  2) React + TypeScript
  3) Vue 3 + TypeScript
```

Or pick a template directly:

```bash
npx create-quantra my-app --template react-ts
npx create-quantra my-app --template vue-ts
npx create-quantra my-app --template vanilla-ts
```

Then:

```bash
cd my-app
npm install
npm run dev
```

## What you get

```
my-app/
├── quantra.config.json       # Window title, size, dev URL, etc.
├── package.json              # dev / build / package scripts
├── vite.config.ts            # Vite config (build/ ignored by watcher)
├── src/                      # Frontend (Vite + your framework)
├── src-cpp/                  # C++20 backend (CMakeLists.txt + main.cpp)
│   └── quantra/              # Vendored Quantra framework — 100% standalone,
│                             # builds offline, no git clone or extra setup
└── .github/workflows/        # Pre-configured release CI
```

## Requirements

- Node.js 18+
- CMake 3.20+
- A C++20 toolchain: MSVC (Windows), gcc/clang (Linux), Xcode CLT (macOS)

## Links

- [Full documentation](https://gabrieltbeserra.github.io/Quantra/)
- [Source code](https://github.com/GabrielTBeserra/Quantra)
- License: MIT
