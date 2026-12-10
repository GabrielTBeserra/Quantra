import { invoke, listen } from '@cppwebrender/api';

const nameInput = document.getElementById('nameInput') as HTMLInputElement;
const greetBtn = document.getElementById('greetBtn') as HTMLButtonElement;
const greetOutput = document.getElementById('greetOutput') as HTMLDivElement;

const primesInput = document.getElementById('primesInput') as HTMLInputElement;
const primesBtn = document.getElementById('primesBtn') as HTMLButtonElement;
const primesOutput = document.getElementById('primesOutput') as HTMLDivElement;

const eventInput = document.getElementById('eventInput') as HTMLInputElement;
const eventBtn = document.getElementById('eventBtn') as HTMLButtonElement;
const eventOutput = document.getElementById('eventOutput') as HTMLDivElement;

// 1. Synchronous greet call
greetBtn?.addEventListener('click', async () => {
  const name = nameInput.value || 'Developer';
  greetOutput.textContent = 'Invoking C++ command...';
  const t0 = performance.now();

  try {
    const res = await invoke<{ greeting: string; timestamp: number }>('greet', { name });
    const lat = (performance.now() - t0).toFixed(2);
    greetOutput.textContent = `${res.greeting} (IPC latency: ${lat}ms)`;
  } catch (err: any) {
    greetOutput.textContent = `C++ Error: ${err.message}`;
  }
});

// 2. Heavy async task in C++ worker thread
primesBtn?.addEventListener('click', async () => {
  const limit = parseInt(primesInput.value, 10) || 50000;
  primesOutput.textContent = `Computing prime numbers up to ${limit} in C++ background worker thread...`;
  const t0 = performance.now();

  try {
    const res = await invoke<{ limit: number; count: number; maxPrime: number }>('compute_primes', { limit });
    const elapsed = (performance.now() - t0).toFixed(2);
    primesOutput.textContent = `Found ${res.count} primes up to ${res.limit}. Highest prime: ${res.maxPrime} (Elapsed: ${elapsed}ms)`;
  } catch (err: any) {
    primesOutput.textContent = `C++ Error: ${err.message}`;
  }
});

// 3. Listen to C++ EventBus
listen<{ message: string; timestamp: number }>('system_event', (payload) => {
  const time = new Date(payload.timestamp).toLocaleTimeString();
  if (eventOutput) {
    eventOutput.textContent = `[${time}] ${payload.message}`;
  }
});

// Trigger notification event via C++
eventBtn?.addEventListener('click', async () => {
  const message = eventInput.value || 'Triggered notification';
  try {
    await invoke('broadcast_event', { message });
  } catch (err: any) {
    eventOutput.textContent = `Error broadcasting: ${err.message}`;
  }
});
