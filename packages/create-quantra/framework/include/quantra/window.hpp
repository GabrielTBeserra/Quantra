#pragma once

#include <string>
#include <functional>
#include <memory>
#include <quantra/types.hpp>
#include <quantra/webview.hpp>

namespace quantra {

class IWindow {
public:
    virtual ~IWindow() = default;

    virtual void show() = 0;
    virtual void hide() = 0;
    virtual void close() = 0;
    virtual void set_title(const std::string& title) = 0;
    virtual void set_size(int width, int height) = 0;
    virtual void set_fullscreen(bool fullscreen) = 0;
    virtual bool is_closed() const = 0;
    virtual void* get_native_handle() = 0;
    virtual std::shared_ptr<IWebView> get_webview() = 0;

    // Extended controls — no-op on platforms without support.
    virtual void minimize() {}
    virtual void maximize() {}           // toggles maximize/restore
    virtual void focus() {}
    virtual void center() {}
    virtual bool is_maximized() { return false; }
    virtual bool is_minimized() { return false; }
    virtual json get_position() { return {{"x", 0}, {"y", 0}}; }
    virtual json get_size() { return {{"width", 0}, {"height", 0}}; }
    virtual void start_drag() {}         // begin native drag (frameless windows)
    virtual void set_zoom(double factor) { if (get_webview()) get_webview()->set_zoom_factor(factor); }

    // Called once when the native window is destroyed.
    virtual void set_on_closed(std::function<void()> /*callback*/) {}

    // Window lifecycle events -> callback(name, payload):
    //   "resize" {width,height} | "move" {x,y} | "focus" | "blur" | "closed"
    virtual void set_window_event_callback(std::function<void(const std::string&, const json&)> /*cb*/) {}

    // System tray (Windows).
    virtual void set_tray(const std::string& /*icon_path*/, const std::string& /*tooltip*/) {}
    virtual void remove_tray() {}
    virtual void notify(const std::string& /*title*/, const std::string& /*body*/) {}

    // Native menu bar: [{label, submenu:[{id,label}]}]; selection reported
    // through set_menu_event_callback with the item id.
    virtual void set_menu(const json& /*menu*/) {}
    virtual void set_menu_event_callback(std::function<void(const std::string&)> /*cb*/) {}
};

} // namespace quantra
