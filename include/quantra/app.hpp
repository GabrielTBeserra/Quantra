#pragma once

#include <memory>
#include <vector>
#include <string>
#include <mutex>
#include <unordered_map>
#include <quantra/types.hpp>
#include <quantra/window.hpp>
#include <quantra/ipc.hpp>
#include <quantra/event.hpp>
#include <quantra/thread_pool.hpp>

namespace quantra {

class App {
public:
    App();
    ~App();

    std::shared_ptr<IWindow> create_window(const WindowOptions& options = {});

    // dev_url overrides dist/url when non-empty (used by `quantra dev`).
    std::shared_ptr<IWindow> create_window_from_config(const std::string& config_file = "quantra.config.json",
                                                       const std::string& dev_url = "");

    void handle(const std::string& cmd, CommandHandler handler);
    void handle_async(const std::string& cmd, AsyncCommandHandler handler);
    void emit(const std::string& event, const json& payload);

    int run();
    void quit(int exit_code = 0);

    IPCDispatcher& ipc() { return ipc_; }
    EventBus& events() { return event_bus_; }

    std::shared_ptr<IWindow> find_window(IWebView* webview);
    std::shared_ptr<IWindow> find_window_by_id(uint64_t id);
    WindowOptions options_for(IWebView* webview);
    const WindowOptions& last_window_options() const { return last_options_; }

private:
    void on_window_closed(std::shared_ptr<IWindow> window);
    void wire_window(std::shared_ptr<IWindow> window, uint64_t id);
    WindowOptions parse_config_file(const std::string& config_file);
    void validate_options(WindowOptions& options);

    ThreadPool thread_pool_;
    EventBus event_bus_;
    IPCDispatcher ipc_;
    std::mutex windows_mutex_;
    std::vector<std::pair<uint64_t, std::shared_ptr<IWindow>>> windows_;
    std::unordered_map<uint64_t, WindowOptions> window_options_;
    // Closed windows are kept here until shutdown — destroying a window
    // inside its own WndProc is unsafe.
    std::vector<std::shared_ptr<IWindow>> retired_windows_;
    WindowOptions last_options_;
    uint64_t next_window_id_ = 0;
    bool running_ = false;
    int exit_code_ = 0;
};

} // namespace quantra
