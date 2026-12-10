# Packaging & Distribution

Quantra provides built-in tools to package standalone distributables with a single command, inspired by **Electron Forge** and **Tauri Bundler**.

---

## The `package` Command

To build and package your application for the current operating system:

```bash
npm run package
# or
npx quantra package
```

### What the packaging step does:
1. Compiles the frontend with `vite build`.
2. Compiles the native C++ backend in `Release` mode (`/O2` on MSVC, `-O3` on GCC/Clang).
3. Creates a clean standalone bundle directory: `out/<app-name>-<platform>-<arch>/`.
4. Copies the executable, dynamic libraries (such as `WebView2Loader.dll`), configuration, and `dist/` web assets into the bundle.
5. Generates a standalone compressed archive:
   - **Windows**: `.zip`
   - **Linux & macOS**: `.tar.gz`

---

## Automated GitHub Releases via CI/CD

Each project generated with `create-quantra` includes `.github/workflows/release.yml`.

### Setting up automated releases:
1. Push your repository to GitHub.
2. In your repository settings, ensure GitHub Actions has write permissions (`Settings -> Actions -> General -> Workflow permissions -> Read and write permissions`).
3. Whenever you tag a version, push the tag:

```bash
git tag v1.0.0
git push origin v1.0.0
```

### Automated workflow execution:
- GitHub Actions spawns **Windows**, **Linux**, and **macOS** runners in parallel.
- Compiles the native binaries on each respective OS.
- Generates the `.zip` / `.tar.gz` distribution packages.
- Automatically creates a new **GitHub Release** and uploads all platform assets directly to the release page for user download!
