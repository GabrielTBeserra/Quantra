#pragma once

#ifdef _WIN32

#include <quantra/window.hpp>
#include "webview2_impl.hpp"
#include <windows.h>
#include <shellapi.h>
#include <string>
#include <memory>
#include <unordered_map>

namespace quantra {

// Tray icon callback message (WM_APP + 0x52)
constexpr UINT WM_QUANTRA_TRAY = WM_APP + 0x52;

class Win32Window : public IWindow, public std::enable_shared_from_this<Win32Window> {
public:
    explicit Win32Window(const WindowOptions& options, const std::string& preload_script);
    ~Win32Window() override;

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

    void set_on_closed(std::function<void()> callback) override;
    void set_window_event_callback(std::function<void(const std::string&, const json&)> cb) override;
    void set_tray(const std::string& icon_path, const std::string& tooltip) override;
    void remove_tray() override;
    void notify(const std::string& title, const std::string& body) override;
    void set_menu(const json& menu) override;
    void set_menu_event_callback(std::function<void(const std::string&)> cb) override;

    HWND get_hwnd() const { return hwnd_; }

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void register_class();
    void emit_window_event(const std::string& name, const json& payload = json::object());
    HMENU build_menu(const json& items);
    void apply_icon();

    HWND hwnd_ = nullptr;
    std::shared_ptr<WebView2Impl> webview_;
    WindowOptions options_;
    bool is_closed_ = false;
    bool is_fullscreen_ = false;
    RECT saved_window_rect_{};
    DWORD saved_style_ = 0;

    std::function<void()> on_closed_;
    std::function<void(const std::string&, const json&)> window_event_cb_;
    std::function<void(const std::string&)> menu_event_cb_;

    bool tray_added_ = false;
    NOTIFYICONDATAW tray_icon_{};
    std::unordered_map<UINT, std::string> menu_ids_;
    UINT next_menu_id_ = 0x7000;
    HICON app_icon_ = nullptr;
};

} // namespace quantra

#endif // _WIN32
