#!/usr/bin/env node

const fs = require('fs');
const path = require('path');
const readline = require('readline');

function askQuestion(query) {
    const rl = readline.createInterface({
        input: process.stdin,
        output: process.stdout
    });
    return new Promise(resolve => rl.question(query, ans => {
        rl.close();
        resolve(ans.trim());
    }));
}

function copyRecursiveSync(src, dest, replacements = {}) {
    if (!fs.existsSync(dest)) {
        fs.mkdirSync(dest, { recursive: true });
    }

    const entries = fs.readdirSync(src, { withFileTypes: true });

    for (const entry of entries) {
        const srcPath = path.join(src, entry.name);
        const destName = entry.name === '_gitignore' ? '.gitignore' : entry.name;
        const destPath = path.join(dest, destName);

        if (entry.isDirectory()) {
            if (entry.name === 'node_modules' || entry.name === 'build' || entry.name === 'dist') {
                continue;
            }
            copyRecursiveSync(srcPath, destPath, replacements);
        } else {
            let content = fs.readFileSync(srcPath, 'utf8');
            for (const [key, val] of Object.entries(replacements)) {
                content = content.split(key).join(val);
            }
            fs.writeFileSync(destPath, content, 'utf8');
        }
    }
}

async function main() {
    console.log('\x1b[36m%s\x1b[0m', '════════════════════════════════════════════════════');
    console.log('\x1b[36m%s\x1b[0m', '  Quantra - Desktop Apps with C++20 and Vite');
    console.log('\x1b[36m%s\x1b[0m', '════════════════════════════════════════════════════\n');

    const rawArgs = process.argv.slice(2);
    let projectName = '';
    let templateName = '';

    for (let i = 0; i < rawArgs.length; i++) {
        if (rawArgs[i] === '--template' || rawArgs[i] === '-t') {
            templateName = rawArgs[i + 1] || '';
            i++;
        } else if (!rawArgs[i].startsWith('-') && !projectName) {
            projectName = rawArgs[i];
        }
    }

    if (!projectName) {
        projectName = await askQuestion('Project name (e.g. my-desktop-app): ');
    }
    if (!projectName) {
        projectName = 'quantra-app';
    }

    if (!templateName) {
        console.log('\nSelect a Vite frontend framework:');
        console.log('  1) Vanilla TypeScript (Default)');
        console.log('  2) React + TypeScript');
        console.log('  3) Vue 3 + TypeScript');
        const choice = await askQuestion('Choice [1]: ');
        if (choice === '2' || choice.toLowerCase() === 'react') {
            templateName = 'react-ts';
        } else if (choice === '3' || choice.toLowerCase() === 'vue') {
            templateName = 'vue-ts';
        } else {
            templateName = 'vanilla-ts';
        }
    }

    const templateFolderMap = {
        'vanilla': 'template-vite-vanilla-ts',
        'vanilla-ts': 'template-vite-vanilla-ts',
        'react': 'template-vite-react-ts',
        'react-ts': 'template-vite-react-ts',
        'vue': 'template-vite-vue-ts',
        'vue-ts': 'template-vite-vue-ts'
    };

    const targetTemplateFolder = templateFolderMap[templateName.toLowerCase()] || 'template-vite-vanilla-ts';

    const targetDir = path.resolve(process.cwd(), projectName);
    if (fs.existsSync(targetDir) && fs.readdirSync(targetDir).length > 0) {
        console.error(`\x1b[31mError: Directory "${projectName}" already exists and is not empty!\x1b[0m`);
        process.exit(1);
    }

    const possibleTemplates = [
        path.join(__dirname, '..', '..', '..', 'templates', targetTemplateFolder),
        path.join(__dirname, '..', 'templates', targetTemplateFolder)
    ];

    const templateDir = possibleTemplates.find(p => fs.existsSync(p));
    if (!templateDir) {
        console.error(`\x1b[31mError: Template directory for "${targetTemplateFolder}" not found!\x1b[0m`);
        process.exit(1);
    }

    console.log(`\nCreating project in \x1b[33m${targetDir}\x1b[0m (Template: ${templateName})...`);

    const localApiDir = path.resolve(__dirname, '..', '..', 'api');
    const localCliDir = path.resolve(__dirname, '..', '..', 'cli');

    // Track our own version — quantra-api/quantra-cli release in lockstep with
    // create-quantra, so "^<our version>" always resolves to the matching
    // published packages instead of a stale hardcoded range.
    const ownVersion = JSON.parse(
        fs.readFileSync(path.join(__dirname, '..', 'package.json'), 'utf8')
    ).version;
    let apiDep = `^${ownVersion}`;
    let cliDep = `^${ownVersion}`;

    if (fs.existsSync(localApiDir)) {
        apiDep = `file:${path.relative(targetDir, localApiDir).replace(/\\/g, '/')}`;
    }
    if (fs.existsSync(localCliDir)) {
        cliDep = `file:${path.relative(targetDir, localCliDir).replace(/\\/g, '/')}`;
    }

    const replacements = {
        '{{PROJECT_NAME}}': projectName,
        'template-vite-ts': projectName,
        'template-vite-react-ts': projectName,
        'template-vite-vue-ts': projectName,
        'template-vite-vanilla-ts': projectName,
        '{{API_DEP}}': apiDep,
        '{{CLI_DEP}}': cliDep
    };

    copyRecursiveSync(templateDir, targetDir, replacements);

    // Vendor the Quantra C++ framework into src-cpp/quantra (fully standalone, no downloads)
    const frameworkSrc = path.join(__dirname, '..', 'framework');
    if (fs.existsSync(frameworkSrc)) {
        copyRecursiveSync(frameworkSrc, path.join(targetDir, 'src-cpp', 'quantra'));
    }

    console.log('\x1b[32m%s\x1b[0m', '\nProject created successfully!\n');
    console.log('To get started:');
    console.log(`  \x1b[36mcd ${projectName}\x1b[0m`);
    console.log('  \x1b[36mnpm install\x1b[0m');
    console.log('  \x1b[36mnpm run dev\x1b[0m\n');
    console.log('To build for production:');
    console.log('  \x1b[36mnpm run build\x1b[0m\n');
}

main().catch(err => {
    console.error('\x1b[31mError creating project:\x1b[0m', err.message);
    process.exit(1);
});
