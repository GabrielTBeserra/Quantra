#include <velox/ipc.hpp>
#include <velox/webview.hpp>
#include <iostream>

namespace velox {

IPCDispatcher::IPCDispatcher(ThreadPool& thread_pool, EventBus& event_bus)
    : thread_pool_(thread_pool), event_bus_(event_bus) {}

void IPCDispatcher::register_handler(const std::string& cmd, CommandHandler handler) {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    sync_handlers_[cmd] = std::move(handler);
}

void IPCDispatcher::register_async_handler(const std::string& cmd, AsyncCommandHandler handler) {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    async_handlers_[cmd] = std::move(handler);
}

void IPCDispatcher::handle_message(const std::string& raw_message, std::shared_ptr<IWebView> webview) {
    if (!webview) return;

    json msg;
    try {
        msg = json::parse(raw_message);
    } catch (const std::exception& e) {
        std::cerr << "[CppWebRender IPC] JSON parse error: " << e.what() << "\n";
        return;
    }

    std::string type = msg.value("type", "");

    if (type == "event") {
        std::string event = msg.value("event", "");
        json payload = msg.value("payload", json::object());
        event_bus_.emit(event, payload);
        return;
    }

    if (type == "invoke") {
        std::string cmd = msg.value("cmd", "");
        uint64_t callback_id = msg.value("callbackId", 0ULL);
        json payload = msg.value("payload", json::object());

        CommandHandler sync_fn = nullptr;
        AsyncCommandHandler async_fn = nullptr;

        {
            std::lock_guard<std::mutex> lock(handlers_mutex_);
            auto sync_it = sync_handlers_.find(cmd);
            if (sync_it != sync_handlers_.end()) {
                sync_fn = sync_it->second;
            } else {
                auto async_it = async_handlers_.find(cmd);
                if (async_it != async_handlers_.end()) {
                    async_fn = async_it->second;
                }
            }
        }

        if (sync_fn) {
            try {
                json result = sync_fn(payload);
                json resp = {
                    {"type", "response"},
                    {"callbackId", callback_id},
                    {"status", "ok"},
                    {"payload", result}
                };
                webview->post_message(resp.dump());
            } catch (const std::exception& e) {
                json resp = {
                    {"type", "response"},
                    {"callbackId", callback_id},
                    {"status", "error"},
                    {"error", e.what()}
                };
                webview->post_message(resp.dump());
            }
        } else if (async_fn) {
            // Run on worker thread to keep UI loop non-blocking
            thread_pool_.enqueue([async_fn, payload, callback_id, webview]() {
                auto resolve = [callback_id, webview](const json& res) {
                    json resp = {
                        {"type", "response"},
                        {"callbackId", callback_id},
                        {"status", "ok"},
                        {"payload", res}
                    };
                    webview->post_message(resp.dump());
                };

                auto reject = [callback_id, webview](const std::string& err) {
                    json resp = {
                        {"type", "response"},
                        {"callbackId", callback_id},
                        {"status", "error"},
                        {"error", err}
                    };
                    webview->post_message(resp.dump());
                };

                try {
                    async_fn(payload, resolve, reject);
                } catch (const std::exception& e) {
                    reject(e.what());
                }
            });
        } else {
            json resp = {
                {"type", "response"},
                {"callbackId", callback_id},
                {"status", "error"},
                {"error", "Command not found: " + cmd}
            };
            webview->post_message(resp.dump());
        }
    }
}

void IPCDispatcher::emit_to_webview(const std::string& event, const json& payload, std::shared_ptr<IWebView> webview) {
    if (!webview) return;
    json msg = {
        {"type", "event"},
        {"event", event},
        {"payload", payload}
    };
    webview->post_message(msg.dump());
}

std::string IPCDispatcher::get_client_script() {
    return R"JS(
(function() {
    if (window.__cppwebrender__) return;

    let _nextId = 1;
    const _callbacks = new Map();
    const _listeners = new Map();

    function _postNative(data) {
        const jsonStr = JSON.stringify(data);
        if (window.chrome && window.chrome.webview && window.chrome.webview.postMessage) {
            window.chrome.webview.postMessage(jsonStr);
        } else if (window.webkit && window.webkit.messageHandlers && window.webkit.messageHandlers.cppwebrender) {
            window.webkit.messageHandlers.cppwebrender.postMessage(jsonStr);
        } else if (window.__cppwebrender_nativePostMessage) {
            window.__cppwebrender_nativePostMessage(jsonStr);
        } else {
            console.warn("[CppWebRender] Native bridge not found for message:", data);
        }
    }

    function _handleMessage(raw) {
        let data;
        try {
            data = typeof raw === 'string' ? JSON.parse(raw) : raw;
        } catch(e) {
            console.error("[CppWebRender] Failed to parse message from native:", e, raw);
            return;
        }

        if (data.type === 'response') {
            const cb = _callbacks.get(data.callbackId);
            if (cb) {
                _callbacks.delete(data.callbackId);
                if (data.status === 'ok') {
                    cb.resolve(data.payload);
                } else {
                    cb.reject(new Error(data.error || 'Unknown native error'));
                }
            }
        } else if (data.type === 'event') {
            const list = _listeners.get(data.event);
            if (list) {
                list.forEach(fn => {
                    try { fn(data.payload); } catch(err) { console.error(err); }
                });
            }
        }
    }

    // Windows WebView2 listener
    if (window.chrome && window.chrome.webview) {
        window.chrome.webview.addEventListener('message', function(evt) {
            _handleMessage(evt.data);
        });
    }

    window.__velox__ = {
        invoke: function(cmd, payload = {}) {
            return new Promise((resolve, reject) => {
                const callbackId = _nextId++;
                _callbacks.set(callbackId, { resolve, reject });
                _postNative({
                    type: 'invoke',
                    cmd: cmd,
                    callbackId: callbackId,
                    payload: payload
                });
            });
        },
        emit: function(event, payload = {}) {
            _postNative({
                type: 'event',
                event: event,
                payload: payload
            });
        },
        listen: function(event, callback) {
            if (!_listeners.has(event)) {
                _listeners.set(event, new Set());
            }
            _listeners.get(event).add(callback);
            return function unlisten() {
                const set = _listeners.get(event);
                if (set) {
                    set.delete(callback);
                    if (set.size === 0) _listeners.delete(event);
                }
            };
        },
        _onNativeMessage: _handleMessage
    };

    window.__cppwebrender__ = window.__velox__;

    // Global event dispatching ready signal
    window.dispatchEvent(new CustomEvent('velox:ready', { detail: window.__velox__ }));
    window.dispatchEvent(new CustomEvent('cppwebrender:ready', { detail: window.__velox__ }));
})();
)JS";
}

} // namespace velox
