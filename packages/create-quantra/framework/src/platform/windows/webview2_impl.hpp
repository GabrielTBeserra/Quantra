#pragma once

#ifdef _WIN32

#include <quantra/webview.hpp>
#include <windows.h>
#include <wrl.h>
#include <WebView2.h>
#include <string>
#include <functional>
#include <memory>
#include <deque>
#include <mutex>
#include <vector>

namespace quantra {

// Posted to the owning HWND to drain the post queue on the UI thread.
// WebView2 must only be touched on the thread that created the controller.
constexpr UINT WM_QUANTRA_POST_WEBVIEW = WM_APP + 0x51;

class WebView2Impl : public IWebView, public std::enable_shared_from_this<WebView2Impl> {
public:
    explicit WebView2Impl(HWND hwnd);
    ~WebView2Impl() override;

    bool initialize(const WindowOptions& options, const std::string& preload_script);

    void navigate(const std::string& url) override;
    void eval_js(const std::string& script,
                 std::function<void(const std::string& result_json)> on_result = nullptr) override;
    void post_message(const std::string& json_str) override;
    void set_virtual_host_folder(const std::string& host_name, const std::string& folder_path) override;
    void set_message_handler(std::function<void(const std::string&)> handler) override;
    void* get_native_view() override;
    void set_zoom_factor(double factor) override;
    double get_zoom_factor() override;

    void resize(int width, int height);

    // Called on the UI thread (from WndProc) to flush queued posts.
    void drain_post_queue();

private:
    void compute_allowed_origins(const WindowOptions& options);
    bool is_origin_allowed(const std::wstring& source) const;
    void register_event_handlers();
    std::wstring user_data_folder(const WindowOptions& options) const;

    HWND hwnd_;
    Microsoft::WRL::ComPtr<ICoreWebView2Controller> controller_;
    Microsoft::WRL::ComPtr<ICoreWebView2> webview_;
    Microsoft::WRL::ComPtr<ICoreWebView2_3> webview2_3_;
    std::function<void(const std::string&)> message_handler_;
    bool initialized_ = false;

    // Thread-safe post queue — posts from worker threads are marshaled to the UI thread
    std::mutex post_mutex_;
    std::deque<std::wstring> post_queue_;
    static constexpr size_t kMaxQueuedPosts = 256;
    bool warned_backpressure_ = false;

    std::vector<std::wstring> allowed_origins_;
};

} // namespace quantra

#endif // _WIN32
