# quantra-api

Frontend TypeScript/JavaScript SDK for [Quantra](https://github.com/GabrielTBeserra/Quantra) desktop applications. Provides the Promise-based bridge between your Vite frontend and the C++20 backend.

## Install

```bash
npm install quantra-api
```

## Usage

```typescript
import { invoke, emit, listen } from 'quantra-api';

// Call a C++ command registered via app.handle("greet", ...)
const res = await invoke<{ greeting: string }>('greet', { name: 'World' });
console.log(res.greeting);

// Listen to events emitted by the C++ backend
const unlisten = listen<{ message: string }>('system_event', (payload) => {
  console.log(payload.message);
});

// Emit an event to the backend
emit('user_action', { action: 'button_clicked' });

// Later: unsubscribe
unlisten();
```

## API

### `invoke<T>(cmd: string, payload?: any): Promise<T>`

Invokes a command registered in C++ with `app.handle()` or `app.handle_async()`. Resolves with the JSON value returned by the handler; rejects if the handler throws or calls `reject()`.

### `emit(event: string, payload?: any): Promise<void>`

Emits an event to the C++ event bus and to frontend listeners.

### `listen<T>(event: string, callback: (payload: T) => void): Promise<UnlistenFn>`

Subscribes to an event. Returns a function that removes the listener when called.

## How it works

Quantra injects a `window.__quantra__` bridge into the native WebView (WebView2 / WebKitGTK / WKWebView). This SDK wraps it with typed Promises, a `quantra:ready` handshake, and a graceful stub when running in a plain browser.

## Links

- [Full documentation](https://gabrieltbeserra.github.io/Quantra/)
- [Source code](https://github.com/GabrielTBeserra/Quantra)
- License: MIT
