export type UnlistenFn = () => void;

export interface InvokeOptions {
    /** Per-call timeout in ms (default 30000). */
    timeout?: number;
    /** Abort an in-flight invoke — sends a cancel message to the backend. */
    signal?: AbortSignal;
}

export interface QuantraBridge {
    protocolVersion?: number;
    invoke<T = any>(cmd: string, payload?: any, opts?: InvokeOptions): Promise<T>;
    emit(event: string, payload?: any, target?: number): void;
    listen<T = any>(event: string, callback: (payload: T) => void): UnlistenFn;
}

declare global {
    interface Window {
        __quantra__?: QuantraBridge;
    }
}

const BRIDGE_TIMEOUT_MS = 5000;

function getBridge(): Promise<QuantraBridge> {
    if (typeof window !== 'undefined' && window.__quantra__) {
        return Promise.resolve(window.__quantra__);
    }

    return new Promise((resolve, reject) => {
        if (typeof window === 'undefined') {
            resolve({
                invoke: async () => {
                    throw new Error('[Quantra] Not running in a browser window environment');
                },
                emit: () => {},
                listen: () => () => {},
            });
            return;
        }

        const onReady = (e: any) => {
            cleanup();
            resolve(e.detail || window.__quantra__!);
        };

        const interval = setInterval(() => {
            if (window.__quantra__) {
                cleanup();
                resolve(window.__quantra__!);
            }
        }, 30);

        // Do not poll forever — fail clearly when there's no native bridge
        const timeout = setTimeout(() => {
            cleanup();
            resolve({
                invoke: async () => {
                    throw new Error('[Quantra] Native bridge not found — running outside Quantra?');
                },
                emit: () => {},
                listen: () => () => {},
            });
        }, BRIDGE_TIMEOUT_MS);

        const cleanup = () => {
            window.removeEventListener('quantra:ready', onReady);
            clearInterval(interval);
            clearTimeout(timeout);
        };

        window.addEventListener('quantra:ready', onReady);
    });
}

// ---------------- core IPC ----------------

/**
 * Invoke a command registered on the backend and await its response.
 * @param cmd Command name (e.g. "greet" from app.handle, or "quantra:*" builtins)
 * @param payload Arguments passed to the handler as JSON
 * @param opts.timeout Per-call timeout in ms (default 30000)
 * @param opts.signal AbortSignal — aborting sends a cancel to the backend
 *   (cancellable handlers observe it via std::stop_token).
 */
export async function invoke<T = any>(cmd: string, payload: any = {}, opts?: InvokeOptions): Promise<T> {
    const bridge = await getBridge();
    return bridge.invoke<T>(cmd, payload, opts);
}

/** Emit an event to the C++ backend and all JS listeners. */
export async function emit(event: string, payload: any = {}): Promise<void> {
    const bridge = await getBridge();
    bridge.emit(event, payload);
}

/** Emit an event that is delivered ONLY to the window with the given id. */
export async function emitTo(windowId: number, event: string, payload: any = {}): Promise<void> {
    const bridge = await getBridge();
    bridge.emit(event, payload, windowId);
}

/**
 * Listen to events emitted by the C++ backend or the frontend.
 * Events: "window:resize|move|focus|blur|closed|navigation|deep_link|tray:menu",
 * "tray:click|doubleclick|rightclick", "menu:selected",
 * plus anything emitted via app.emit()/emit().
 */
export async function listen<T = any>(
    event: string,
    callback: (payload: T) => void
): Promise<UnlistenFn> {
    const bridge = await getBridge();
    return bridge.listen<T>(event, callback);
}

// ---------------- window ----------------

