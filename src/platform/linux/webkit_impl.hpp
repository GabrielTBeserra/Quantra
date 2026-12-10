#pragma once

#ifdef __linux__

#include <cppwebrender/webview.hpp>
#include <gtk/gtk.h>
#include <webkit2/webkit2.h>
#include <string>
#include <functional>

namespace cppwebrender {

class WebKitImpl : public IWebView {
public:
    explicit WebKitImpl(GtkWidget* window);
    ~WebKitImpl() override;

    bool initialize(const WindowOptions& options, const std::string& preload_script);

    void navigate(const std::string& url) override;
    void eval_js(const std::string& script) override;
    void post_message(const std::string& json_str) override;
    void set_virtual_host_folder(const std::string& host_name, const std::string& folder_path) override;
    void set_message_handler(std::function<void(const std::string&)> handler) override;
    void* get_native_view() override;

    GtkWidget* get_widget() const { return webview_widget_; }

private:
    GtkWidget* parent_window_ = nullptr;
    GtkWidget* webview_widget_ = nullptr;
    WebKitWebView* webview_ = nullptr;
    std::function<void(const std::string&)> message_handler_;
};

} // namespace cppwebrender

#endif // __linux__
