document.addEventListener('DOMContentLoaded', () => {
    const nameInput = document.getElementById('nameInput');
    const greetBtn = document.getElementById('greetBtn');
    const greetResult = document.getElementById('greetResult');

    const fibInput = document.getElementById('fibInput');
    const fibBtn = document.getElementById('fibBtn');
    const fibResult = document.getElementById('fibResult');

    const eventMsgInput = document.getElementById('eventMsgInput');
    const eventBtn = document.getElementById('eventBtn');
    const eventLog = document.getElementById('eventLog');

    function getBackend() {
        return window.__cppwebrender__;
    }

    // 1. Greet handler
    greetBtn.addEventListener('click', async () => {
        const backend = getBackend();
        if (!backend) {
            greetResult.textContent = 'Error: C++ bridge not available!';
            return;
        }

        try {
            const name = nameInput.value || 'World';
            greetResult.textContent = 'Invoking native C++...';
            const start = performance.now();
            const res = await backend.invoke('greet', { name });
            const duration = (performance.now() - start).toFixed(2);
            greetResult.textContent = `${res.greeting} (IPC roundtrip: ${duration}ms)`;
        } catch (err) {
            greetResult.textContent = `Error: ${err.message}`;
        }
    });

    // 2. Fibonacci async handler
    fibBtn.addEventListener('click', async () => {
        const backend = getBackend();
        if (!backend) return;

        try {
            const n = parseInt(fibInput.value, 10);
            fibResult.textContent = `Computing Fib(${n}) in C++ background worker thread...`;
            const start = performance.now();
            const res = await backend.invoke('calculate_fibonacci', { n });
            const duration = (performance.now() - start).toFixed(2);
            fibResult.textContent = `Fib(${res.n}) = ${res.result} (Total elapsed: ${duration}ms)`;
        } catch (err) {
            fibResult.textContent = `Error: ${err.message}`;
        }
    });

    // 3. Listen to C++ EventBus
    if (getBackend()) {
        getBackend().listen('app_event', (payload) => {
            const time = new Date().toLocaleTimeString();
            eventLog.textContent = `[${time}] ${payload.message} (${payload.source})`;
        });
    } else {
        window.addEventListener('cppwebrender:ready', (e) => {
            e.detail.listen('app_event', (payload) => {
                const time = new Date().toLocaleTimeString();
                eventLog.textContent = `[${time}] ${payload.message} (${payload.source})`;
            });
        });
    }

    // Trigger notification via IPC
    eventBtn.addEventListener('click', async () => {
        const backend = getBackend();
        if (!backend) return;

        const message = eventMsgInput.value || 'Hello';
        try {
            await backend.invoke('trigger_notification', { message });
        } catch (err) {
            eventLog.textContent = `Error triggering event: ${err.message}`;
        }
    });
});