export const appWindow = {
    minimize: () => invoke('quantra:window_minimize'),
    maximize: () => invoke('quantra:window_maximize'),
    close: () => invoke('quantra:window_close'),
    show: () => invoke('quantra:window_show'),
    hide: () => invoke('quantra:window_hide'),
    focus: () => invoke('quantra:window_focus'),
    center: () => invoke('quantra:window_center'),
    startDrag: () => invoke('quantra:window_start_drag'),
    setTitle: (title: string) => invoke('quantra:window_set_title', { title }),
    setSize: (width: number, height: number) => invoke('quantra:window_set_size', { width, height }),
    setFullscreen: (fullscreen = true) => invoke('quantra:window_set_fullscreen', { fullscreen }),
    setZoom: (factor: number) => invoke('quantra:window_set_zoom', { factor }),
    setPosition: (x: number, y: number) => invoke('quantra:window_set_position', { x, y }),
    setAlwaysOnTop: (flag = true) => invoke('quantra:window_set_always_on_top', { flag }),
    setSkipTaskbar: (flag = true) => invoke('quantra:window_set_skip_taskbar', { flag }),
    setResizable: (flag = true) => invoke('quantra:window_set_resizable', { flag }),
    /** Click-through window — pointer events pass to windows below (Windows). */
    setIgnoreCursorEvents: (flag = true) => invoke('quantra:window_set_ignore_cursor', { flag }),
    getPosition: () => invoke<{ x: number; y: number }>('quantra:window_get_position'),
    getSize: () => invoke<{ width: number; height: number }>('quantra:window_get_size'),
    getState: () => invoke<{ maximized: boolean; minimized: boolean; closed: boolean }>('quantra:window_get_state'),
    /** Create a new application window; resolves to the new window's id. */
    create: (options: { title?: string; width?: number; height?: number; url?: string; frameless?: boolean } = {}) =>
        invoke<{ id: number }>('quantra:window_create', options).then(r => r.id),
    /** Evaluate JS in the webview and return the result. */
    eval: <T = any>(script: string) => invoke<T>('quantra:eval', { script }),
};

// ---------------- app ----------------

export const app = {
    quit: (code = 0) => invoke('quantra:app_quit', { code }),
    version: () => invoke<{ version: string; protocolVersion: number }>('quantra:app_version'),
    /** The deep-link URL the app was launched with ("" if none). Requires
     *  "protocols" + "singleInstance" in quantra.config.json. */
    launchUrl: () => invoke<{ url: string }>('quantra:app_launch_url').then(r => r.url),
};

/** Fires when the OS delivers a deep link (myapp://...) to the running instance. */
export function onDeepLink(callback: (url: string) => void): Promise<UnlistenFn> {
    return listen<{ url: string }>('window:deep_link', (e) => callback(e.url));
}

// ---------------- os ----------------

export const os = {
    info: () => invoke<{ platform: string; arch: string; hostname: string; cpuCount: number; totalMemoryMB: number }>('quantra:os_info'),
    paths: () => invoke<{ appData: string; localAppData: string; home: string; temp: string; desktop: string; documents: string; downloads: string; exeDir: string; cwd: string }>('quantra:paths'),
};

// ---------------- clipboard ----------------

export const clipboard = {
    readText: () => invoke<{ text: string }>('quantra:clipboard_read').then(r => r.text),
    writeText: (text: string) => invoke('quantra:clipboard_write', { text }),
};

// ---------------- dialogs ----------------

export interface DialogFilter {
    name: string;
    extensions: string[]; // e.g. ["png", "jpg"] or ["*"]
}

export const dialog = {
    openFile: (opts: { title?: string; filters?: DialogFilter[]; multiple?: boolean } = {}) =>
        invoke<{ cancelled: boolean; paths: string[] }>('quantra:dialog_open', opts),
    saveFile: (opts: { title?: string; defaultPath?: string; filters?: DialogFilter[] } = {}) =>
        invoke<{ cancelled: boolean; path?: string }>('quantra:dialog_save', opts),
    pickFolder: (opts: { title?: string } = {}) =>
        invoke<{ cancelled: boolean; path?: string }>('quantra:dialog_pick_folder', opts),
};

// ---------------- shell ----------------

export const shell = {
    /** Open a file or URL with the OS default application. */
    open: (target: string) => invoke('quantra:shell_open', { target }),
};

// ---------------- fs (allowlist-gated) ----------------
// Paths must live under a root declared in quantra.config.json "fsAllowlist"
// (aliases: $APPDATA $LOCALAPPDATA $HOME $TEMP $CWD $EXE_DIR $DESKTOP $DOCUMENTS $DOWNLOADS)

