#pragma once

#include <cppwebrender/types.hpp>
#include <cppwebrender/thread_pool.hpp>
#include <cppwebrender/event.hpp>
#include <unordered_map>
#include <mutex>
#include <memory>

namespace cppwebrender {

class IWebView;

class IPCDispatcher {
public:
    explicit IPCDispatcher(ThreadPool& thread_pool, EventBus& event_bus);

    void register_handler(const std::string& cmd, CommandHandler handler);
    void register_async_handler(const std::string& cmd, AsyncCommandHandler handler);

    // Process incoming message string from WebView
    void handle_message(const std::string& raw_message, std::shared_ptr<IWebView> webview);

    // Emit event to a specific webview or all webviews
    void emit_to_webview(const std::string& event, const json& payload, std::shared_ptr<IWebView> webview);

    // Get client runtime JavaScript that is injected into each webview
    static std::string get_client_script();

private:
    ThreadPool& thread_pool_;
    EventBus& event_bus_;
    std::mutex handlers_mutex_;
    std::unordered_map<std::string, CommandHandler> sync_handlers_;
    std::unordered_map<std::string, AsyncCommandHandler> async_handlers_;
};

} // namespace cppwebrender
