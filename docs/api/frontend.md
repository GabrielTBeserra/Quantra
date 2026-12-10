# Frontend SDK Reference (`quantra-api`)

The `quantra-api` package provides TypeScript and JavaScript bindings for communicating with the native C++ backend.

---

## Installation

```bash
npm install quantra-api
```

---

## Core bridge

### `invoke<T>(cmd: string, payload?: any, opts?: { timeout?: number; signal?: AbortSignal }): Promise<T>`

Invokes a command registered in C++ and returns a Promise with the result. Rejects with a structured error (`err.code`, `err.message`) on failure, `TIMEOUT` after `opts.timeout` milliseconds (default 30 s), or `AbortError` when `opts.signal` aborts — aborting also sends a cancel message so cancellable native handlers can stop early.

```typescript
import { invoke } from 'quantra-api';

const result = await invoke<{ greeting: string }>('greet', { name: 'Alice' });

// Cancellable:
const ctrl = new AbortController();
const p = invoke('long_task', {}, { signal: ctrl.signal });
ctrl.abort(); // rejects with AbortError
```

### `listen<T>(event: string, callback: (payload: T) => void): Promise<UnlistenFn>`

Registers an event listener for events emitted by C++ (`App::emit`), by other windows, or by JS `emit()`. Events emitted in one window are relayed to every open window.

```typescript
const unlisten = await listen<{ message: string }>('system_alert', (p) => {
  console.log(p.message);
});
unlisten(); // stop listening
```

### `emit(event: string, payload?: any): Promise<void>`

Emits an event to the C++ event bus **and** to all other windows' listeners.

```typescript
await emit('user_logged_in', { userId: 42 });
```

### `emitTo(windowId: number, event: string, payload?: any): Promise<void>`

Emits an event delivered **only** to the window with the given id (returned by `appWindow.create`).

```typescript
const id = await appWindow.create({ title: 'Preview' });
await emitTo(id, 'render', { markdown: '# hi' });
```

---

## `appWindow` — window control

```typescript
import { appWindow } from 'quantra-api';

await appWindow.minimize();
await appWindow.maximize();          // toggles maximize/restore
await appWindow.show(); await appWindow.hide();
await appWindow.focus();
await appWindow.center();
await appWindow.close();

await appWindow.setTitle('New title');
await appWindow.setSize(1280, 800);
await appWindow.setPosition(100, 100);
await appWindow.setFullscreen(true);
await appWindow.setZoom(1.25);       // 125 %
await appWindow.setAlwaysOnTop(true);
await appWindow.setSkipTaskbar(true);
await appWindow.setResizable(false);
await appWindow.setIgnoreCursorEvents(true); // click-through overlay (Windows)

const { x, y } = await appWindow.getPosition();   // content rect
const { width, height } = await appWindow.getSize();
const { maximized, minimized } = await appWindow.getState();

await appWindow.startDrag();         // drag a frameless window by a custom titlebar
const id = await appWindow.create({ title: 'Settings', width: 480, height: 640 });
const out = await appWindow.eval('1 + 1');  // evaluate JS in the webview
```

> ⚠️ `appWindow.eval` runs arbitrary JS in the page — treat it as a powerful capability: only call it with scripts you control, never with text assembled from untrusted input.

Window events are emitted to JS as `window:<name>`:

| Event | Payload |
| --- | --- |
| `window:resize` | `{ width, height }` |
| `window:move` | `{ x, y }` |
| `window:focus` / `window:blur` / `window:closed` | — |
| `window:navigation` | `{ phase: 'starting'\|'completed', url }` |
| `window:deep_link` | `{ url }` — deep link delivered to a running instance |
| `window:tray:menu` | `{ id }` — tray context-menu item clicked |
| `window:shortcut` | `{ id }` — global hotkey pressed (`shortcuts.register`) |

## `app` — application

```typescript
import { app, onDeepLink } from 'quantra-api';

const { version, protocolVersion } = await app.version();
const url = await app.launchUrl();            // deep link the app was opened with ("" if none)
const unlisten = await onDeepLink((url) => {  // deep links delivered while running
  console.log('opened via', url);
});
await app.quit(0);
```

Deep links require `"protocols"` + `"singleInstance": true` in `quantra.config.json` (Windows).

## `os` — system info & paths

```typescript
import { os } from 'quantra-api';

const info = await os.info();
// { platform: 'windows', arch: 'x64', hostname: 'DESKTOP-…', cpuCount: 8, totalMemoryMB: 16384 }

const paths = await os.paths();
// { appData, localAppData, home, temp, desktop, documents, downloads, exeDir, cwd }
```

## `clipboard`

