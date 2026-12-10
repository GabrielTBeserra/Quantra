#ifdef _WIN32

#include "win32_window.hpp"
#include <iostream>

namespace cppwebrender {

static const wchar_t* WINDOW_CLASS_NAME = L"CppWebRenderWindowClass";
static bool g_class_registered = false;

static std::wstring to_wide_str(const std::string& str) {
    if (str.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    std::wstring result(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &result[0], size);
    if (!result.empty() && result.back() == L'\0') {
        result.pop_back();
    }
    return result;
}

LRESULT CALLBACK Win32Window::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    Win32Window* self = reinterpret_cast<Win32Window*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_SIZE:
        if (self && self->webview_) {
            self->webview_->resize(LOWORD(lParam), HIWORD(lParam));
        }
        return 0;

    case WM_GETMINMAXINFO:
        if (self) {
            LPMINMAXINFO mmi = (LPMINMAXINFO)lParam;
            mmi->ptMinTrackSize.x = self->options_.min_width;
            mmi->ptMinTrackSize.y = self->options_.min_height;
            return 0;
        }
        break;

    case WM_CLOSE:
        if (self) {
            self->is_closed_ = true;
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void Win32Window::register_class() {
    if (g_class_registered) return;

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW) };
    wc.lpfnWndProc = Win32Window::WndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = WINDOW_CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassExW(&wc);
    g_class_registered = true;
}

Win32Window::Win32Window(const WindowOptions& options, const std::string& preload_script)
    : options_(options) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    register_class();

    DWORD style = WS_OVERLAPPEDWINDOW;
    if (options.frameless) {
        style = WS_POPUP;
    } else if (!options.resizable) {
        style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    }

    // Center on screen
    int screen_w = GetSystemMetrics(SM_CXSCREEN);
    int screen_h = GetSystemMetrics(SM_CYSCREEN);
    int x = (screen_w - options.width) / 2;
    int y = (screen_h - options.height) / 2;

    std::wstring w_title = to_wide_str(options.title);

    hwnd_ = CreateWindowExW(
        0,
        WINDOW_CLASS_NAME,
        w_title.c_str(),
        style,
        x, y,
        options.width, options.height,
        nullptr,
        nullptr,
        GetModuleHandle(nullptr),
        nullptr
    );

    if (!hwnd_) {
        std::cerr << "[CppWebRender] Failed to create Win32 window!\n";
        return;
    }

    SetWindowLongPtr(hwnd_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));

    // Create and initialize WebView2
    webview_ = std::make_shared<WebView2Impl>(hwnd_);
    bool ok = webview_->initialize(options, preload_script);
    if (!ok) {
        std::cerr << "[CppWebRender] WebView2 initialization failed!\n";
        return;
    }

    // Determine initial navigation target
    if (!options.dev_url.empty()) {
        webview_->navigate(options.dev_url);
    } else if (!options.url.empty()) {
        webview_->navigate(options.url);
    } else if (!options.dist_path.empty()) {
        std::string target = "https://" + options.custom_scheme_host + "/index.html";
        webview_->navigate(target);
    }

    if (options.fullscreen) {
        set_fullscreen(true);
    }

    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
}

Win32Window::~Win32Window() {
    if (hwnd_ && IsWindow(hwnd_)) {
        DestroyWindow(hwnd_);
    }
    CoUninitialize();
}

void Win32Window::show() {
    if (hwnd_) ShowWindow(hwnd_, SW_SHOW);
}

void Win32Window::hide() {
    if (hwnd_) ShowWindow(hwnd_, SW_HIDE);
}

void Win32Window::close() {
    if (hwnd_) PostMessage(hwnd_, WM_CLOSE, 0, 0);
}

void Win32Window::set_title(const std::string& title) {
    if (hwnd_) {
        std::wstring w = to_wide_str(title);
        SetWindowTextW(hwnd_, w.c_str());
    }
}

void Win32Window::set_size(int width, int height) {
    if (hwnd_) {
        SetWindowPos(hwnd_, nullptr, 0, 0, width, height, SWP_NOMOVE | SWP_NOZORDER);
    }
}

void Win32Window::set_fullscreen(bool fullscreen) {
    if (!hwnd_ || is_fullscreen_ == fullscreen) return;

    if (fullscreen) {
        GetWindowRect(hwnd_, &saved_window_rect_);
        saved_style_ = GetWindowLong(hwnd_, GWL_STYLE);

        SetWindowLong(hwnd_, GWL_STYLE, saved_style_ & ~WS_OVERLAPPEDWINDOW);
        SetWindowPos(hwnd_, HWND_TOP, 0, 0,
            GetSystemMetrics(SM_CXSCREEN),
            GetSystemMetrics(SM_CYSCREEN),
            SWP_FRAMECHANGED);
        is_fullscreen_ = true;
    } else {
        SetWindowLong(hwnd_, GWL_STYLE, saved_style_);
        SetWindowPos(hwnd_, nullptr,
            saved_window_rect_.left,
            saved_window_rect_.top,
            saved_window_rect_.right - saved_window_rect_.left,
            saved_window_rect_.bottom - saved_window_rect_.top,
            SWP_NOZORDER | SWP_FRAMECHANGED);
        is_fullscreen_ = false;
    }
}

bool Win32Window::is_closed() const {
    return is_closed_;
}

void* Win32Window::get_native_handle() {
    return static_cast<void*>(hwnd_);
}

std::shared_ptr<IWebView> Win32Window::get_webview() {
    return webview_;
}

} // namespace cppwebrender

#endif // _WIN32
