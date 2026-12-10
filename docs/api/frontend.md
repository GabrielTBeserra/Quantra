# Frontend SDK Reference (`quantra-api`)

The `quantra-api` package provides TypeScript and JavaScript bindings for communicating with the native C++ backend.

---

## Installation

```bash
npm install quantra-api
```

---

## Functions

### `invoke<T>(cmd: string, payload?: any): Promise<T>`

Invokes a command registered in C++ and returns a Promise with the result.

#### Example:
```typescript
import { invoke } from 'quantra-api';

interface GreetResponse {
  greeting: string;
  timestamp: number;
}

try {
  const result = await invoke<GreetResponse>('greet', { name: 'Alice' });
  console.log(result.greeting);
} catch (error) {
  console.error('C++ error:', error.message);
}
```

---

### `listen<T>(event: string, callback: (payload: T) => void): Promise<UnlistenFn>`

Registers an event listener to handle events emitted from the C++ backend. Returns an unlisten function.

#### Example:
```typescript
import { listen } from 'quantra-api';

interface NotificationPayload {
  message: string;
  level: string;
}

const unlisten = await listen<NotificationPayload>('system_alert', (payload) => {
  console.log(`[${payload.level}] ${payload.message}`);
});

// To stop listening later:
unlisten();
```

---

### `emit(event: string, payload?: any): Promise<void>`

Emits an event from JavaScript to the C++ event bus and other listening components.

#### Example:
```typescript
import { emit } from 'quantra-api';

await emit('user_logged_in', { userId: 42 });
```