export const fs = {
    readTextFile: (path: string) =>
        invoke<{ content: string }>('quantra:fs_read', { path }).then(r => r.content),
    writeTextFile: (path: string, content: string, append = false) =>
        invoke('quantra:fs_write', { path, content, append }),
    readBinaryFile: (path: string) =>
        invoke<{ base64: string }>('quantra:fs_read_binary', { path }).then(r => r.base64),
    writeBinaryFile: (path: string, base64: string) =>
        invoke('quantra:fs_write_binary', { path, base64 }),
    readDir: (path: string) =>
        invoke<{ entries: { name: string; path: string; isDir: boolean; size: number }[] }>('quantra:fs_readdir', { path }).then(r => r.entries),
    mkdir: (path: string) => invoke('quantra:fs_mkdir', { path }),
    remove: (path: string) => invoke('quantra:fs_remove', { path }),
    rename: (from: string, to: string) => invoke('quantra:fs_rename', { from, to }),
    copy: (from: string, to: string) => invoke('quantra:fs_copy', { from, to }),
    /** Create a unique temp directory; resolves to its absolute path. */
    tempdir: (prefix = 'quantra') => invoke<{ path: string }>('quantra:fs_tempdir', { prefix }).then(r => r.path),
    exists: (path: string) => invoke<{ exists: boolean }>('quantra:fs_exists', { path }).then(r => r.exists),
    stat: (path: string) => invoke<{ isDir: boolean; size: number }>('quantra:fs_stat', { path }),
    /**
     * Watch a directory tree — resolves to {watchId}; changes arrive as
     * `fs:watch` events ({path, changes:[{file,action}]}). Stop with fs.unwatch().
     */
    watch: (path: string) =>
        invoke<{ watchId: number; path: string }>('quantra:fs_watch', { path }),
    unwatch: (watchId: number) => invoke('quantra:fs_unwatch', { watchId }),
};

// ---------------- global shortcuts ----------------

export const shortcuts = {
    /** Register a system-wide hotkey ("Ctrl+Shift+K"). Fires `window:shortcut`
     *  events with {id} even when the app is unfocused (Windows). */
    register: (accelerator: string, id?: string) =>
        invoke<{ id: string }>('quantra:shortcut_register', { accelerator, ...(id ? { id } : {}) }).then(r => r.id),
    unregister: (id: string) => invoke('quantra:shortcut_unregister', { id }),
};

// ---------------- tray / notifications ----------------

export const tray = {
    /** Create/update the system tray icon. */
    set: (opts: { icon?: string; tooltip?: string } = {}) => invoke('quantra:tray_set', opts),
    remove: () => invoke('quantra:tray_remove'),
};

export const notify = (title: string, body: string) =>
    invoke('quantra:notify', { title, body });

// ---------------- menus ----------------

export interface MenuItem {
    id?: string;
    label?: string;
    type?: 'item' | 'separator';
    enabled?: boolean;
    accelerator?: string;
    submenu?: MenuItem[];
}

export const menu = {
    /** Replace the native menu bar. */
    set: (items: MenuItem[]) => invoke('quantra:menu_set', { menu: items }),
    /** Show a context menu; resolves to the clicked item id or {cancelled:true}. */
    showContext: (items: MenuItem[], pos?: { x: number; y: number }) =>
        invoke<{ id: string; cancelled: boolean }>('quantra:context_menu', { items, ...(pos ?? {}) }),
};

// ---------------- http ----------------

export interface HttpRequestOptions {
    method?: string;                                   // default "GET"
    headers?: Record<string, string>;
    /** string or base64 body — set bodyIsBase64 for binary payloads. */
    body?: string;
    bodyIsBase64?: boolean;
    timeoutMs?: number;                                // default 30000
}

export interface HttpResponse {
    status: number;
    headers: Record<string, string>;
    /** Response body — text, or base64 when binary:true was requested. */
    body: string;
}

export const http = {
    /** Native HTTP request (WinHTTP on Windows) — bypasses webview CORS.
     *  Set binary:true to receive the body as base64. */
    request: (url: string, opts: HttpRequestOptions & { binary?: boolean } = {}) =>
        invoke<HttpResponse>('quantra:http_request', { url, ...opts }),
};
