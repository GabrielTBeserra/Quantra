#pragma once

#ifdef __APPLE__

#include <cppwebrender/window.hpp>
#include "wkwebview_impl.h"

namespace cppwebrender {

class CocoaWindowImpl : public IWindow {
public:
    explicit CocoaWindowImpl(const WindowOptions& options, const std::string& preload_script);
    ~CocoaWindowImpl() override;

    void show() override;
    void hide() override;
    void close() override;
    void set_title(const std::string& title) override;
    void set_size(int width, int height) override;
    void set_fullscreen(bool fullscreen) override;
    bool is_closed() const override;
    void* get_native_handle() override;
    std::shared_ptr<IWebView> get_webview() override;

private:
    void* ns_window_ = nullptr;
    std::shared_ptr<WKWebViewImpl> webview_;
    bool is_closed_ = false;
};

} // namespace cppwebrender

#endif // __APPLE__
