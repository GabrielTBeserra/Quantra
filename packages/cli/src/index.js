const fs = require('fs');
const path = require('path');
const { spawn, execSync } = require('child_process');
const http = require('http');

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
    const veloxPath = path.join(cwd, 'velox.config.json');
    const legacyPath = path.join(cwd, 'cppwebrender.config.json');
    const configPath = fs.existsSync(veloxPath) ? veloxPath : (fs.existsSync(legacyPath) ? legacyPath : null);

    if (configPath && fs.existsSync(configPath)) {
        try {
            return JSON.parse(fs.readFileSync(configPath, 'utf8'));
        } catch (e) {
            console.warn('[Velox] Warning: could not parse config file:', e.message);
        }
    }
    return {
        title: 'Velox App',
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
    // Return first executable that isn't cmake/compiler helper
    return candidates[0];
}

async function dev(cwd = process.cwd()) {
    console.log('\x1b[36m%s\x1b[0m', '⚡ Iniciando CppWebRender Dev Mode com Vite HMR...');
    const config = readConfig(cwd);
    const cmakeBin = findCMake();

    // 1. Iniciar Vite dev server
    console.log('\x1b[34m%s\x1b[0m', '▶ Iniciando Vite frontend dev server...');
    const npmCmd = process.platform === 'win32' ? 'npx.cmd' : 'npx';
    const viteProcess = spawn(npmCmd, ['vite'], {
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

    // 2. Aguardar o servidor Vite
    const devUrl = config.devUrl || 'http://localhost:5173';
    console.log(`⏳ Aguardando servidor Vite em ${devUrl}...`);
    try {
        await waitForUrl(devUrl);
        console.log('\x1b[32m%s\x1b[0m', `✓ Servidor Vite ativo em ${devUrl}!`);
    } catch (err) {
        console.error('\x1b[31m%s\x1b[0m', `Aviso: Servidor Vite demorou a responder (${err.message}). Continuando...`);
    }

    // 3. Compilar backend C++
    console.log('\x1b[34m%s\x1b[0m', '▶ Compilando backend C++20 com CMake...');
    const srcCppDir = fs.existsSync(path.join(cwd, 'src-cpp')) ? path.join(cwd, 'src-cpp') : cwd;
    const buildDir = path.join(cwd, 'build');

    const cmakeConfigArgs = ['-B', buildDir, '-S', srcCppDir];
    if (process.platform === 'win32') {
        cmakeConfigArgs.push('-A', 'x64');
    }

    const confRes = spawn(cmakeBin, cmakeConfigArgs, { cwd, stdio: 'inherit' });
    await new Promise((resolve, reject) => {
        confRes.on('close', code => code === 0 ? resolve() : reject(new Error(`CMake configure failed with code ${code}`)));
    });

    const buildRes = spawn(cmakeBin, ['--build', buildDir, '--config', 'Debug'], { cwd, stdio: 'inherit' });
    await new Promise((resolve, reject) => {
        buildRes.on('close', code => code === 0 ? resolve() : reject(new Error(`CMake build failed with code ${code}`)));
    });

    // 4. Localizar e executar o binário C++
    const exe = findExecutable(buildDir);
    if (!exe) {
        cleanup();
        throw new Error('Nenhum executável C++ encontrado no diretório de build!');
    }

    console.log('\x1b[32m%s\x1b[0m', `🚀 Abrindo aplicação C++: ${exe} conectada a ${devUrl}`);
    const appProcess = spawn(exe, [devUrl], {
        cwd: path.dirname(exe),
        stdio: 'inherit'
    });

    appProcess.on('close', (code) => {
        console.log(`[CppWebRender] Janela encerrada (código ${code}).`);
        cleanup();
        process.exit(code || 0);
    });
}

async function build(cwd = process.cwd()) {
    console.log('\x1b[36m%s\x1b[0m', '🔨 Compilando aplicação CppWebRender para Produção...');
    const cmakeBin = findCMake();
    const config = readConfig(cwd);

    // 1. Build do Vite
    console.log('\x1b[34m%s\x1b[0m', '▶ 1/3 Compilando frontend Vite para dist/...');
    const npmCmd = process.platform === 'win32' ? 'npx.cmd' : 'npx';
    const viteBuild = spawn(npmCmd, ['vite', 'build'], { cwd, stdio: 'inherit', shell: true });
    await new Promise((resolve, reject) => {
        viteBuild.on('close', code => code === 0 ? resolve() : reject(new Error(`Vite build failed with code ${code}`)));
    });

    // 2. Build C++ Release
    console.log('\x1b[34m%s\x1b[0m', '▶ 2/3 Compilando backend C++20 em modo Release...');
    const srcCppDir = fs.existsSync(path.join(cwd, 'src-cpp')) ? path.join(cwd, 'src-cpp') : cwd;
    const buildDir = path.join(cwd, 'build');

    const cmakeConfigArgs = ['-B', buildDir, '-S', srcCppDir];
    if (process.platform === 'win32') {
        cmakeConfigArgs.push('-A', 'x64');
    }

    const confRes = spawn(cmakeBin, cmakeConfigArgs, { cwd, stdio: 'inherit' });
    await new Promise((resolve, reject) => {
        confRes.on('close', code => code === 0 ? resolve() : reject(new Error(`CMake configure failed with code ${code}`)));
    });

    const buildRes = spawn(cmakeBin, ['--build', buildDir, '--config', 'Release'], { cwd, stdio: 'inherit' });
    await new Promise((resolve, reject) => {
        buildRes.on('close', code => code === 0 ? resolve() : reject(new Error(`CMake build failed with code ${code}`)));
    });

    // 3. Localizar binário e copiar dist
    const exe = findExecutable(buildDir);
    if (!exe) {
        throw new Error('Executável Release não encontrado!');
    }

    const exeDir = path.dirname(exe);
    const distTarget = path.join(exeDir, 'dist');
    const distSrc = path.join(cwd, config.distPath || 'dist');

    if (fs.existsSync(distSrc)) {
        console.log('\x1b[34m%s\x1b[0m', `▶ 3/3 Copiando assets de ${distSrc} para ${distTarget}...`);
        fs.cpSync(distSrc, distTarget, { recursive: true });
    }

    const configFile = path.join(cwd, 'cppwebrender.config.json');
    if (fs.existsSync(configFile)) {
        fs.copyFileSync(configFile, path.join(exeDir, 'cppwebrender.config.json'));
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
    for (const cfg of ['velox.config.json', 'cppwebrender.config.json']) {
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

module.exports = {
    findCMake,
    readConfig,
    dev,
    build,
    packageApp
};
