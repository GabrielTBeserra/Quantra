#pragma once

#ifdef _WIN32

#include <cppwebrender/window.hpp>
#include "webview2_impl.hpp"
#include <windows.h>
#include <string>
#include <memory>

namespace cppwebrender {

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

    HWND get_hwnd() const { return hwnd_; }

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void register_class();

    HWND hwnd_ = nullptr;
    std::shared_ptr<WebView2Impl> webview_;
    WindowOptions options_;
    bool is_closed_ = false;
    bool is_fullscreen_ = false;
    RECT saved_window_rect_{};
    DWORD saved_style_ = 0;
};

} // namespace cppwebrender

#endif // _WIN32
