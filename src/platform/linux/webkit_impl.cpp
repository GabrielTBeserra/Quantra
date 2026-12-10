#ifdef __linux__

#include "webkit_impl.hpp"
#include <iostream>

namespace cppwebrender {

WebKitImpl::WebKitImpl(GtkWidget* window) : parent_window_(window) {}

WebKitImpl::~WebKitImpl() = default;

static void on_script_message(WebKitUserContentManager*, WebKitJavascriptResult* js_result, gpointer user_data) {
    auto* self = static_cast<WebKitImpl*>(user_data);
    if (!self) return;

#if WEBKIT_CHECK_VERSION(2, 22, 0)
    JSCValue* value = webkit_javascript_result_get_js_value(js_result);
    char* str_value = jsc_value_to_string(value);
    if (str_value) {
        // notify handler
        g_free(str_value);
    }
#endif
}

bool WebKitImpl::initialize(const WindowOptions& options, const std::string& preload_script) {
    WebKitUserContentManager* ucm = webkit_user_content_manager_new();

    if (!preload_script.empty()) {
        WebKitUserScript* script = webkit_user_script_new(
            preload_script.c_str(),
            WEBKIT_USER_CONTENT_INJECT_TOP_FRAME,
            WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START,
            nullptr, nullptr
        );
        webkit_user_content_manager_add_script(ucm, script);
        webkit_user_script_unref(script);
    }

    g_signal_connect(ucm, "script-message-received::cppwebrender", G_CALLBACK(on_script_message), this);
    webkit_user_content_manager_register_script_message_handler(ucm, "cppwebrender");

    webview_widget_ = webkit_web_view_new_with_user_content_manager(ucm);
    webview_ = WEBKIT_WEB_VIEW(webview_widget_);

    gtk_container_add(GTK_CONTAINER(parent_window_), webview_widget_);
    gtk_widget_show_all(parent_window_);

    return true;
}

void WebKitImpl::navigate(const std::string& url) {
    if (webview_) webkit_web_view_load_uri(webview_, url.c_str());
}

void WebKitImpl::eval_js(const std::string& script) {
    if (webview_) webkit_web_view_run_javascript(webview_, script.c_str(), nullptr, nullptr, nullptr);
}

void WebKitImpl::post_message(const std::string& json_str) {
    std::string js = "window.__cppwebrender__ && window.__cppwebrender__._onNativeMessage(" + json_str + ");";
    eval_js(js);
}

void WebKitImpl::set_virtual_host_folder(const std::string& host_name, const std::string& folder_path) {
    // Linux WebKit scheme handler setup
}

void WebKitImpl::set_message_handler(std::function<void(const std::string&)> handler) {
    message_handler_ = std::move(handler);
}

void* WebKitImpl::get_native_view() {
    return webview_;
}

} // namespace cppwebrender

#endif // __linux__
