#include <quantra/app.hpp>
#include <cstdlib>
#include <fstream>
#include <iostream>

#if defined(_WIN32)
#include "platform/windows/win32_window.hpp"
#elif defined(__linux__)
#include "platform/linux/gtk_window.hpp"
#elif defined(__APPLE__)
#include "platform/macos/cocoa_window.h"
#include "platform/macos/app_loop.h"
#endif

namespace quantra {

App::App() : ipc_(thread_pool_, event_bus_) {}

App::~App() {
    quit(0);
}

std::shared_ptr<IWindow> App::create_window(const WindowOptions& options) {
    std::string preload_script = IPCDispatcher::get_client_script();
    std::shared_ptr<IWindow> window;

#if defined(_WIN32)
    window = std::make_shared<Win32Window>(options, preload_script);
#elif defined(__linux__)
    window = std::make_shared<GtkWindowImpl>(options, preload_script);
#elif defined(__APPLE__)
    window = std::make_shared<CocoaWindowImpl>(options, preload_script);
#else
    #error "Platform not supported yet by Quantra"
#endif

    if (window && window->get_webview()) {
        auto webview = window->get_webview();
        // Wire up IPC callback
        webview->set_message_handler([this, webview](const std::string& raw) {
            this->ipc_.handle_message(raw, webview);
        });
    }

    windows_.push_back(window);
    return window;
}

std::shared_ptr<IWindow> App::create_window_from_config(const std::string& config_file) {
    WindowOptions options;

    std::vector<std::string> candidates;
    if (const char* env_config = std::getenv("QUANTRA_CONFIG")) {
        candidates.push_back(env_config);
    }
    candidates.insert(candidates.end(), {
        config_file,
        "../" + config_file,
        "../../" + config_file,
        "quantra.config.json",
        "../quantra.config.json"
    });

#if defined(_WIN32)
    wchar_t exe_path[MAX_PATH];
    if (GetModuleFileNameW(nullptr, exe_path, MAX_PATH)) {
        std::filesystem::path dir = std::filesystem::path(exe_path).parent_path();
        candidates.push_back((dir / config_file).string());
        candidates.push_back((dir / ".." / config_file).string());
        candidates.push_back((dir / "quantra.config.json").string());
    }
#endif

    std::ifstream f;
    for (const auto& path : candidates) {
        if (std::filesystem::exists(path)) {
            f.open(path);
            if (f.is_open()) {
                std::cout << "[Quantra] Loaded configuration from: " << path << "\n";
                break;
            }
        }
    }

    if (f.is_open()) {
        try {
            json data = json::parse(f);
            if (data.contains("title")) options.title = data["title"].get<std::string>();
            if (data.contains("width")) options.width = data["width"].get<int>();
            if (data.contains("height")) options.height = data["height"].get<int>();
            if (data.contains("minWidth")) options.min_width = data["minWidth"].get<int>();
            if (data.contains("minHeight")) options.min_height = data["minHeight"].get<int>();
            if (data.contains("resizable")) options.resizable = data["resizable"].get<bool>();
            if (data.contains("frameless")) options.frameless = data["frameless"].get<bool>();
            if (data.contains("devTools")) options.dev_tools = data["devTools"].get<bool>();
            if (data.contains("url")) options.url = data["url"].get<std::string>();
            // Note: devUrl is used by the CLI during development; production loads distPath
            if (data.contains("distPath")) options.dist_path = data["distPath"].get<std::string>();
            if (data.contains("customSchemeHost")) options.custom_scheme_host = data["customSchemeHost"].get<std::string>();
        } catch (const std::exception& e) {
            std::cerr << "[Quantra] Warning parsing " << config_file << ": " << e.what() << "\n";
        }
    }

    return create_window(options);
}

void App::handle(const std::string& cmd, CommandHandler handler) {
    ipc_.register_handler(cmd, std::move(handler));
}

void App::handle_async(const std::string& cmd, AsyncCommandHandler handler) {
    ipc_.register_async_handler(cmd, std::move(handler));
}

void App::emit(const std::string& event, const json& payload) {
    event_bus_.emit(event, payload);
    for (auto& win : windows_) {
        if (win && !win->is_closed() && win->get_webview()) {
            ipc_.emit_to_webview(event, payload, win->get_webview());
        }
    }
}

int App::run() {
    running_ = true;

#if defined(_WIN32)
    MSG msg;
    while (running_ && GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return static_cast<int>(msg.wParam);
#elif defined(__linux__)
    // GTK main loop
    gtk_main();
    return exit_code_;
#elif defined(__APPLE__)
    macos_run_loop();
    return exit_code_;
#else
    return 0;
#endif
}

void App::quit(int exit_code) {
    exit_code_ = exit_code;
    running_ = false;

#if defined(_WIN32)
    PostQuitMessage(exit_code);
#elif defined(__linux__)
    gtk_main_quit();
#elif defined(__APPLE__)
    macos_terminate();
#endif
}

} // namespace quantra
