#ifdef _WIN32

#include "win32_window.hpp"
#include <quantra/logger.hpp>
#include <iostream>

namespace quantra {

static const wchar_t* WINDOW_CLASS_NAME = L"QuantraWindowClass";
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
    // WM_NCCREATE delivers the lpParam — store `this` before any other message
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
    }

    Win32Window* self = reinterpret_cast<Win32Window*>(GetWindowLongPtr(hwnd, GWLP_USERDATA));

    switch (msg) {
    case WM_QUANTRA_POST_WEBVIEW:
        if (self && self->webview_) {
            self->webview_->drain_post_queue();
        }
        return 0;

    case WM_SIZE:
        if (self) {
            if (self->webview_) {
                self->webview_->resize(LOWORD(lParam), HIWORD(lParam));
            }
            self->emit_window_event("resize", {
                {"width", LOWORD(lParam)},
                {"height", HIWORD(lParam)}
            });
        }
        return 0;

    case WM_MOVE:
        if (self) {
            self->emit_window_event("move", {
                {"x", static_cast<int>(static_cast<SHORT>(LOWORD(lParam)))},
                {"y", static_cast<int>(static_cast<SHORT>(HIWORD(lParam)))}
            });
        }
        break;

    case WM_SETFOCUS:
        if (self) self->emit_window_event("focus");
        break;

    case WM_KILLFOCUS:
        if (self) self->emit_window_event("blur");
        break;

    case WM_GETMINMAXINFO:
        if (self) {
            LPMINMAXINFO mmi = (LPMINMAXINFO)lParam;
            mmi->ptMinTrackSize.x = self->options_.min_width;
            mmi->ptMinTrackSize.y = self->options_.min_height;
            return 0;
        }
        break;

    case WM_COMMAND:
        if (self && LOWORD(wParam) >= 0x7000) {
            auto it = self->menu_ids_.find(LOWORD(wParam));
            if (it != self->menu_ids_.end() && self->menu_event_cb_) {
                self->menu_event_cb_(it->second);
            }
            return 0;
        }
        break;

    case WM_QUANTRA_TRAY:
        if (self) {
            UINT btn = LOWORD(lParam);
            if (btn == WM_LBUTTONUP) {
                self->emit_window_event("tray:click");
            } else if (btn == WM_LBUTTONDBLCLK) {
                self->emit_window_event("tray:doubleclick");
            } else if (btn == WM_RBUTTONUP) {
                self->emit_window_event("tray:rightclick");
            }
        }
        return 0;

    case WM_CLOSE:
        if (self) {
            self->is_closed_ = true;
            self->emit_window_event("closed");
        }
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        if (self) {
            self->is_closed_ = true;
            auto cb = self->on_closed_;
            if (cb) cb();
        }
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

void Win32Window::register_class() {
    if (g_class_registered) return;

    // Per-Monitor V2 DPI awareness — crisp rendering + correct WebView2 bounds.
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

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
        // WS_THICKFRAME keeps invisible resize borders on borderless windows
        style = WS_POPUP | (options.resizable ? WS_THICKFRAME : 0);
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
        this  // delivered via WM_NCCREATE -> GWLP_USERDATA
    );

    if (!hwnd_) {
        std::cerr << "[Quantra] Failed to create Win32 window!\n";
        return;
    }

    apply_icon();

    // Create and initialize WebView2
    webview_ = std::make_shared<WebView2Impl>(hwnd_);
    bool ok = webview_->initialize(options, preload_script);
    if (!ok) {
        std::cerr << "[Quantra] WebView2 initialization failed!\n";
        return;
    }

    // Determine initial navigation target — dev_url always wins so the first
    // load goes straight to the dev server (no wasted dist navigation).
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
    remove_tray();
    if (app_icon_) {
        DestroyIcon(app_icon_);
        app_icon_ = nullptr;
    }
    if (hwnd_ && IsWindow(hwnd_)) {
        DestroyWindow(hwnd_);
    }
    CoUninitialize();
}

void Win32Window::apply_icon() {
    if (options_.icon_path.empty() || !hwnd_) return;
    std::wstring w = to_wide_str(options_.icon_path);
    HICON ico = (HICON)LoadImageW(nullptr, w.c_str(), IMAGE_ICON, 0, 0,
                                LR_LOADFROMFILE | LR_DEFAULTSIZE);
    if (ico) {
        app_icon_ = ico;
        SendMessage(hwnd_, WM_SETICON, ICON_BIG, (LPARAM)ico);
        SendMessage(hwnd_, WM_SETICON, ICON_SMALL, (LPARAM)ico);
    } else {
        log().warn("Could not load icon: " + options_.icon_path);
    }
}

