const fs = require('fs');
const path = require('path');
const { spawn, execSync } = require('child_process');
const http = require('http');

let VERBOSE = false;
function setVerbose(v) { VERBOSE = v; }
function vlog(...args) { if (VERBOSE) console.log('\x1b[90m[verbose]\x1b[0m', ...args); }

function findCMake() {
    try {
        const out = execSync(process.platform === 'win32' ? 'where cmake' : 'which cmake', { stdio: 'pipe' }).toString();
        const firstLine = out.split(/\r?\n/)[0].trim();
        if (firstLine && fs.existsSync(firstLine)) {
            return firstLine;
        }
    } catch (_) {}

    if (process.platform === 'win32') {
        const vsDirs = [
            'C:\\Program Files\\Microsoft Visual Studio\\18\\Community',
            'C:\\Program Files\\Microsoft Visual Studio\\2022\\Community',
            'C:\\Program Files\\Microsoft Visual Studio\\2022\\Professional',
            'C:\\Program Files\\Microsoft Visual Studio\\2022\\Enterprise',
            'C:\\Program Files (x86)\\Microsoft Visual Studio\\2019\\Community',
            'C:\\Program Files\\CMake\\bin\\cmake.exe'
        ];

        for (const base of vsDirs) {
            if (base.endsWith('.exe') && fs.existsSync(base)) {
                return base;
            }
            const candidate = path.join(base, 'Common7\\IDE\\CommonExtensions\\Microsoft\\CMake\\CMake\\bin\\cmake.exe');
            if (fs.existsSync(candidate)) {
                return candidate;
            }
        }
    }

    return 'cmake';
}

function readConfig(cwd) {
    const configPath = path.join(cwd, 'quantra.config.json');

    if (configPath && fs.existsSync(configPath)) {
        try {
            return JSON.parse(fs.readFileSync(configPath, 'utf8'));
        } catch (e) {
            console.warn('[Quantra] Warning: could not parse config file:', e.message);
        }
    }
    return {
        title: 'Quantra App',
        width: 1024,
        height: 768,
        devUrl: 'http://localhost:5173',
        distPath: 'dist'
    };
}

function waitForUrl(urlStr, timeoutMs = 20000) {
    return new Promise((resolve, reject) => {
        const start = Date.now();
        const url = new URL(urlStr);

        function check() {
            const req = http.get({
                hostname: url.hostname,
                port: url.port,
                path: url.pathname || '/',
                timeout: 1000
            }, (res) => {
                resolve(true);
            });

            req.on('error', () => {
                if (Date.now() - start > timeoutMs) {
                    reject(new Error(`Timed out waiting for dev server at ${urlStr}`));
                } else {
                    setTimeout(check, 300);
                }
            });
            req.on('timeout', () => {
                req.destroy();
                if (Date.now() - start > timeoutMs) {
                    reject(new Error(`Timed out waiting for dev server at ${urlStr}`));
                } else {
                    setTimeout(check, 300);
                }
            });
        }

        check();
    });
}

function findExecutable(buildDir, appName = null) {
    const candidates = [];
    function search(dir) {
        if (!fs.existsSync(dir)) return;
        const entries = fs.readdirSync(dir, { withFileTypes: true });
        for (const ent of entries) {
            const full = path.join(dir, ent.name);
            if (ent.isDirectory()) {
                if (ent.name !== 'CMakeFiles' && ent.name !== '_deps') {
                    search(full);
                }
            } else if (ent.isFile()) {
                if (process.platform === 'win32' && ent.name.endsWith('.exe')) {
                    candidates.push(full);
                } else if (process.platform !== 'win32' && !ent.name.includes('.')) {
                    candidates.push(full);
                }
            }
        }
    }

    search(buildDir);

    if (candidates.length === 0) return null;
    if (appName) {
        const match = candidates.find(c => path.basename(c, path.extname(c)).toLowerCase() === appName.toLowerCase());
        if (match) return match;
    }
    // Filter out cmake/compiler helper executables
    const real = candidates.filter(c => !/^(cmake-|CompilerId|cmTC)/i.test(path.basename(c)));
    return real[0] || candidates[0];
}

