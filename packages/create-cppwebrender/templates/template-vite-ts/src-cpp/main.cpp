#include <cppwebrender/app.hpp>
#include <iostream>
#include <chrono>
#include <vector>
#include <cmath>

int main(int argc, char* argv[]) {
    cppwebrender::App app;

    // 1. Synchronous command
    app.handle("greet", [](const cppwebrender::json& args) -> cppwebrender::json {
        std::string name = args.value("name", "Desenvolvedor");
        auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        return {
            {"greeting", "Olá " + name + "! Respondendo direto do C++20 nativo."},
            {"timestamp", now}
        };
    });

    // 2. Asynchronous command (runs in worker thread pool)
    app.handle_async("compute_primes", [](const cppwebrender::json& args, auto resolve, auto reject) {
        int limit = args.value("limit", 50000);
        if (limit < 2 || limit > 5000000) {
            reject("Limite deve estar entre 2 e 5.000.000");
            return;
        }

        // Sieve of Eratosthenes
        std::vector<bool> is_prime(limit + 1, true);
        is_prime[0] = is_prime[1] = false;
        int count = 0;
        int max_prime = 2;

        for (int p = 2; p * p <= limit; p++) {
            if (is_prime[p]) {
                for (int i = p * p; i <= limit; i += p) {
                    is_prime[i] = false;
                }
            }
        }

        for (int p = 2; p <= limit; p++) {
            if (is_prime[p]) {
                count++;
                max_prime = p;
            }
        }

        resolve({
            {"limit", limit},
            {"count", count},
            {"maxPrime", max_prime}
        });
    });

    // 3. Event broadcaster
    app.handle("broadcast_event", [&app](const cppwebrender::json& args) -> cppwebrender::json {
        std::string msg = args.value("message", "Notificação de sistema");
        auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();

        app.emit("system_event", {
            {"message", msg},
            {"timestamp", now}
        });

        return { {"success", true} };
    });

    // Create window using config
    auto window = app.create_window_from_config("cppwebrender.config.json");

    // Override with dev URL if passed via CLI argument
    if (argc > 1) {
        std::string arg1 = argv[1];
        if (arg1.rfind("http://", 0) == 0 || arg1.rfind("https://", 0) == 0) {
            if (window && window->get_webview()) {
                window->get_webview()->navigate(arg1);
            }
        }
    }

    std::cout << "[CppWebRender] Aplicação iniciada.\n";
    return app.run();
}
