#pragma once

#ifdef __linux__

#include <quantra/window.hpp>
#include "webkit_impl.hpp"
#include <gtk/gtk.h>

namespace quantra {

class GtkWindowImpl : public IWindow {
public:
    explicit GtkWindowImpl(const WindowOptions& options, const std::string& preload_script);
    ~GtkWindowImpl() override;

    void show() override;
    void hide() override;
    void close() override;
    void set_title(const std::string& title) override;
    void set_size(int width, int height) override;
    void set_fullscreen(bool fullscreen) override;
    bool is_closed() const override;
    void* get_native_handle() override;
    std::shared_ptr<IWebView> get_webview() override;

    void minimize() override;
    void maximize() override;
    void focus() override;
    void center() override;
    bool is_maximized() override;
    bool is_minimized() override;
    json get_position() override;
    json get_size() override;
    void start_drag() override;
    void set_on_closed(std::function<void()> callback) override { on_closed_ = std::move(callback); }
    void set_window_event_callback(std::function<void(const std::string&, const json&)> cb) override {
        window_event_cb_ = std::move(cb);
    }

    // helpers for the C callbacks
    void mark_closed() { is_closed_ = true; }
    void mark_maximized(bool v) { is_maximized_ = v; }
    void mark_minimized(bool v) { is_minimized_ = v; }
    void emit_window_event(const std::string& name, const json& payload = json::object()) {
        if (name == "maximize") is_maximized_ = true;
        else if (name == "unmaximize") is_maximized_ = false;
        else if (name == "minimize") is_minimized_ = true;
        else if (name == "restore") is_minimized_ = false;
        if (window_event_cb_) window_event_cb_(name, payload);
    }
    void invoke_on_closed() { if (on_closed_) on_closed_(); }

private:
    GtkWidget* window_ = nullptr;
    std::shared_ptr<WebKitImpl> webview_;
    WindowOptions options_;
    bool is_closed_ = false;
    bool is_maximized_ = false;
    bool is_minimized_ = false;
    std::function<void()> on_closed_;
    std::function<void(const std::string&, const json&)> window_event_cb_;
};

} // namespace quantra

#endif // __linux__
