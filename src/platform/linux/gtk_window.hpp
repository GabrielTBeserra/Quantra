#pragma once

#ifdef __linux__

#include <cppwebrender/window.hpp>
#include "webkit_impl.hpp"
#include <gtk/gtk.h>

namespace cppwebrender {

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

private:
    GtkWidget* window_ = nullptr;
    std::shared_ptr<WebKitImpl> webview_;
    bool is_closed_ = false;
};

} // namespace cppwebrender

#endif // __linux__
