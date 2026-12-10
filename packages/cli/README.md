# quantra-cli

Command line interface for [Quantra](https://github.com/GabrielTBeserra/Quantra) desktop applications — dev server orchestration, production builds, and Electron-Forge-style packaging.

## Install

```bash
npm install --save-dev quantra-cli
```

## Commands

| Command | Description |
| :--- | :--- |
| `quantra dev` | Starts the Vite dev server with HMR, compiles the C++20 backend in Debug, and launches the native window connected to Vite |
| `quantra build` | Runs `vite build` and compiles the C++ backend in Release mode with optimizations |
| `quantra package` | Produces a distributable folder and compressed archive in `out/` (`.zip` / `.tar.gz`), ready for GitHub Releases |
| `quantra help` | Shows usage |

Typical `package.json` scripts in a Quantra project:

```json
{
  "scripts": {
    "dev": "quantra dev",
    "build": "quantra build",
    "package": "quantra package"
  }
}
```

## Requirements

- Node.js 18+
- CMake 3.20+
- A C++20 toolchain: MSVC (Windows), gcc/clang (Linux), Xcode CLT (macOS)

## Links

- [Full documentation](https://gabrieltbeserra.github.io/Quantra/)
- [Source code](https://github.com/GabrielTBeserra/Quantra)
- License: MIT
