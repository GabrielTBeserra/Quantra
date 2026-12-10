import React, { useState, useEffect } from 'react';
import { invoke, listen } from 'quantra-api';

export default function App() {
  const [name, setName] = useState('Developer');
  const [greetResult, setGreetResult] = useState('Awaiting command invocation...');
  
  const [limit, setLimit] = useState(50000);
  const [primesResult, setPrimesResult] = useState('Computation result will appear here...');
  const [computing, setComputing] = useState(false);

  const [eventMsg, setEventMsg] = useState('Hello from React');
  const [eventLog, setEventLog] = useState('No events received yet.');

  useEffect(() => {
    let unlisten: (() => void) | undefined;
    listen<{ message: string; timestamp: number }>('system_event', (payload) => {
      const time = new Date(payload.timestamp).toLocaleTimeString();
      setEventLog(`[${time}] ${payload.message}`);
    }).then((u) => {
      unlisten = u;
    });

    return () => {
      unlisten?.();
    };
  }, []);

  const handleGreet = async () => {
    setGreetResult('Invoking C++ command...');
    const t0 = performance.now();
    try {
      const res = await invoke<{ greeting: string; timestamp: number }>('greet', { name });
      const lat = (performance.now() - t0).toFixed(2);
      setGreetResult(`${res.greeting} (IPC latency: ${lat}ms)`);
    } catch (err: any) {
      setGreetResult(`C++ Error: ${err.message}`);
    }
  };

  const handleComputePrimes = async () => {
    setComputing(true);
    setPrimesResult(`Computing primes up to ${limit} in C++ background worker thread...`);
    const t0 = performance.now();
    try {
      const res = await invoke<{ limit: number; count: number; maxPrime: number }>('compute_primes', { limit });
      const elapsed = (performance.now() - t0).toFixed(2);
      setPrimesResult(`Found ${res.count} primes up to ${res.limit}. Highest prime: ${res.maxPrime} (Elapsed: ${elapsed}ms)`);
    } catch (err: any) {
      setPrimesResult(`C++ Error: ${err.message}`);
    } finally {
      setComputing(false);
    }
  };

  const handleTriggerEvent = async () => {
    try {
      await invoke('broadcast_event', { message: eventMsg });
    } catch (err: any) {
      setEventLog(`Error broadcasting: ${err.message}`);
    }
  };

  return (
    <div id="app">
      <header className="hero">
        <div className="badges">
          <span className="badge cpp">C++20</span>
          <span className="badge vite">React + Vite</span>
          <span className="badge tauri">System WebView</span>
        </div>
        <h1>Quantra</h1>
        <p className="tagline">High-performance native C++20 backend with React 18 frontend</p>
      </header>

      <section className="grid">
        <div className="card">
          <div className="card-header">
            <h3>Synchronous Command (invoke)</h3>
          </div>
          <p>Send JSON payload from React to native C++ and receive an immediate response.</p>
          <div className="input-group">
            <input 
              type="text" 
              value={name} 
              onChange={(e) => setName(e.target.value)} 
              placeholder="Enter name..."
            />
            <button onClick={handleGreet} className="btn btn-primary">Invoke C++</button>
          </div>
          <div className="output">{greetResult}</div>
        </div>

        <div className="card">
          <div className="card-header">
            <h3>Asynchronous Worker Thread</h3>
          </div>
          <p>C++ executes background workloads in a thread pool without freezing the React UI.</p>
          <div className="input-group">
            <input 
              type="number" 
              value={limit} 
              onChange={(e) => setLimit(parseInt(e.target.value, 10) || 1000)}
              min="1000" 
              max="1000000" 
              step="10000"
            />
            <button onClick={handleComputePrimes} disabled={computing} className="btn btn-secondary">
              {computing ? 'Computing...' : 'Compute Primes'}
            </button>
          </div>
          <div className="output">{primesResult}</div>
        </div>

        <div className="card">
          <div className="card-header">
            <h3>Bidirectional Event Bus</h3>
          </div>
          <p>C++ emits global events observed by React components via <code>listen()</code>.</p>
          <div className="input-group">
            <input 
              type="text" 
              value={eventMsg} 
              onChange={(e) => setEventMsg(e.target.value)} 
              placeholder="Event message..."
            />
            <button onClick={handleTriggerEvent} className="btn btn-accent">Emit Event</button>
          </div>
          <div className="output log">{eventLog}</div>
        </div>
      </section>

      <footer className="system-status">
        <div className="status-indicator">
          <span className="dot"></span>
          <span>Connected to C++20 Engine via IPC</span>
        </div>
        <div className="tech-stack">
          <span>WebView2</span> • <span>React 18</span> • <span>Vite 5</span>
        </div>
      </footer>
    </div>
  );
}
