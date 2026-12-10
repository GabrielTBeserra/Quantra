#ifdef __linux__

#include "gtk_window.hpp"

namespace cppwebrender {

static gboolean on_delete_event(GtkWidget*, GdkEvent*, gpointer user_data) {
    return FALSE;
}

static void on_destroy(GtkWidget*, gpointer user_data) {
    gtk_main_quit();
}

GtkWindowImpl::GtkWindowImpl(const WindowOptions& options, const std::string& preload_script) {
    if (!gtk_init_check(nullptr, nullptr)) {
        return;
    }

    window_ = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window_), options.title.c_str());
    gtk_window_set_default_size(GTK_WINDOW(window_), options.width, options.height);
    gtk_window_set_resizable(GTK_WINDOW(window_), options.resizable ? TRUE : FALSE);

    g_signal_connect(window_, "delete-event", G_CALLBACK(on_delete_event), this);
    g_signal_connect(window_, "destroy", G_CALLBACK(on_destroy), this);

    webview_ = std::make_shared<WebKitImpl>(window_);
    webview_->initialize(options, preload_script);

    if (!options.dev_url.empty()) {
        webview_->navigate(options.dev_url);
    } else if (!options.url.empty()) {
        webview_->navigate(options.url);
    }
}

GtkWindowImpl::~GtkWindowImpl() {
    if (window_) {
        gtk_widget_destroy(window_);
    }
}

void GtkWindowImpl::show() {
    if (window_) gtk_widget_show_all(window_);
}

void GtkWindowImpl::hide() {
    if (window_) gtk_widget_hide(window_);
}

void GtkWindowImpl::close() {
    if (window_) gtk_window_close(GTK_WINDOW(window_));
}

void GtkWindowImpl::set_title(const std::string& title) {
    if (window_) gtk_window_set_title(GTK_WINDOW(window_), title.c_str());
}

void GtkWindowImpl::set_size(int width, int height) {
    if (window_) gtk_window_resize(GTK_WINDOW(window_), width, height);
}

void GtkWindowImpl::set_fullscreen(bool fullscreen) {
    if (!window_) return;
    if (fullscreen) {
        gtk_window_fullscreen(GTK_WINDOW(window_));
    } else {
        gtk_window_unfullscreen(GTK_WINDOW(window_));
    }
}

bool GtkWindowImpl::is_closed() const {
    return is_closed_;
}

void* GtkWindowImpl::get_native_handle() {
    return window_;
}

std::shared_ptr<IWebView> GtkWindowImpl::get_webview() {
    return webview_;
}

} // namespace cppwebrender

#endif // __linux__
