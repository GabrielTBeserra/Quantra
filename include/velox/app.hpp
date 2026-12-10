#pragma once

#include <memory>
#include <vector>
#include <string>
#include <velox/types.hpp>
#include <velox/window.hpp>
#include <velox/ipc.hpp>
#include <velox/event.hpp>
#include <velox/thread_pool.hpp>

namespace velox {

class App {
public:
    App();
    ~App();

    std::shared_ptr<IWindow> create_window(const WindowOptions& options = {});
    std::shared_ptr<IWindow> create_window_from_config(const std::string& config_file = "velox.config.json");

    void handle(const std::string& cmd, CommandHandler handler);
    void handle_async(const std::string& cmd, AsyncCommandHandler handler);
    void emit(const std::string& event, const json& payload);

    int run();
    void quit(int exit_code = 0);

    IPCDispatcher& ipc() { return ipc_; }
    EventBus& events() { return event_bus_; }

private:
    ThreadPool thread_pool_;
    EventBus event_bus_;
    IPCDispatcher ipc_;
    std::vector<std::shared_ptr<IWindow>> windows_;
    bool running_ = false;
    int exit_code_ = 0;
};

} // namespace velox
