# CppWebRender 🚀

Um framework desktop multiplataforma no modelo conceitual do **Tauri**, substituindo o backend Rust por **C++20 moderno** e de altíssima performance, com suporte nativo ao **Vite** e consumo mínimo de memória.

---

## ⚡ Comparativo: Electron vs Tauri vs CppWebRender

| Característica | Electron | Tauri | **CppWebRender** |
| :--- | :--- | :--- | :--- |
| **Linguagem Backend** | Node.js (JavaScript) | Rust | **C++20 Nativo** |
| **Engine de Renderização** | Chromium Embutido | System WebView | **System WebView** (WebView2 / WebKit) |
| **Tamanho do Executável** | ~120 MB - 180 MB | ~5 MB - 15 MB | **~300 KB - 2 MB** |
| **Consumo de Memória (Idle)**| ~150 MB - 300 MB | ~30 MB - 50 MB | **~20 MB - 35 MB** |
| **Frontend Framework** | Qualquer um | Qualquer um (Vite) | **Qualquer um (Vite, React, Vue, TS, etc.)** |
| **Hot Module Replacement (HMR)**| Configuração complexa | Sim (`tauri dev`) | **Nativo (`cppwebrender dev`)** |

---

## 📦 Início Rápido (Criando um Novo Projeto)

Assim como no Tauri (`npm create tauri-app`), você cria um projeto pronto para uso com um único comando:

```bash
# Usando o inicializador interativo
npx create-cppwebrender meu-app

# Ou através do npm create
npm create cppwebrender meu-app
```

Em seguida:

```bash
cd meu-app
npm install
```

---

## 🛠️ Modo Desenvolvimento com Vite HMR (`dev`)

Durante o desenvolvimento, execute:

```bash
npm run dev
```

O comando irá:
1. Iniciar o servidor de desenvolvimento do **Vite** em `http://localhost:5173`.
2. Compilar o backend em C++20 via CMake automaticamente.
3. Abrir a janela desktop nativa conectada ao servidor do Vite.
4. Qualquer alteração em arquivos HTML, CSS, TypeScript ou React será aplicada **instantaneamente** na janela via **Hot Module Replacement (HMR)**!

---

## 🚢 Compilação para Produção (`build`)

Para gerar o executável final autônomo e otimizado:

```bash
npm run build
```

O comando irá:
1. Executar o `vite build` gerando a pasta otimizada `dist/`.
2. Compilar o binário em C++20 com flags de otimização (`Release`).
3. Empacotar os assets estáticos junto ao executável.
4. Gerar uma aplicação standalone ultra-leve de menos de 1 MB em `build/Release/`.

---

## 💻 Código: Frontend e Backend

### 1. No Frontend (TypeScript/JavaScript com `@cppwebrender/api`)

Instale ou importe o SDK em qualquer componente:

```typescript
import { invoke, listen, emit } from '@cppwebrender/api';

// Chamada RPC síncrona
const data = await invoke<{ greeting: string }>('greet', { name: 'Gabriel' });
console.log(data.greeting);

// Tarefa assíncrona pesada executada em C++ (não trava a UI)
const primes = await invoke<{ count: number }>('compute_primes', { limit: 100000 });
console.log(`Primos encontrados: ${primes.count}`);

// Escutando eventos emitidos pelo backend C++
const unlisten = listen<{ message: string }>('system_event', (payload) => {
    console.log('Mensagem do C++:', payload.message);
});

// Emitindo eventos para o C++
emit('user_action', { action: 'click_button' });
```

### 2. No Backend (C++20 - `src-cpp/main.cpp`)

```cpp
#include <cppwebrender/app.hpp>
#include <chrono>

int main(int argc, char* argv[]) {
    cppwebrender::App app;

    // 1. Comando Síncrono
    app.handle("greet", [](const cppwebrender::json& args) -> cppwebrender::json {
        std::string name = args.value("name", "Mundo");
        return {
            {"greeting", "Olá " + name + "! Saudações do C++20."}
        };
    });

    // 2. Comando Assíncrono (executado em Thread Pool dedicada)
    app.handle_async("compute_primes", [](const cppwebrender::json& args, auto resolve, auto reject) {
        int limit = args.value("limit", 10000);
        if (limit <= 0) {
            reject("Limite inválido");
            return;
        }

        // Processamento em background sem travar o loop de renderização
        int count = calculate_primes(limit);

        resolve({ {"count", count} });
    });

    // 3. Disparo de Eventos para o Frontend
    app.handle("send_alert", [&app](const cppwebrender::json& args) -> cppwebrender::json {
        app.emit("system_event", {
            {"message", "Alerta do C++!"}
        });
        return { {"success", true} };
    });

    // Cria a janela a partir do arquivo de configuração (cppwebrender.config.json)
    auto window = app.create_window_from_config("cppwebrender.config.json");

    // Conecta ao Vite se uma URL for passada via CLI
    if (argc > 1 && std::string(argv[1]).rfind("http", 0) == 0) {
        window->get_webview()->navigate(argv[1]);
    }

    return app.run();
}
```

---

## ⚙️ Arquivo de Configuração (`cppwebrender.config.json`)

```json
{
  "name": "meu-app",
  "title": "Meu App Desktop",
  "width": 1024,
  "height": 720,
  "minWidth": 400,
  "minHeight": 300,
  "resizable": true,
  "frameless": false,
  "devTools": true,
  "devUrl": "http://localhost:5173",
  "distPath": "dist",
  "customSchemeHost": "app.localhost"
}
```

---

## 🏛️ Estrutura do Projeto

```
meu-app/
├── cppwebrender.config.json   # Configurações de janela, URLs e título
├── package.json               # Scripts (dev, build) e dependências frontend
├── vite.config.ts             # Configuração do Vite com HMR
├── index.html                 # Ponto de entrada HTML
├── src/                       # Frontend (React / Vue / Svelte / TypeScript)
│   ├── main.ts
│   └── style.css
└── src-cpp/                   # Backend nativo C++20
    ├── CMakeLists.txt         # Configuração de build CMake
    └── main.cpp               # Registro de comandos e lógica de backend
```

---

## 🌐 Suporte de Plataformas

- **Windows 10 / 11**: Microsoft Edge WebView2 nativo (`ICoreWebView2`) + Win32.
- **Linux**: WebKitGTK (`WebKitWebView`) + GTK3/4.
- **macOS**: Apple WebKit (`WKWebView`) + Cocoa.

---

## 📜 Licença

MIT License