function runCmd(cmd, args, cwd) {
    return new Promise((resolve, reject) => {
        const p = spawn(cmd, args, { cwd, stdio: VERBOSE ? 'inherit' : 'inherit' });
        p.on('close', code => code === 0 ? resolve() : reject(new Error(`${path.basename(cmd)} ${args[0]} failed with code ${code}`)));
    });
}

function cmakeArgs(buildDir, srcCppDir) {
    const args = ['-B', buildDir, '-S', srcCppDir];
    if (process.platform === 'win32') {
        args.push('-A', 'x64');
    }
    return args;
}

async function compileBackend(cmakeBin, srcCppDir, buildDir, configName) {
    await runCmd(cmakeBin, cmakeArgs(buildDir, srcCppDir), path.dirname(buildDir));
    await runCmd(cmakeBin, ['--build', buildDir, '--config', configName], path.dirname(buildDir));
}

async function dev(cwd = process.cwd(), opts = {}) {
    console.log('\x1b[36m%s\x1b[0m', 'Starting Quantra dev mode with Vite HMR...');
    const config = readConfig(cwd);
    const cmakeBin = findCMake();

    // Port override: --port N or config.devUrl
    let devUrl = config.devUrl || 'http://localhost:5173';
    if (opts.port) {
        const u = new URL(devUrl);
        u.port = String(opts.port);
        devUrl = u.toString().replace(/\/$/, '');
    }
    vlog('devUrl =', devUrl);

    // 1. Start Vite dev server
    console.log('\x1b[34m%s\x1b[0m', 'Starting Vite frontend dev server...');
    const npmCmd = process.platform === 'win32' ? 'npx.cmd' : 'npx';
    const viteArgs = ['vite'];
    if (opts.port) viteArgs.push('--port', String(opts.port));
    const viteProcess = spawn(npmCmd, viteArgs, {
        cwd,
        stdio: 'inherit',
        shell: true
    });

    const cleanup = () => {
        try {
            viteProcess.kill('SIGINT');
        } catch (_) {}
    };

    process.on('SIGINT', () => { cleanup(); process.exit(0); });
    process.on('SIGTERM', () => { cleanup(); process.exit(0); });

    // 2. Wait for the Vite server
    console.log(`Waiting for Vite server at ${devUrl}...`);
    try {
        await waitForUrl(devUrl);
        console.log('\x1b[32m%s\x1b[0m', `Vite server is up at ${devUrl}!`);
    } catch (err) {
        console.error('\x1b[31m%s\x1b[0m', `Warning: Vite server took too long to respond (${err.message}). Continuing...`);
    }

    // 3. Compile C++ backend
    console.log('\x1b[34m%s\x1b[0m', 'Compiling C++20 backend with CMake...');
    const srcCppDir = fs.existsSync(path.join(cwd, 'src-cpp')) ? path.join(cwd, 'src-cpp') : cwd;
    const buildDir = path.join(cwd, 'build');
    const appName = config.name || null;

    await compileBackend(cmakeBin, srcCppDir, buildDir, 'Debug');

    // 4. Locate and launch the C++ binary (filtered by app name)
    const exe = findExecutable(buildDir, appName);
    if (!exe) {
        cleanup();
        throw new Error('No C++ executable found in the build directory!');
    }

    console.log('\x1b[32m%s\x1b[0m', `Launching C++ application: ${exe} connected to ${devUrl}`);
    let appProcess = spawn(exe, [devUrl], {
        cwd: path.dirname(exe),
        stdio: 'inherit',
        env: { ...process.env, QUANTRA_VERBOSE: VERBOSE ? '1' : '0' }
    });
    let exitedByWatch = false;

    appProcess.on('close', (code) => {
        if (exitedByWatch) return; // watch restart handles it
        console.log(`[Quantra] Window closed (exit code ${code}).`);
        cleanup();
        process.exit(code || 0);
    });

    // 5. Watch src-cpp for changes -> rebuild + relaunch backend
    let rebuildTimer = null;
    let rebuilding = false;
    const watcher = fs.watch(srcCppDir, { recursive: true }, (_evt, filename) => {
        if (!filename || !/\.(cpp|hpp|h|mm|cc|cxx|rc|manifest|txt)$/i.test(filename)) return;
        if (filename.startsWith('build' + path.sep)) return;
        clearTimeout(rebuildTimer);
        rebuildTimer = setTimeout(async () => {
            if (rebuilding) return;
            rebuilding = true;
            console.log('\x1b[34m%s\x1b[0m', `\n[watch] ${filename} changed — rebuilding backend...`);
            try {
                await runCmd(cmakeBin, ['--build', buildDir, '--config', 'Debug'], cwd);
                const newExe = findExecutable(buildDir, appName);
                if (newExe) {
                    console.log('\x1b[32m%s\x1b[0m', '[watch] Relaunching app...');
                    exitedByWatch = true;
                    try { appProcess.kill(); } catch (_) {}
                    appProcess = spawn(newExe, [devUrl], {
                        cwd: path.dirname(newExe),
                        stdio: 'inherit',
                        env: { ...process.env, QUANTRA_VERBOSE: VERBOSE ? '1' : '0' }
                    });
                    appProcess.on('close', (code) => {
                        if (exitedByWatch) return;
                        cleanup();
                        process.exit(code || 0);
                    });
                    exitedByWatch = false;
                }
            } catch (e) {
                console.error('\x1b[31m%s\x1b[0m', `[watch] Rebuild failed: ${e.message}`);
            }
            rebuilding = false;
        }, 600);
    });
    watcher.unref?.();
}

