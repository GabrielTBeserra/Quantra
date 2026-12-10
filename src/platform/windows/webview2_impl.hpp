#pragma once

#ifdef _WIN32

#include <cppwebrender/webview.hpp>
#include <windows.h>
#include <wrl.h>
#include <WebView2.h>
#include <string>
#include <functional>
#include <memory>

namespace cppwebrender {

class WebView2Impl : public IWebView, public std::enable_shared_from_this<WebView2Impl> {
public:
    explicit WebView2Impl(HWND hwnd);
    ~WebView2Impl() override;

    bool initialize(const WindowOptions& options, const std::string& preload_script);

    void navigate(const std::string& url) override;
    void eval_js(const std::string& script) override;
    void post_message(const std::string& json_str) override;
    void set_virtual_host_folder(const std::string& host_name, const std::string& folder_path) override;
    void set_message_handler(std::function<void(const std::string&)> handler) override;
    void* get_native_view() override;

    void resize(int width, int height);

private:
    HWND hwnd_;
    Microsoft::WRL::ComPtr<ICoreWebView2Controller> controller_;
    Microsoft::WRL::ComPtr<ICoreWebView2> webview_;
    Microsoft::WRL::ComPtr<ICoreWebView2_3> webview2_3_;
    std::function<void(const std::string&)> message_handler_;
    bool initialized_ = false;
    std::string pending_url_;
};

} // namespace cppwebrender

#endif // _WIN32
