export type UnlistenFn = () => void;

export interface QuantraBridge {
    invoke<T = any>(cmd: string, payload?: any): Promise<T>;
    emit(event: string, payload?: any): void;
    listen<T = any>(event: string, callback: (payload: T) => void): UnlistenFn;
}

declare global {
    interface Window {
        __quantra__?: QuantraBridge;
    }
}

function getBridge(): Promise<QuantraBridge> {
    if (typeof window !== 'undefined' && window.__quantra__) {
        return Promise.resolve(window.__quantra__);
    }

    return new Promise((resolve) => {
        if (typeof window === 'undefined') {
            resolve({
                invoke: async () => {
                    throw new Error('[Quantra] Not running in browser window environment');
                },
                emit: () => {},
                listen: () => () => {},
            });
            return;
        }

        const onReady = (e: any) => {
            window.removeEventListener('quantra:ready', onReady);
            resolve(e.detail || window.__quantra__!);
        };

        window.addEventListener('quantra:ready', onReady);

        // Polling fallback in case event fired before listener attached
        const interval = setInterval(() => {
            if (window.__quantra__) {
                clearInterval(interval);
                window.removeEventListener('quantra:ready', onReady);
                resolve(window.__quantra__);
            }
        }, 30);
    });
}

/**
 * Invoke a C++ command registered on the backend and await its response.
 * @param cmd The command name registered in C++ (e.g. app.handle("greet", ...))
 * @param payload Arguments passed to the C++ handler as JSON
 */
export async function invoke<T = any>(cmd: string, payload: any = {}): Promise<T> {
    const bridge = await getBridge();
    return bridge.invoke<T>(cmd, payload);
}

/**
 * Emit an event from JavaScript to the C++ backend and other listeners.
 * @param event Name of the event
 * @param payload Event data
 */
export async function emit(event: string, payload: any = {}): Promise<void> {
    const bridge = await getBridge();
    bridge.emit(event, payload);
}

/**
 * Listen to events emitted by the C++ backend or frontend.
 * @param event Name of the event
 * @param callback Callback receiving the event payload
 * @returns An unlisten function to unsubscribe
 */
export async function listen<T = any>(
    event: string,
    callback: (payload: T) => void
): Promise<UnlistenFn> {
    const bridge = await getBridge();
    return bridge.listen<T>(event, callback);
}
