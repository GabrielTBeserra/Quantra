#ifdef _WIN32

#include "webview2_impl.hpp"
#include <quantra/logger.hpp>
#include <quantra/platform_services.hpp>
#include <iostream>
#include <filesystem>

using namespace Microsoft::WRL;

namespace quantra {

static std::wstring to_wide(const std::string& str) {
    if (str.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    std::wstring result(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &result[0], size);
    if (!result.empty() && result.back() == L'\0') {
        result.pop_back();
    }
    return result;
}

static std::string to_utf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string result(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &result[0], size, nullptr, nullptr);
    if (!result.empty() && result.back() == L'\0') {
        result.pop_back();
    }
    return result;
}

// Extract "scheme://host[:port]" origin prefix from a URL
static std::string url_origin(const std::string& url) {
    auto scheme_end = url.find("://");
    if (scheme_end == std::string::npos) return "";
    auto host_start = scheme_end + 3;
    auto path_start = url.find('/', host_start);
    return url.substr(0, path_start == std::string::npos ? url.size() : path_start);
}

WebView2Impl::WebView2Impl(HWND hwnd) : hwnd_(hwnd) {}

WebView2Impl::~WebView2Impl() {
    if (controller_) {
        controller_->Close();
    }
}

std::wstring WebView2Impl::user_data_folder(const WindowOptions& options) const {
    wchar_t local_app_data[MAX_PATH];
    GetEnvironmentVariableW(L"LOCALAPPDATA", local_app_data, MAX_PATH);
    return std::wstring(local_app_data) + L"\\Quantra\\" + to_wide(options.app_name);
}

void WebView2Impl::compute_allowed_origins(const WindowOptions& options) {
    allowed_origins_.clear();
    // Custom scheme host (production dist serving)
    allowed_origins_.push_back(to_wide("https://" + options.custom_scheme_host));
    // Dev server origin (e.g. http://localhost:5173)
    if (!options.dev_url.empty()) {
        std::string o = url_origin(options.dev_url);
        if (!o.empty()) allowed_origins_.push_back(to_wide(o));
    }
    // Directly configured URL origin
    if (!options.url.empty()) {
        std::string o = url_origin(options.url);
        if (!o.empty()) allowed_origins_.push_back(to_wide(o));
    }
    // User-declared extra origins
    for (const auto& o : options.allowed_origins) {
        allowed_origins_.push_back(to_wide(o));
    }
}

bool WebView2Impl::is_origin_allowed(const std::wstring& source) const {
    for (const auto& origin : allowed_origins_) {
        if (source.rfind(origin, 0) == 0) return true;
    }
    return false;
}

bool WebView2Impl::initialize(const WindowOptions& options, const std::string& preload_script) {
    // Detect missing WebView2 Runtime early with a clear message
    LPWSTR browser_version = nullptr;
    if (FAILED(GetAvailableCoreWebView2BrowserVersionString(nullptr, &browser_version)) || !browser_version) {
        std::cerr << "[Quantra] WebView2 Runtime is not installed.\n"
                     "Download it from: https://developer.microsoft.com/microsoft-edge/webview2\n";
        MessageBoxW(hwnd_,
            L"Microsoft Edge WebView2 Runtime is required but not installed.\n"
            L"Download it from:\nhttps://developer.microsoft.com/microsoft-edge/webview2",
            L"Quantra", MB_ICONERROR | MB_OK);
        return false;
    }
    CoTaskMemFree(browser_version);

    compute_allowed_origins(options);
    std::wstring udf = user_data_folder(options);
    bool failed = false;

    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr,
        udf.c_str(),
        nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [this, options, preload_script, &failed](HRESULT result, ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(result) || !env) {
                    std::cerr << "[Quantra] Failed to create WebView2 Environment: 0x" << std::hex << result << "\n";
                    failed = true;
                    return result;
                }

                env->CreateCoreWebView2Controller(
                    hwnd_,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [this, options, preload_script, &failed](HRESULT res, ICoreWebView2Controller* controller) -> HRESULT {
                            if (FAILED(res) || !controller) {
                                std::cerr << "[Quantra] Failed to create WebView2 Controller: 0x" << std::hex << res << "\n";
                                failed = true;
                                return res;
                            }

                            controller_ = controller;
                            controller_->get_CoreWebView2(&webview_);

                            if (!webview_) {
                                failed = true;
                                return E_FAIL;
                            }

                            // Query ICoreWebView2_3 for SetVirtualHostNameToFolderMapping
                            webview_.As(&webview2_3_);

                            // Configure Controller bounds
                            RECT bounds;
                            GetClientRect(hwnd_, &bounds);
                            controller_->put_Bounds(bounds);
                            controller_->put_IsVisible(TRUE);

                            // Configure Settings
                            ComPtr<ICoreWebView2Settings> settings;
                            if (SUCCEEDED(webview_->get_Settings(&settings)) && settings) {
                                settings->put_AreDevToolsEnabled(options.dev_tools ? TRUE : FALSE);
                                settings->put_IsWebMessageEnabled(TRUE);
                                settings->put_IsStatusBarEnabled(FALSE);
                            }

                            if (options.zoom_factor != 1.0) {
                                controller_->put_ZoomFactor(options.zoom_factor);
                            }

                            // Inject Preload IPC Bridge Script.
                            // Note: injected into all frames (this SDK lacks the
                            // top-frame-only Ex API), but IPC messages are gated
                            // by the origin allowlist above — a cross-origin
                            // iframe cannot reach native code.
                            if (!preload_script.empty()) {
                                std::wstring w_preload = to_wide(preload_script);
                                webview_->AddScriptToExecuteOnDocumentCreated(
                                    w_preload.c_str(), nullptr);
                            }

                            // Register WebMessageReceived with origin check
                            EventRegistrationToken token;
                            webview_->add_WebMessageReceived(
                                Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                    [this](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                                        LPWSTR source = nullptr;
                                        if (SUCCEEDED(args->get_Source(&source)) && source) {
                                            if (!is_origin_allowed(source)) {
                                                log().warn("Blocked IPC message from disallowed origin: " + to_utf8(source));
                                                CoTaskMemFree(source);
                                                return S_OK;
                                            }
                                            CoTaskMemFree(source);
                                        }
                                        LPWSTR raw_msg = nullptr;
                                        if (SUCCEEDED(args->TryGetWebMessageAsString(&raw_msg)) && raw_msg) {
                                            std::string utf8_msg = to_utf8(raw_msg);
                                            CoTaskMemFree(raw_msg);
                                            if (message_handler_) {
                                                message_handler_(utf8_msg);
                                            }
                                        }
                                        return S_OK;
                                    }
                                ).Get(),
                                &token
                            );

                            register_event_handlers();

                            // Setup dist folder mapping if provided
                            if (!options.dist_path.empty()) {
                                std::filesystem::path p;
                                if (std::filesystem::exists(options.dist_path)) {
                                    p = std::filesystem::absolute(options.dist_path);
                                } else if (std::filesystem::exists("../" + options.dist_path)) {
                                    p = std::filesystem::absolute("../" + options.dist_path);
                                } else {
                                    wchar_t exe_path[MAX_PATH];
                                    if (GetModuleFileNameW(nullptr, exe_path, MAX_PATH)) {
                                        auto exe_dir = std::filesystem::path(exe_path).parent_path();
                                        if (std::filesystem::exists(exe_dir / options.dist_path)) {
                                            p = exe_dir / options.dist_path;
                                        }
                                    }
                                }
                                if (!p.empty()) {
                                    set_virtual_host_folder(options.custom_scheme_host, p.string());
                                } else {
                                    log().warn("distPath configured but folder not found: " + options.dist_path);
                                }
                            }

                            initialized_ = true;
                            return S_OK;
                        }
                    ).Get()
                );
                return S_OK;
            }
        ).Get()
    );

    if (FAILED(hr)) {
        std::cerr << "[Quantra] CreateCoreWebView2EnvironmentWithOptions call failed: 0x" << std::hex << hr << "\n";
        return false;
    }

    // Modal message loop until WebView2 initialization is done
    MSG msg;
    while (!initialized_ && !failed) {
        if (GetMessage(&msg, nullptr, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        } else {
            break;
        }
    }

    return initialized_;
}

