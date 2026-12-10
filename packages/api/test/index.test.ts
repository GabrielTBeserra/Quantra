import { describe, it, expect, beforeEach, vi } from 'vitest';

// The api module reads window.__quantra__ — simulate the native bridge
const messages: any[] = [];
let nextCbId = 1;

function makeBridge() {
    return {
        protocolVersion: 1,
        invoke: (cmd: string, payload: any) => {
            messages.push({ cmd, payload });
            if (cmd === 'echo') return Promise.resolve(payload);
            if (cmd === 'fail') {
                const e: any = new Error('nope');
                e.code = 'HANDLER_ERROR';
                return Promise.reject(e);
            }
            return Promise.resolve(true);
        },
        emit: (event: string, payload: any) => { messages.push({ event, payload }); },
        listen: (_event: string, _cb: any) => () => {},
    };
}

beforeEach(() => {
    messages.length = 0;
    (globalThis as any).window = { __quantra__: makeBridge() };
    vi.resetModules();
});

describe('quantra-api', () => {
    it('invoke resolves with handler result', async () => {
        const { invoke } = await import('../src/index');
        const res = await invoke('echo', { a: 1 });
        expect(res).toEqual({ a: 1 });
    });

    it('invoke propagates structured errors', async () => {
        const { invoke } = await import('../src/index');
        await expect(invoke('fail')).rejects.toMatchObject({ code: 'HANDLER_ERROR' });
    });

    it('emit posts to the bridge', async () => {
        const { emit } = await import('../src/index');
        await emit('evt', { v: 2 });
        expect(messages).toContainEqual({ event: 'evt', payload: { v: 2 } });
    });

    it('appWindow calls quantra: builtins', async () => {
        const { appWindow } = await import('../src/index');
        await appWindow.minimize();
        expect(messages).toContainEqual({ cmd: 'quantra:window_minimize', payload: {} });
    });

    it('fs maps paths correctly', async () => {
        const { fs } = await import('../src/index');
        await fs.writeTextFile('$APPDATA/x.txt', 'hi');
        expect(messages).toContainEqual({
            cmd: 'quantra:fs_write',
            payload: { path: '$APPDATA/x.txt', content: 'hi', append: false },
        });
    });

    it('getBridge fails clearly when no bridge exists', async () => {
        (globalThis as any).window = {
            addEventListener: () => {},
            removeEventListener: () => {},
        }; // no __quantra__
        const { invoke } = await import('../src/index');
        await expect(invoke('echo', {}, { timeout: 10 })).rejects.toThrow(/bridge/i);
    }, 10000);
});
