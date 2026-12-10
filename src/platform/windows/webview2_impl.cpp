#ifdef _WIN32

#include "webview2_impl.hpp"
#include <iostream>
#include <filesystem>

using namespace Microsoft::WRL;

namespace cppwebrender {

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
    if (!result.empty() && result.back() == '\0') {
        result.pop_back();
    }
    return result;
}

WebView2Impl::WebView2Impl(HWND hwnd) : hwnd_(hwnd) {}

WebView2Impl::~WebView2Impl() {
    if (controller_) {
        controller_->Close();
    }
}

bool WebView2Impl::initialize(const WindowOptions& options, const std::string& preload_script) {
    bool failed = false;

    // Use a local app data folder for user data cache
    wchar_t local_app_data[MAX_PATH];
    GetEnvironmentVariableW(L"LOCALAPPDATA", local_app_data, MAX_PATH);
    std::wstring user_data_folder = std::wstring(local_app_data) + L"\\CppWebRenderCache";

    HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
        nullptr,
        user_data_folder.c_str(),
        nullptr,
        Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
            [this, options, preload_script, &failed](HRESULT result, ICoreWebView2Environment* env) -> HRESULT {
                if (FAILED(result) || !env) {
                    std::cerr << "[CppWebRender] Failed to create WebView2 Environment: 0x" << std::hex << result << "\n";
                    failed = true;
                    return result;
                }

                env->CreateCoreWebView2Controller(
                    hwnd_,
                    Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                        [this, options, preload_script, &failed](HRESULT res, ICoreWebView2Controller* controller) -> HRESULT {
                            if (FAILED(res) || !controller) {
                                std::cerr << "[CppWebRender] Failed to create WebView2 Controller: 0x" << std::hex << res << "\n";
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

                            // Inject Preload IPC Bridge Script
                            if (!preload_script.empty()) {
                                std::wstring w_preload = to_wide(preload_script);
                                webview_->AddScriptToExecuteOnDocumentCreated(
                                    w_preload.c_str(),
                                    Callback<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler>(
                                        [](HRESULT, PCWSTR) -> HRESULT { return S_OK; }
                                    ).Get()
                                );
                            }

                            // Register WebMessageReceived
                            EventRegistrationToken token;
                            webview_->add_WebMessageReceived(
                                Callback<ICoreWebView2WebMessageReceivedEventHandler>(
                                    [this](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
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
        std::cerr << "[CppWebRender] CreateCoreWebView2EnvironmentWithOptions call failed: 0x" << std::hex << hr << "\n";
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

void WebView2Impl::navigate(const std::string& url) {
    if (!webview_) {
        pending_url_ = url;
        return;
    }
    std::wstring w_url = to_wide(url);
    webview_->Navigate(w_url.c_str());
}

void WebView2Impl::eval_js(const std::string& script) {
    if (!webview_) return;
    std::wstring w_script = to_wide(script);
    webview_->ExecuteScript(w_script.c_str(), nullptr);
}

void WebView2Impl::post_message(const std::string& json_str) {
    if (!webview_) return;
    std::wstring w_msg = to_wide(json_str);
    webview_->PostWebMessageAsString(w_msg.c_str());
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
            std::cerr << "[CppWebRender] Failed SetVirtualHostNameToFolderMapping: 0x" << std::hex << hr << "\n";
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

} // namespace cppwebrender

#endif // _WIN32