void WebView2Impl::register_event_handlers() {
    if (!webview_) return;
    EventRegistrationToken token;

    // target=_blank / window.open -> open in the user's default browser instead
    webview_->add_NewWindowRequested(
        Callback<ICoreWebView2NewWindowRequestedEventHandler>(
            [](ICoreWebView2*, ICoreWebView2NewWindowRequestedEventArgs* args) -> HRESULT {
                LPWSTR uri = nullptr;
                if (SUCCEEDED(args->get_Uri(&uri)) && uri) {
                    std::string err;
                    platform::shell_open(to_utf8(uri), err);
                    CoTaskMemFree(uri);
                }
                args->put_Handled(TRUE);
                return S_OK;
            }
        ).Get(), &token);

    // Deny permissions (camera, geo, downloads) by default — apps must opt in later
    webview_->add_PermissionRequested(
        Callback<ICoreWebView2PermissionRequestedEventHandler>(
            [](ICoreWebView2*, ICoreWebView2PermissionRequestedEventArgs* args) -> HRESULT {
                COREWEBVIEW2_PERMISSION_KIND kind;
                args->get_PermissionKind(&kind);
                log().info("WebView2 permission denied: kind " + std::to_string(static_cast<int>(kind)));
                args->put_State(COREWEBVIEW2_PERMISSION_STATE_DENY);
                return S_OK;
            }
        ).Get(), &token);

    // WebView2 process crashes — log clearly instead of a silent blank window
    webview_->add_ProcessFailed(
        Callback<ICoreWebView2ProcessFailedEventHandler>(
            [this](ICoreWebView2*, ICoreWebView2ProcessFailedEventArgs* args) -> HRESULT {
                COREWEBVIEW2_PROCESS_FAILED_KIND kind;
                args->get_ProcessFailedKind(&kind);
                std::cerr << "[Quantra] WebView2 process failed (kind "
                          << static_cast<int>(kind) << ")\n";
                if (kind == COREWEBVIEW2_PROCESS_FAILED_KIND_BROWSER_PROCESS_EXITED && webview_) {
                    webview_->Reload();
                }
                return S_OK;
            }
        ).Get(), &token);
}

