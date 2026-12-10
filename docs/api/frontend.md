# Frontend SDK Reference (`quantra-api`)

The `quantra-api` package provides TypeScript and JavaScript bindings for communicating with the native C++ backend.

---

## Installation

```bash
npm install quantra-api
```

---

## Core bridge

### `invoke<T>(cmd: string, payload?: any, opts?: { timeout?: number }): Promise<T>`

Invokes a command registered in C++ and returns a Promise with the result. Rejects with a structured error (`{ code, message }`) on failure, or after `opts.timeout` milliseconds (default 30 s) if the backend never replies.

```typescript
import { invoke } from 'quantra-api';

const result = await invoke<{ greeting: string }>('greet', { name: 'Alice' });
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
await appWindow.setFullscreen(true);
await appWindow.setZoom(1.25);       // 125 %

const { x, y } = await appWindow.getPosition();
const { width, height } = await appWindow.getSize();
const { maximized, minimized } = await appWindow.getState();

await appWindow.startDrag();         // drag a frameless window by a custom titlebar
await appWindow.create({ title: 'Settings', width: 480, height: 640 }); // new window
const out = await appWindow.eval('1 + 1');  // evaluate JS in the webview
```

Window events (`focus`, `blur`, `close-requested`, …) are emitted to JS as `quantra:window` events.

## `app` — application

```typescript
import { app } from 'quantra-api';

const { version, protocolVersion } = await app.version();
await app.quit(0);
```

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
const exists = await fs.exists('$APPDATA/my-app');
const { isDir, size } = await fs.stat('$APPDATA/my-app/data');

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
await listen<string>('quantra:menu', (id) => {
  if (id === 'quit') app.quit();
});

// Context menu — resolves to the clicked item id:
const { id, cancelled } = await menu.showContext([
  { id: 'copy', label: 'Copy' },
  { id: 'paste', label: 'Paste' },
]);
```

---

## Platform availability

All commands work on **Windows**. On Linux and macOS, commands whose backend is not yet implemented reject with a `NOT_IMPLEMENTED` error and log a clear `[Quantra]` warning — they never fail silently.
