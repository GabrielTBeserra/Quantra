# Configuration Reference

Every Quantra application is configured via a `quantra.config.json` file placed in the root directory.

The config file is located at runtime by searching (in order): the `QUANTRA_CONFIG` environment variable, the executable directory, then upward through parent directories. Set `QUANTRA_CONFIG=/absolute/path/quantra.config.json` to pin the location deterministically.

---

## Example `quantra.config.json`

```json
{
  "name": "my-app",
  "title": "My Desktop Application",
  "width": 1024,
  "height": 720,
  "minWidth": 400,
  "minHeight": 300,
  "resizable": true,
  "frameless": false,
  "fullscreen": false,
  "devTools": true,
  "singleInstance": false,
  "alwaysOnTop": false,
  "skipTaskbar": false,
  "crashReports": true,
  "zoom": 1.0,
  "icon": "assets/app.ico",
  "devUrl": "http://localhost:5173",
  "distPath": "dist",
  "customSchemeHost": "app.localhost",
  "allowedOrigins": ["https://cdn.example.com"],
  "fsAllowlist": ["$APPDATA/my-app", "$HOME/Documents/my-app"],
  "protocols": ["myapp"],
  "trayMenu": [
    { "id": "tray.show", "label": "Show Window" },
    { "type": "separator" },
    { "id": "tray.quit", "label": "Quit" }
  ],
  "menu": [
    { "label": "File", "submenu": [
      { "id": "open", "label": "Open…", "accelerator": "Ctrl+O" },
      { "type": "separator" },
      { "id": "quit", "label": "Quit" }
    ]}
  ]
}
```

---

## Properties Reference

| Property | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `name` | `string` | `"quantra-app"` | App identifier. Used for the user-data folder name and the single-instance mutex key. |
| `title` | `string` | `"Quantra Application"` | Default window title displayed on the native window titlebar. |
| `width` | `number` | `1024` | Initial window width in logical screen pixels. |
| `height` | `number` | `768` | Initial window height in logical screen pixels. |
| `minWidth` | `number` | `300` | Minimum allowed window width when resized by the user. |
| `minHeight` | `number` | `200` | Minimum allowed window height when resized by the user. |
| `resizable` | `boolean` | `true` | Whether the window can be resized by the user. |
| `frameless` | `boolean` | `false` | When true, removes the OS title bar and borders for custom header designs. Use `appWindow.startDrag()` from a custom titlebar to move the window. |
| `fullscreen` | `boolean` | `false` | Start the window in fullscreen mode. |
| `devTools` | `boolean` | `true` | Enables F12 DevTools inspection during development. |
| `singleInstance` | `boolean` | `false` | When true, a second launch of the app focuses the existing window instead of opening a new process (Windows). Deep links launched while running are forwarded to the existing instance. |
| `alwaysOnTop` | `boolean` | `false` | Keep the window above normal windows. |
| `skipTaskbar` | `boolean` | `false` | Hide the window from the taskbar (Windows). |
| `crashReports` | `boolean` | `true` | Install a crash handler that writes a minidump next to the executable on unhandled exceptions (Windows). |
| `zoom` | `number` | `1.0` | Initial webview zoom factor (1.0 = 100%). |
| `icon` | `string` | `""` | Path to a `.ico` file for the window/taskbar icon (Windows). |
| `devUrl` | `string` | `"http://localhost:5173"` | Development server URL monitored by `quantra dev`. When reachable, the webview navigates to it instead of `distPath`. |
| `distPath` | `string` | `"dist"` | Directory containing the compiled frontend production assets, served under the `customSchemeHost` origin. |
| `customSchemeHost` | `string` | `"app.localhost"` | Virtual domain mapped to the `distPath` folder (`https://app.localhost/`). |
| `url` | `string` | `""` | Load a remote URL directly instead of `devUrl`/`distPath`. |
| `allowedOrigins` | `string[]` | `[]` | Extra origins allowed to use the IPC bridge. The `devUrl`, `customSchemeHost`, and `url` origins are always allowed; messages from any other origin (e.g. a cross-origin iframe) are rejected. |
| `fsAllowlist` | `string[]` | `[]` | Directory roots the `fs.*` frontend commands may access. **Empty = all fs commands disabled.** Supports aliases: `$APPDATA`, `$LOCALAPPDATA`, `$HOME`, `$TEMP`, `$CWD`, `$EXE_DIR`, `$DESKTOP`, `$DOCUMENTS`, `$DOWNLOADS`. |
| `protocols` | `string[]` | `[]` | URI schemes the app owns (e.g. `"myapp"` handles `myapp://...`). Registered in the OS at startup; launches deliver `window:deep_link` events (Windows). |
| `trayMenu` | `object[]` | `null` | Tray icon context menu: `[{id,label,enabled}\|{type:"separator"}]`. Clicks arrive as `window:tray:menu` events with `{id}`. Requires a tray icon (`tray.set`). |
| `menu` | `object[]` | `null` | Native menu bar spec: `[{label, submenu:[{id,label,accelerator,enabled}]}]`. `accelerator` (`"Ctrl+O"`, `"F5"`, `"Ctrl+Shift+S"`) registers a real keyboard shortcut on Windows. Clicks are emitted as `menu:selected` events with `{id}`. |

---

## Security notes

- **`fsAllowlist` is deny-by-default.** If the array is missing or empty, every `fs.*` call from JS fails with `PERMISSION_DENIED`. Grant only the directories your app actually needs — e.g. `"$APPDATA/my-app"` instead of `$HOME`. Paths are canonicalized before checking (symlinks escaping the root are rejected); a small residual TOCTOU window exists if a symlink is swapped between the check and the file open — acceptable for a local app framework, but don't expose `fs.*` to untrusted content.
- **`allowedOrigins`** controls which web origins may invoke native commands. Third-party iframes and remote content are blocked by default — origins are matched exactly or at a host boundary, so `app.localhost.evil.com` does **not** pass.
- **`quantra:eval` / `appWindow.eval`** executes arbitrary JavaScript in the webview and is unrestricted by design — only feed it scripts you control.
- **Reserved prefix:** user code cannot register handlers starting with `quantra:` — the dispatcher rejects them (built-ins always win).
