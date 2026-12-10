#pragma once

#ifdef __APPLE__

#include <cppwebrender/webview.hpp>
#include <string>
#include <functional>

namespace cppwebrender {

class WKWebViewImpl : public IWebView {
public:
    explicit WKWebViewImpl(void* ns_window);
    ~WKWebViewImpl() override;

    bool initialize(const WindowOptions& options, const std::string& preload_script);

    void navigate(const std::string& url) override;
    void eval_js(const std::string& script) override;
    void post_message(const std::string& json_str) override;
    void set_virtual_host_folder(const std::string& host_name, const std::string& folder_path) override;
    void set_message_handler(std::function<void(const std::string&)> handler) override;
    void* get_native_view() override;

private:
    void* ns_window_ = nullptr;
    void* wk_webview_ = nullptr;
    std::function<void(const std::string&)> message_handler_;
};

} // namespace cppwebrender

#endif // __APPLE__
