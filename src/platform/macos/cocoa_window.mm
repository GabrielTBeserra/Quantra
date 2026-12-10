#ifdef __APPLE__

#import <Cocoa/Cocoa.h>
#include "cocoa_window.h"

namespace quantra {

CocoaWindowImpl::CocoaWindowImpl(const WindowOptions& options, const std::string& preload_script) {
    [NSApplication sharedApplication];
    [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];

    NSRect frame = NSMakeRect(0, 0, options.width, options.height);
    NSWindowStyleMask style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable;
    if (options.resizable) {
        style |= NSWindowStyleMaskResizable;
    }

    NSWindow* window = [[NSWindow alloc] initWithContentRect:frame
                                                   styleMask:style
                                                     backing:NSBackingStoreBuffered
                                                       defer:NO];
    [window center];
    [window setTitle:[NSString stringWithUTF8String:options.title.c_str()]];

    ns_window_ = (__bridge_retained void*)window;
    webview_ = std::make_shared<WKWebViewImpl>(ns_window_);
    webview_->initialize(options, preload_script);

    if (!options.dev_url.empty()) {
        webview_->navigate(options.dev_url);
    } else if (!options.url.empty()) {
        webview_->navigate(options.url);
    } else if (!options.dist_path.empty()) {
        webview_->navigate("app://" + options.custom_scheme_host + "/index.html");
    }

    [window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];

    [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowWillCloseNotification
                                                      object:window
                                                       queue:[NSOperationQueue mainQueue]
                                                  usingBlock:^(NSNotification*) {
        is_closed_ = true;
        emit_window_event("closed");
        invoke_on_closed();
        if ([NSApp windows].count <= 1) {
            [NSApp terminate:nil];
        }
    }];

    [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowDidResizeNotification
                                                      object:window
                                                       queue:[NSOperationQueue mainQueue]
                                                  usingBlock:^(NSNotification*) {
        NSRect f = [window frame];
        emit_window_event("resize", {{"width", f.size.width}, {"height", f.size.height}});
    }];

    [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowDidMoveNotification
                                                      object:window
                                                       queue:[NSOperationQueue mainQueue]
                                                  usingBlock:^(NSNotification*) {
        NSRect f = [window frame];
        emit_window_event("move", {{"x", f.origin.x}, {"y", f.origin.y}});
    }];

    [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowDidBecomeKeyNotification
                                                      object:window
                                                       queue:[NSOperationQueue mainQueue]
                                                  usingBlock:^(NSNotification*) {
        emit_window_event("focus");
    }];

    [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowDidResignKeyNotification
                                                      object:window
                                                       queue:[NSOperationQueue mainQueue]
                                                  usingBlock:^(NSNotification*) {
        emit_window_event("blur");
    }];
}

CocoaWindowImpl::~CocoaWindowImpl() {
    if (ns_window_) {
        NSWindow* win = (__bridge_transfer NSWindow*)ns_window_;
        [win close];
        ns_window_ = nullptr;
    }
}

void CocoaWindowImpl::show() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    [win makeKeyAndOrderFront:nil];
}

void CocoaWindowImpl::hide() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    [win orderOut:nil];
}

void CocoaWindowImpl::close() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    [win performClose:nil];
}

void CocoaWindowImpl::set_title(const std::string& title) {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    [win setTitle:[NSString stringWithUTF8String:title.c_str()]];
}

void CocoaWindowImpl::set_size(int width, int height) {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    NSSize size = NSMakeSize(width, height);
    [win setContentSize:size];
}

void CocoaWindowImpl::set_fullscreen(bool fullscreen) {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    [win toggleFullScreen:nil];
}

void CocoaWindowImpl::minimize() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    [win miniaturize:nil];
}

void CocoaWindowImpl::maximize() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    [win zoom:nil];
}

void CocoaWindowImpl::focus() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    [win deminiaturize:nil];
    [win makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
}

void CocoaWindowImpl::center() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    [win center];
}

bool CocoaWindowImpl::is_maximized() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    return [win isZoomed];
}

bool CocoaWindowImpl::is_minimized() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    return [win isMiniaturized];
}

json CocoaWindowImpl::get_position() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    NSRect f = [win frame];
    return {{"x", f.origin.x}, {"y", f.origin.y}};
}

json CocoaWindowImpl::get_size() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    NSRect f = [win frame];
    return {{"width", f.size.width}, {"height", f.size.height}};
}

void CocoaWindowImpl::start_drag() {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    NSEvent* ev = [NSApp currentEvent];
    if (ev) [win performWindowDragWithEvent:ev];
}

bool CocoaWindowImpl::is_closed() const {
    return is_closed_;
}

void* CocoaWindowImpl::get_native_handle() {
    return ns_window_;
}

std::shared_ptr<IWebView> CocoaWindowImpl::get_webview() {
    return webview_;
}

} // namespace quantra

#endif // __APPLE__