```typescript
import { clipboard } from 'quantra-api';

await clipboard.writeText('hello');
const text = await clipboard.readText();
```

## `dialog` — native file dialogs

```typescript
import { dialog } from 'quantra-api';

const { cancelled, paths } = await dialog.openFile({
  title: 'Pick images',
  filters: [{ name: 'Images', extensions: ['png', 'jpg'] }],
  multiple: true,
});

const { path } = await dialog.saveFile({ defaultPath: 'report.txt' });
const { path: dir } = await dialog.pickFolder();
```

## `fs` — filesystem (allowlist-gated)

Every path must live under a root declared in `fsAllowlist` in `quantra.config.json` — otherwise the call rejects with `PERMISSION_DENIED`.

```typescript
import { fs } from 'quantra-api';

await fs.writeTextFile('$APPDATA/my-app/notes.txt', 'hello');
const content = await fs.readTextFile('$APPDATA/my-app/notes.txt');

const entries = await fs.readDir('$APPDATA/my-app');   // [{name, path, isDir, size}]
await fs.mkdir('$APPDATA/my-app/data');
await fs.remove('$APPDATA/my-app/notes.txt');
await fs.rename('$APPDATA/my-app/old.txt', '$APPDATA/my-app/new.txt');
await fs.copy('$APPDATA/my-app/a.txt', '$APPDATA/my-app/b.txt');
const tmp = await fs.tempdir('myapp');                  // unique temp dir
const exists = await fs.exists('$APPDATA/my-app');
const { isDir, size } = await fs.stat('$APPDATA/my-app/data');

// Watch a directory tree — changes arrive as "fs:watch" events:
const { watchId } = await fs.watch('$APPDATA/my-app');
await listen<{ path: string; changes: { file: string; action: string }[] }>(
  'fs:watch', (e) => console.log(e.changes)
);
await fs.unwatch(watchId);

const b64 = await fs.readBinaryFile('$APPDATA/my-app/blob.bin');
await fs.writeBinaryFile('$APPDATA/my-app/blob.bin', b64);
```

## `shell`

```typescript
import { shell } from 'quantra-api';

await shell.open('https://example.com');   // opens in the default browser
await shell.open('C:\\Users\\me\\file.pdf'); // opens with the default app
```

## `tray` & `notify` — system tray and notifications

```typescript
import { tray, notify } from 'quantra-api';

await tray.set({ icon: 'assets/tray.ico', tooltip: 'My App' });
await notify('Download finished', 'report.pdf saved');
await tray.remove();
```

> ℹ️ On Windows, `notify()` works through the tray icon — calling it with no tray creates a tray icon automatically (side effect by design; call `tray.set` first if you want to control its icon/tooltip).

## `menu` — native menus

```typescript
import { menu, listen } from 'quantra-api';

await menu.set([
  { label: 'File', submenu: [
    { id: 'open', label: 'Open…', accelerator: 'Ctrl+O' },
    { type: 'separator' },
    { id: 'quit', label: 'Quit' },
  ]},
]);

// Menu clicks arrive as events:
await listen<{ id: string }>('menu:selected', ({ id }) => {
  if (id === 'quit') app.quit();
});

// Context menu — resolves to the clicked item id:
const { id, cancelled } = await menu.showContext([
  { id: 'copy', label: 'Copy' },
  { id: 'paste', label: 'Paste' },
]);
```

## `shortcuts` — system-wide hotkeys

Registers a real global hotkey (`RegisterHotKey` on Windows) — fires even when the app is unfocused.

```typescript
import { shortcuts, listen } from 'quantra-api';

await shortcuts.register('Ctrl+Shift+K', 'palette');
await listen<{ id: string }>('window:shortcut', ({ id }) => {
  if (id === 'palette') openCommandPalette();
});
await shortcuts.unregister('palette');
```

## `http` — native HTTP client

Requests go through the OS HTTP stack (WinHTTP on Windows), bypassing webview CORS restrictions. Runs on a worker thread — it never blocks the UI.

```typescript
import { http } from 'quantra-api';

const res = await http.request('https://api.example.com/data', {
  method: 'POST',
  headers: { 'Content-Type': 'application/json' },
  body: JSON.stringify({ q: 'hello' }),
  timeoutMs: 10000,
});
// { status: 200, headers: {...}, body: '...' }

// Binary: request base64 back
const img = await http.request('https://example.com/i.png', { binary: true });
```

---

## Platform availability

All commands work on **Windows**. On Linux and macOS, commands whose backend is not yet implemented reject with a `NOT_IMPLEMENTED` error and log a clear `[Quantra]` warning — they never fail silently.
