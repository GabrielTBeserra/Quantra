#!/usr/bin/env node

const { dev, build, packageApp, clean, setVerbose } = require('../src/index.js');

const argv = process.argv.slice(2);
const command = argv.find(a => !a.startsWith('-')) || 'dev';

// Parse flags: --port N / --port=N / --verbose / -v
const flags = {};
for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--port' || a === '-p') flags.port = argv[++i];
    else if (a.startsWith('--port=')) flags.port = a.split('=')[1];
    else if (a === '--verbose' || a === '-v') flags.verbose = true;
}

if (flags.verbose) setVerbose(true);

async function main() {
    try {
        if (command === 'dev') {
            await dev(process.cwd(), { port: flags.port ? Number(flags.port) : undefined });
        } else if (command === 'build') {
            await build();
        } else if (command === 'package' || command === 'bundle' || command === 'make') {
            await packageApp();
        } else if (command === 'clean') {
            clean();
        } else if (command === 'help' || command === '--help' || command === '-h') {
            console.log(`
Quantra CLI - High-performance C++20 Desktop Tooling with Vite

Usage:
  quantra dev [--port N]   Start Vite dev server + C++ app with HMR.
                           Watches src-cpp/ and rebuilds+relaunches on change.
  quantra build            Build frontend and compile C++ release binary
  quantra package          Package standalone distribution archive (.zip / .tar.gz)
  quantra clean            Remove build/ and out/ directories

Flags:
  -p, --port N   Dev server port override (default: devUrl in quantra.config.json)
  -v, --verbose  Verbose logging
`);
        } else {
            console.error(`Unknown command: "${command}". Run "quantra help".`);
            process.exit(1);
        }
    } catch (err) {
        console.error('\x1b[31m[Quantra Error]:\x1b[0m', err.message);
        process.exit(1);
    }
}

main();
