#pragma once

#include <quantra/types.hpp>
#include <quantra/thread_pool.hpp>
#include <quantra/event.hpp>
#include <unordered_map>
#include <mutex>
#include <memory>

namespace quantra {

class IWebView;

// Built-in "quantra:*" commands receive the originating webview so the
// dispatcher can resolve which window issued the call.
using InternalCommandHandler = std::function<json(const json& args, std::shared_ptr<IWebView> webview)>;
using InternalAsyncCommandHandler = std::function<void(const json& args, std::shared_ptr<IWebView> webview,
                                                     InvokeResolveCallback resolve, InvokeRejectCallback reject)>;

class IPCDispatcher {
public:
    explicit IPCDispatcher(ThreadPool& thread_pool, EventBus& event_bus);

    void register_handler(const std::string& cmd, CommandHandler handler);
    void register_async_handler(const std::string& cmd, AsyncCommandHandler handler);

    // Built-in framework commands (quantra:*). Internal handlers run on the
    // thread that called handle_message (the UI thread) — user sync handlers
    // are offloaded to the thread pool instead.
    void register_internal_handler(const std::string& cmd, InternalCommandHandler handler);
    void register_internal_async_handler(const std::string& cmd, InternalAsyncCommandHandler handler);

    // Called when JS emits an event — used by App to relay the event back to
    // all webviews so JS listeners actually receive them.
    void set_event_relay(std::function<void(const std::string& event, const json& payload)> relay);

    // Process incoming message string from WebView
    void handle_message(const std::string& raw_message, std::shared_ptr<IWebView> webview);

    // Emit event to a specific webview
    void emit_to_webview(const std::string& event, const json& payload, std::shared_ptr<IWebView> webview);

    // Get client runtime JavaScript that is injected into each webview
    static std::string get_client_script();

private:
    ThreadPool& thread_pool_;
    EventBus& event_bus_;
    std::mutex handlers_mutex_;
    std::unordered_map<std::string, CommandHandler> sync_handlers_;
    std::unordered_map<std::string, AsyncCommandHandler> async_handlers_;
    std::unordered_map<std::string, InternalCommandHandler> internal_handlers_;
    std::unordered_map<std::string, InternalAsyncCommandHandler> internal_async_handlers_;
    std::function<void(const std::string&, const json&)> event_relay_;
};

} // namespace quantra
