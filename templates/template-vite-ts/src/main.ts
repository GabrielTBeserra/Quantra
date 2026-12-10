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
  const name = nameInput.value || 'Gabriel';
  greetOutput.textContent = 'Enviando comando para o C++...';
  const t0 = performance.now();

  try {
    const res = await invoke<{ greeting: string; timestamp: number }>('greet', { name });
    const lat = (performance.now() - t0).toFixed(2);
    greetOutput.textContent = `${res.greeting} (Latência IPC: ${lat}ms)`;
  } catch (err: any) {
    greetOutput.textContent = `Erro do C++: ${err.message}`;
  }
});

// 2. Heavy async task in C++ worker thread
primesBtn?.addEventListener('click', async () => {
  const limit = parseInt(primesInput.value, 10) || 50000;
  primesOutput.textContent = `Calculando números primos até ${limit} em worker thread C++...`;
  const t0 = performance.now();

  try {
    const res = await invoke<{ limit: number; count: number; maxPrime: number }>('compute_primes', { limit });
    const elapsed = (performance.now() - t0).toFixed(2);
    primesOutput.textContent = `Encontrados ${res.count} primos até ${res.limit}. Maior primo: ${res.maxPrime} (Tempo total: ${elapsed}ms)`;
  } catch (err: any) {
    primesOutput.textContent = `Erro do C++: ${err.message}`;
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
  const message = eventInput.value || 'Notificação disparada!';
  try {
    await invoke('broadcast_event', { message });
  } catch (err: any) {
    eventOutput.textContent = `Erro ao emitir: ${err.message}`;
  }
});
