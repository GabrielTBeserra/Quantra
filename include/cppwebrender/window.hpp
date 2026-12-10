#pragma once

#include <string>
#include <memory>
#include <cppwebrender/types.hpp>
#include <cppwebrender/webview.hpp>

namespace cppwebrender {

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
};

} // namespace cppwebrender
