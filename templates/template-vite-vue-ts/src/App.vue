<script setup lang="ts">
import { ref, onMounted, onUnmounted } from 'vue';
import { invoke, listen } from '@cppwebrender/api';

const name = ref('Developer');
const greetResult = ref('Awaiting command invocation...');

const limit = ref(50000);
const primesResult = ref('Computation result will appear here...');
const computing = ref(false);

const eventMsg = ref('Hello from Vue');
const eventLog = ref('No events received yet.');

let unlisten: (() => void) | null = null;

onMounted(async () => {
  unlisten = await listen<{ message: string; timestamp: number }>('system_event', (payload) => {
    const time = new Date(payload.timestamp).toLocaleTimeString();
    eventLog.value = `[${time}] ${payload.message}`;
  });
});

onUnmounted(() => {
  if (unlisten) unlisten();
});

async function handleGreet() {
  greetResult.value = 'Invoking C++ command...';
  const t0 = performance.now();
  try {
    const res = await invoke<{ greeting: string; timestamp: number }>('greet', { name: name.value });
    const lat = (performance.now() - t0).toFixed(2);
    greetResult.value = `${res.greeting} (IPC latency: ${lat}ms)`;
  } catch (err: any) {
    greetResult.value = `C++ Error: ${err.message}`;
  }
}

async function handleComputePrimes() {
  computing.value = true;
  primesResult.value = `Computing primes up to ${limit.value} in C++ background worker thread...`;
  const t0 = performance.now();
  try {
    const res = await invoke<{ limit: number; count: number; maxPrime: number }>('compute_primes', { limit: limit.value });
    const elapsed = (performance.now() - t0).toFixed(2);
    primesResult.value = `Found ${res.count} primes up to ${res.limit}. Highest prime: ${res.maxPrime} (Elapsed: ${elapsed}ms)`;
  } catch (err: any) {
    primesResult.value = `C++ Error: ${err.message}`;
  } finally {
    computing.value = false;
  }
}

async function handleTriggerEvent() {
  try {
    await invoke('broadcast_event', { message: eventMsg.value });
  } catch (err: any) {
    eventLog.value = `Error broadcasting: ${err.message}`;
  }
}
</script>

<template>
  <div id="app">
    <header class="hero">
      <div class="badges">
        <span class="badge cpp">C++20</span>
        <span class="badge vite">Vue 3 + Vite</span>
        <span class="badge tauri">System WebView</span>
      </div>
      <h1>CppWebRender</h1>
      <p class="tagline">High-performance native C++20 backend with Vue 3 frontend</p>
    </header>

    <section class="grid">
      <div class="card">
        <div class="card-header">
          <h3>Synchronous Command (invoke)</h3>
        </div>
        <p>Send JSON payload from Vue to native C++ and receive an immediate response.</p>
        <div class="input-group">
          <input v-model="name" type="text" placeholder="Enter name..." />
          <button @click="handleGreet" class="btn btn-primary">Invoke C++</button>
        </div>
        <div class="output">{{ greetResult }}</div>
      </div>

      <div class="card">
        <div class="card-header">
          <h3>Asynchronous Worker Thread</h3>
        </div>
        <p>C++ executes background workloads in a thread pool without freezing the Vue UI.</p>
        <div class="input-group">
          <input v-model.number="limit" type="number" min="1000" max="1000000" step="10000" />
          <button @click="handleComputePrimes" :disabled="computing" class="btn btn-secondary">
            {{ computing ? 'Computing...' : 'Compute Primes' }}
          </button>
        </div>
        <div class="output">{{ primesResult }}</div>
      </div>

      <div class="card">
        <div class="card-header">
          <h3>Bidirectional Event Bus</h3>
        </div>
        <p>C++ emits global events observed by Vue components via <code>listen()</code>.</p>
        <div class="input-group">
          <input v-model="eventMsg" type="text" placeholder="Event message..." />
          <button @click="handleTriggerEvent" class="btn btn-accent">Emit Event</button>
        </div>
        <div class="output log">{{ eventLog }}</div>
      </div>
    </section>

    <footer class="system-status">
      <div class="status-indicator">
        <span class="dot"></span>
        <span>Connected to C++20 Engine via IPC</span>
      </div>
      <div class="tech-stack">
        <span>WebView2</span> • <span>Vue 3</span> • <span>Vite 5</span>
      </div>
    </footer>
  </div>
</template>
