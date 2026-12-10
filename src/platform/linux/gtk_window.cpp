#ifdef __linux__

#include "gtk_window.hpp"

namespace quantra {

static gboolean on_delete_event(GtkWidget*, GdkEvent*, gpointer user_data) {
    auto* self = static_cast<GtkWindowImpl*>(user_data);
    if (self) {
        self->mark_closed();
        self->emit_window_event("closed");
    }
    return FALSE;
}

static void on_destroy(GtkWidget*, gpointer user_data) {
    auto* self = static_cast<GtkWindowImpl*>(user_data);
    if (self) {
        self->mark_closed();
        self->invoke_on_closed();
    }
}

static void on_window_state(GtkWidget*, GdkEventWindowState* event, gpointer user_data) {
    auto* self = static_cast<GtkWindowImpl*>(user_data);
    if (!self) return;
    if (event->changed_mask & GDK_WINDOW_STATE_ICONIFIED) {
        self->emit_window_event(event->new_window_state & GDK_WINDOW_STATE_ICONIFIED ? "minimize" : "restore");
    }
    if (event->changed_mask & GDK_WINDOW_STATE_MAXIMIZED) {
        self->emit_window_event(event->new_window_state & GDK_WINDOW_STATE_MAXIMIZED ? "maximize" : "unmaximize");
    }
    if (event->changed_mask & GDK_WINDOW_STATE_FOCUSED) {
        self->emit_window_event(event->new_window_state & GDK_WINDOW_STATE_FOCUSED ? "focus" : "blur");
    }
}

static gboolean on_configure(GtkWidget*, GdkEventConfigure* event, gpointer user_data) {
    auto* self = static_cast<GtkWindowImpl*>(user_data);
    if (self) {
        self->emit_window_event("resize", {{"width", event->width}, {"height", event->height}});
        self->emit_window_event("move", {{"x", event->x}, {"y", event->y}});
    }
    return FALSE;
}

GtkWindowImpl::GtkWindowImpl(const WindowOptions& options, const std::string& preload_script)
    : options_(options) {
    if (!gtk_init_check(nullptr, nullptr)) {
        return;
    }

    window_ = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window_), options.title.c_str());
    gtk_window_set_default_size(GTK_WINDOW(window_), options.width, options.height);
    gtk_window_set_resizable(GTK_WINDOW(window_), options.resizable ? TRUE : FALSE);
    gtk_window_set_position(GTK_WINDOW(window_), GTK_WIN_POS_CENTER);
    if (options.frameless) {
        gtk_window_set_decorated(GTK_WINDOW(window_), FALSE);
    }

    g_signal_connect(window_, "delete-event", G_CALLBACK(on_delete_event), this);
    g_signal_connect(window_, "destroy", G_CALLBACK(on_destroy), this);
    g_signal_connect(window_, "window-state-event", G_CALLBACK(on_window_state), this);
    g_signal_connect(window_, "configure-event", G_CALLBACK(on_configure), this);

    webview_ = std::make_shared<WebKitImpl>(window_);
    webview_->initialize(options, preload_script);

    if (!options.dev_url.empty()) {
        webview_->navigate(options.dev_url);
    } else if (!options.url.empty()) {
        webview_->navigate(options.url);
    } else if (!options.dist_path.empty()) {
        webview_->navigate("app://" + options.custom_scheme_host + "/index.html");
    }

    if (options.fullscreen) {
        gtk_window_fullscreen(GTK_WINDOW(window_));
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

void GtkWindowImpl::minimize() {
    if (window_) gtk_window_iconify(GTK_WINDOW(window_));
}

void GtkWindowImpl::maximize() {
    if (!window_) return;
    if (is_maximized_) {
        gtk_window_unmaximize(GTK_WINDOW(window_));
    } else {
        gtk_window_maximize(GTK_WINDOW(window_));
    }
}

void GtkWindowImpl::focus() {
    if (window_) gtk_window_present(GTK_WINDOW(window_));
}

void GtkWindowImpl::center() {
    if (window_) gtk_window_set_position(GTK_WINDOW(window_), GTK_WIN_POS_CENTER);
}

bool GtkWindowImpl::is_maximized() { return is_maximized_; }
bool GtkWindowImpl::is_minimized() { return is_minimized_; }

json GtkWindowImpl::get_position() {
    int x = 0, y = 0;
    if (window_) gtk_window_get_position(GTK_WINDOW(window_), &x, &y);
    return {{"x", x}, {"y", y}};
}

json GtkWindowImpl::get_size() {
    int w = 0, h = 0;
    if (window_) gtk_window_get_size(GTK_WINDOW(window_), &w, &h);
    return {{"width", w}, {"height", h}};
}

void GtkWindowImpl::start_drag() {
    if (!window_) return;
    // Frameless drag: begin a native move drag at the current pointer position
    GdkSeat* seat = gdk_display_get_default_seat(gdk_display_get_default());
    GdkDevice* dev = seat ? gdk_seat_get_pointer(seat) : nullptr;
    gint x = 0, y = 0;
    if (dev) gdk_device_get_position(dev, nullptr, &x, &y);
    gtk_window_begin_move_drag(GTK_WINDOW(window_), 1, x, y, GDK_CURRENT_TIME);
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

} // namespace quantra

#endif // __linux__
