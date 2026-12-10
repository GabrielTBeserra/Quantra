#include <cppwebrender/app.hpp>
#include <iostream>
#include <chrono>
#include <thread>
#include <filesystem>

int main(int argc, char* argv[]) {
    cppwebrender::App app;

    // 1. Synchronous command
    app.handle("greet", [](const cppwebrender::json& args) -> cppwebrender::json {
        std::string name = args.value("name", "Mundo");
        auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        return {
            {"greeting", "Olá " + name + "! Saudações do C++20 nativo."},
            {"timestamp", now}
        };
    });

    // 2. Asynchronous command (runs in worker thread pool)
    app.handle_async("calculate_fibonacci", [](const cppwebrender::json& args, auto resolve, auto reject) {
        int n = args.value("n", 10);
        if (n < 0 || n > 45) {
            reject("O parâmetro 'n' deve estar entre 0 e 45.");
            return;
        }

        // Simulate background work
        std::this_thread::sleep_for(std::chrono::milliseconds(150));

        uint64_t a = 0, b = 1;
        if (n == 0) b = 0;
        for (int i = 2; i <= n; ++i) {
            uint64_t c = a + b;
            a = b;
            b = c;
        }

        resolve({
            {"n", n},
            {"result", b}
        });
    });

    // 3. Command that triggers an Event from C++ to Frontend
    app.handle("trigger_notification", [&app](const cppwebrender::json& args) -> cppwebrender::json {
        std::string note = args.value("message", "Ação concluída com sucesso!");
        app.emit("app_event", {
            {"message", note},
            {"source", "C++ EventBus"}
        });
        return { {"emitted", true} };
    });

    // Configure window
    cppwebrender::WindowOptions options;
    options.title = "CppWebRender - Demonstração Desktop";
    options.width = 1000;
    options.height = 700;

    // Find ui folder either next to executable or in source dir
    std::filesystem::path exe_dir = std::filesystem::current_path();
    if (std::filesystem::exists("ui/index.html")) {
        options.dist_path = "ui";
    } else if (std::filesystem::exists("../ui/index.html")) {
        options.dist_path = "../ui";
    } else {
        options.dist_path = "ui";
    }

    // Support dev URL if passed via command line
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg.rfind("http://", 0) == 0 || arg.rfind("https://", 0) == 0) {
            options.dev_url = arg;
            break;
        }
    }

    auto window = app.create_window(options);

    std::cout << "[CppWebRender] Janela iniciada. Feche a janela para finalizar.\n";
    return app.run();
}
