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
    }

    [window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];

    [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowWillCloseNotification
                                                      object:window
                                                       queue:[NSOperationQueue mainQueue]
                                                  usingBlock:^(NSNotification*) {
        is_closed_ = true;
        [NSApp terminate:nil];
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