void WebView2Impl::navigate(const std::string& url) {
    if (!webview_) return;
    std::wstring w_url = to_wide(url);
    webview_->Navigate(w_url.c_str());
}

void WebView2Impl::eval_js(const std::string& script,
                            std::function<void(const std::string&)> on_result) {
    if (!webview_) {
        if (on_result) on_result("null");
        return;
    }
    std::wstring w_script = to_wide(script);
    if (!on_result) {
        webview_->ExecuteScript(w_script.c_str(), nullptr);
        return;
    }
    webview_->ExecuteScript(
        w_script.c_str(),
        Callback<ICoreWebView2ExecuteScriptCompletedHandler>(
            [on_result](HRESULT, LPCWSTR result_json) -> HRESULT {
                on_result(result_json ? to_utf8(result_json) : "null");
                return S_OK;
            }
        ).Get()
    );
}

void WebView2Impl::post_message(const std::string& json_str) {
    // Marshal to the UI thread — WebView2 calls from worker threads are UB.
    {
        std::lock_guard<std::mutex> lock(post_mutex_);
        if (post_queue_.size() >= kMaxQueuedPosts) {
            post_queue_.pop_front();
            if (!warned_backpressure_) {
                warned_backpressure_ = true;
                log().warn("WebView post queue full — dropping oldest messages (backpressure)");
            }
        }
        post_queue_.push_back(to_wide(json_str));
    }
    PostMessageW(hwnd_, WM_QUANTRA_POST_WEBVIEW, 0, 0);
}

void WebView2Impl::drain_post_queue() {
    std::deque<std::wstring> batch;
    {
        std::lock_guard<std::mutex> lock(post_mutex_);
        batch.swap(post_queue_);
    }
    if (!webview_) return;
    for (auto& msg : batch) {
        webview_->PostWebMessageAsJson(msg.c_str());
    }
}

void WebView2Impl::set_virtual_host_folder(const std::string& host_name, const std::string& folder_path) {
    if (!webview2_3_) {
        if (webview_) webview_.As(&webview2_3_);
    }
    if (webview2_3_) {
        std::wstring w_host = to_wide(host_name);
        std::wstring w_folder = to_wide(folder_path);
        HRESULT hr = webview2_3_->SetVirtualHostNameToFolderMapping(
            w_host.c_str(),
            w_folder.c_str(),
            COREWEBVIEW2_HOST_RESOURCE_ACCESS_KIND_ALLOW
        );
        if (FAILED(hr)) {
            std::cerr << "[Quantra] Failed SetVirtualHostNameToFolderMapping: 0x" << std::hex << hr << "\n";
        }
    }
}

void WebView2Impl::set_message_handler(std::function<void(const std::string&)> handler) {
    message_handler_ = std::move(handler);
}

void* WebView2Impl::get_native_view() {
    return webview_.Get();
}

void WebView2Impl::resize(int width, int height) {
    if (controller_) {
        RECT bounds = {0, 0, width, height};
        controller_->put_Bounds(bounds);
    }
}

void WebView2Impl::set_zoom_factor(double factor) {
    if (controller_) {
        controller_->put_ZoomFactor(factor);
    }
}

double WebView2Impl::get_zoom_factor() {
    double factor = 1.0;
    if (controller_) {
        controller_->get_ZoomFactor(&factor);
    }
    return factor;
}

} // namespace quantra

#endif // _WIN32