void Win32Window::emit_window_event(const std::string& name, const json& payload) {
    if (window_event_cb_) {
        window_event_cb_(name, payload);
    }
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

void Win32Window::minimize() {
    if (hwnd_) ShowWindow(hwnd_, SW_MINIMIZE);
}

void Win32Window::maximize() {
    if (!hwnd_) return;
    ShowWindow(hwnd_, IsZoomed(hwnd_) ? SW_RESTORE : SW_MAXIMIZE);
}

void Win32Window::focus() {
    if (hwnd_) {
        ShowWindow(hwnd_, SW_RESTORE);
        SetForegroundWindow(hwnd_);
    }
}

void Win32Window::center() {
    if (!hwnd_) return;
    RECT rc;
    GetWindowRect(hwnd_, &rc);
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;
    SetWindowPos(hwnd_, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

bool Win32Window::is_maximized() {
    return hwnd_ && IsZoomed(hwnd_);
}

bool Win32Window::is_minimized() {
    return hwnd_ && IsIconic(hwnd_);
}

json Win32Window::get_position() {
    RECT rc{};
    if (hwnd_) GetWindowRect(hwnd_, &rc);
    return {{"x", rc.left}, {"y", rc.top}};
}

json Win32Window::get_size() {
    RECT rc{};
    if (hwnd_) GetWindowRect(hwnd_, &rc);
    return {{"width", rc.right - rc.left}, {"height", rc.bottom - rc.top}};
}

void Win32Window::start_drag() {
    if (!hwnd_) return;
    POINT pt;
    GetCursorPos(&pt);
    ReleaseCapture();
    PostMessage(hwnd_, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(pt.x, pt.y));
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

void Win32Window::set_on_closed(std::function<void()> callback) {
    on_closed_ = std::move(callback);
}

void Win32Window::set_window_event_callback(std::function<void(const std::string&, const json&)> cb) {
    window_event_cb_ = std::move(cb);
}

// ---------- tray ----------

void Win32Window::set_tray(const std::string& icon_path, const std::string& tooltip) {
    if (!hwnd_) return;
    remove_tray();

    memset(&tray_icon_, 0, sizeof(tray_icon_));
    tray_icon_.cbSize = sizeof(tray_icon_);
    tray_icon_.hWnd = hwnd_;
    tray_icon_.uID = 1;
    tray_icon_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    tray_icon_.uCallbackMessage = WM_QUANTRA_TRAY;

    HICON icon = nullptr;
    if (!icon_path.empty()) {
        icon = (HICON)LoadImageW(nullptr, to_wide_str(icon_path).c_str(), IMAGE_ICON,
                                 0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE);
    }
    if (!icon) {
        icon = (HICON)SendMessage(hwnd_, WM_GETICON, ICON_SMALL, 0);
        if (!icon) icon = LoadIcon(nullptr, IDI_APPLICATION);
    }
    tray_icon_.hIcon = icon;

    std::wstring tip = to_wide_str(tooltip.empty() ? options_.title : tooltip);
    wcsncpy_s(tray_icon_.szTip, tip.c_str(), _TRUNCATE);

    if (Shell_NotifyIconW(NIM_ADD, &tray_icon_)) {
        tray_added_ = true;
    } else {
        log().warn("Shell_NotifyIcon NIM_ADD failed");
    }
}

void Win32Window::remove_tray() {
    if (tray_added_) {
        Shell_NotifyIconW(NIM_DELETE, &tray_icon_);
        tray_added_ = false;
    }
}

void Win32Window::notify(const std::string& title, const std::string& body) {
    if (!hwnd_) return;
    if (!tray_added_) {
        // Notifications ride on the tray icon — create one automatically
        set_tray("", options_.title);
        if (!tray_added_) return;
    }
    tray_icon_.uFlags = NIF_INFO;
    tray_icon_.dwInfoFlags = NIIF_INFO;
    wcsncpy_s(tray_icon_.szInfoTitle, to_wide_str(title).c_str(), _TRUNCATE);
    wcsncpy_s(tray_icon_.szInfo, to_wide_str(body).c_str(), _TRUNCATE);
    if (!Shell_NotifyIconW(NIM_MODIFY, &tray_icon_)) {
        log().warn("Shell_NotifyIcon NIM_MODIFY (notification) failed");
    }
    tray_icon_.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
}

// ---------- menu ----------

HMENU Win32Window::build_menu(const json& items) {
    HMENU menu = CreateMenu();
    if (!items.is_array()) return menu;
    for (const auto& item : items) {
        std::string type = item.value("type", "item");
        if (type == "separator") {
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            continue;
        }
        std::string label = item.value("label", item.value("id", "Item"));
        bool enabled = item.value("enabled", true);
        UINT flags = MF_STRING | (enabled ? 0 : MF_GRAYED);

        if (item.contains("submenu")) {
            HMENU sub = build_menu(item["submenu"]);
            AppendMenuW(menu, MF_POPUP | (enabled ? 0 : MF_GRAYED),
                        reinterpret_cast<UINT_PTR>(sub), to_wide_str(label).c_str());
        } else {
            UINT id = next_menu_id_++;
            menu_ids_[id] = item.value("id", label);
            std::wstring wlabel = to_wide_str(label);
            std::string accel = item.value("accelerator", "");
            if (!accel.empty()) wlabel += L"\t" + to_wide_str(accel);
            AppendMenuW(menu, flags, id, wlabel.c_str());
        }
    }
    return menu;
}

void Win32Window::set_menu(const json& menu) {
    if (!hwnd_ || !menu.is_array()) return;
    menu_ids_.clear();
    next_menu_id_ = 0x7000;
    HMENU bar = CreateMenu();
    for (const auto& top : menu) {
        if (top.contains("submenu")) {
            HMENU sub = build_menu(top["submenu"]);
            AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(sub),
                        to_wide_str(top.value("label", "Menu")).c_str());
        }
    }
    HMENU old = GetMenu(hwnd_);
    SetMenu(hwnd_, bar);
    if (old) DestroyMenu(old);
}

void Win32Window::set_menu_event_callback(std::function<void(const std::string&)> cb) {
    menu_event_cb_ = std::move(cb);
}

} // namespace quantra

#endif // _WIN32
