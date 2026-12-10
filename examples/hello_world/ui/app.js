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
            greetResult.textContent = 'Erro: Bridge C++ não encontrada!';
            return;
        }

        try {
            const name = nameInput.value || 'Mundo';
            greetResult.textContent = 'Chamando C++...';
            const start = performance.now();
            const res = await backend.invoke('greet', { name });
            const duration = (performance.now() - start).toFixed(2);
            greetResult.textContent = `${res.greeting} (Latência IPC: ${duration}ms)`;
        } catch (err) {
            greetResult.textContent = `Erro: ${err.message}`;
        }
    });

    // 2. Fibonacci async handler
    fibBtn.addEventListener('click', async () => {
        const backend = getBackend();
        if (!backend) return;

        try {
            const n = parseInt(fibInput.value, 10);
            fibResult.textContent = `Calculando Fib(${n}) em worker thread C++...`;
            const start = performance.now();
            const res = await backend.invoke('calculate_fibonacci', { n });
            const duration = (performance.now() - start).toFixed(2);
            fibResult.textContent = `Fib(${res.n}) = ${res.result} (Tempo total: ${duration}ms)`;
        } catch (err) {
            fibResult.textContent = `Erro: ${err.message}`;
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

        const message = eventMsgInput.value || 'Teste';
        try {
            await backend.invoke('trigger_notification', { message });
        } catch (err) {
            eventLog.textContent = `Erro ao disparar: ${err.message}`;
        }
    });
});