async function build(cwd = process.cwd()) {
    console.log('\x1b[36m%s\x1b[0m', 'Building Quantra application for production...');
    const cmakeBin = findCMake();
    const config = readConfig(cwd);
    const appName = config.name || null;

    // 1. Vite build
    console.log('\x1b[34m%s\x1b[0m', '[1/3] Bundling Vite frontend to dist/...');
    const npmCmd = process.platform === 'win32' ? 'npx.cmd' : 'npx';
    const viteBuild = spawn(npmCmd, ['vite', 'build'], { cwd, stdio: 'inherit', shell: true });
    await new Promise((resolve, reject) => {
        viteBuild.on('close', code => code === 0 ? resolve() : reject(new Error(`Vite build failed with code ${code}`)));
    });

    // 2. Build C++ Release
    console.log('\x1b[34m%s\x1b[0m', '[2/3] Compiling C++20 backend in Release mode...');
    const srcCppDir = fs.existsSync(path.join(cwd, 'src-cpp')) ? path.join(cwd, 'src-cpp') : cwd;
    const buildDir = path.join(cwd, 'build');
    await compileBackend(cmakeBin, srcCppDir, buildDir, 'Release');

    // 3. Locate binary and copy dist
    const exe = findExecutable(buildDir, appName);
    if (!exe) {
        throw new Error('Release executable not found!');
    }

    const exeDir = path.dirname(exe);
    const distTarget = path.join(exeDir, 'dist');
    const distSrc = path.join(cwd, config.distPath || 'dist');

    if (fs.existsSync(distSrc)) {
        console.log('\x1b[34m%s\x1b[0m', `[3/3] Copying assets from ${distSrc} to ${distTarget}...`);
        fs.cpSync(distSrc, distTarget, { recursive: true });
    }

    const configFile = path.join(cwd, 'quantra.config.json');
    if (fs.existsSync(configFile)) {
        fs.copyFileSync(configFile, path.join(exeDir, 'quantra.config.json'));
    }

    console.log('\x1b[32m%s\x1b[0m', 'Build completed successfully!');
    console.log(`Executable: ${exe}`);
    return { exe, exeDir, config };
}

async function packageApp(cwd = process.cwd()) {
    const { exe, exeDir, config } = await build(cwd);

    console.log('\x1b[36m%s\x1b[0m', '\nPackaging application for distribution (Electron Forge style)...');

    let version = '0.1.0';
    const pkgPath = path.join(cwd, 'package.json');
    if (fs.existsSync(pkgPath)) {
        try {
            const pkg = JSON.parse(fs.readFileSync(pkgPath, 'utf8'));
            if (pkg.version) version = pkg.version;
        } catch (_) {}
    }

    const appName = config.name || path.basename(cwd);
    const platform = process.platform === 'win32' ? 'windows' : process.platform === 'darwin' ? 'macos' : 'linux';
    const arch = process.arch;

    const outBase = path.join(cwd, 'out');
    const bundleDirName = `${appName}-${platform}-${arch}`;
    const bundleDir = path.join(outBase, bundleDirName);
    const zipName = `${appName}-v${version}-${platform}-${arch}.zip`;
    const zipPath = path.join(outBase, zipName);

    if (fs.existsSync(bundleDir)) {
        fs.rmSync(bundleDir, { recursive: true, force: true });
    }
    fs.mkdirSync(bundleDir, { recursive: true });

    // Copy executable
    const exeName = path.basename(exe);
    fs.copyFileSync(exe, path.join(bundleDir, exeName));

    // Copy dependencies (e.g. WebView2Loader.dll on Windows)
    if (process.platform === 'win32') {
        const wv2Dll = path.join(exeDir, 'WebView2Loader.dll');
        if (fs.existsSync(wv2Dll)) {
            fs.copyFileSync(wv2Dll, path.join(bundleDir, 'WebView2Loader.dll'));
        }
    }

    // Copy config
    for (const cfg of ['quantra.config.json']) {
        const p1 = path.join(exeDir, cfg);
        const p2 = path.join(cwd, cfg);
        if (fs.existsSync(p1)) {
            fs.copyFileSync(p1, path.join(bundleDir, cfg));
            break;
        } else if (fs.existsSync(p2)) {
            fs.copyFileSync(p2, path.join(bundleDir, cfg));
            break;
        }
    }

    // Copy dist folder
    const distTarget = path.join(bundleDir, 'dist');
    const distSrc = path.join(cwd, config.distPath || 'dist');
    if (fs.existsSync(distSrc)) {
        fs.cpSync(distSrc, distTarget, { recursive: true });
    }

    // Runtime requirements note inside the bundle
    fs.writeFileSync(path.join(bundleDir, 'RUNTIME-REQUIREMENTS.txt'), [
        `${appName} — runtime requirements`,
        ``,
        process.platform === 'win32'
            ? `Windows: Microsoft Edge WebView2 Runtime must be installed.`
            : `Linux: gtk+-3.0 and webkit2gtk-4.1 (or 4.0) must be installed.`,
        process.platform === 'win32'
            ? `Most Windows 10/11 systems already have it. Otherwise:`
            : ``,
        process.platform === 'win32'
            ? `https://developer.microsoft.com/microsoft-edge/webview2`
            : ``,
        ``
    ].join('\n'));

    console.log(`Creating distributable archive: ${zipName}...`);

    if (process.platform === 'win32') {
        execSync(`powershell -NoProfile -Command "Compress-Archive -Path '${bundleDir}/*' -DestinationPath '${zipPath}' -Force"`);
    } else {
        execSync(`tar -czf "${zipPath.replace(/\.zip$/, '.tar.gz')}" -C "${bundleDir}" .`);
    }

    const stat = fs.existsSync(zipPath) ? fs.statSync(zipPath) : (fs.existsSync(zipPath.replace(/\.zip$/, '.tar.gz')) ? fs.statSync(zipPath.replace(/\.zip$/, '.tar.gz')) : null);
    const sizeMb = stat ? (stat.size / (1024 * 1024)).toFixed(2) : 'N/A';

    console.log('\x1b[32m%s\x1b[0m', '\nPackaging complete!');
    console.log(`Directory: \x1b[33m${bundleDir}\x1b[0m`);
    console.log(`Artifact:  \x1b[32m${fs.existsSync(zipPath) ? zipPath : zipPath.replace(/\.zip$/, '.tar.gz')}\x1b[0m (${sizeMb} MB)`);
    console.log('Ready for GitHub Releases or distribution upload.\n');
}

function clean(cwd = process.cwd()) {
    for (const dir of ['build', 'out']) {
        const p = path.join(cwd, dir);
        if (fs.existsSync(p)) {
            fs.rmSync(p, { recursive: true, force: true });
            console.log(`Removed ${p}`);
        }
    }
    console.log('\x1b[32m%s\x1b[0m', 'Clean complete.');
}

module.exports = {
    findCMake,
    readConfig,
    setVerbose,
    dev,
    build,
    packageApp,
    clean
};
