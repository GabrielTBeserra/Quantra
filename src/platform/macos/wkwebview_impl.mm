#ifdef __APPLE__

#import <Cocoa/Cocoa.h>
#import <WebKit/WebKit.h>
#include "wkwebview_impl.h"

@interface CppWebRenderScriptHandler : NSObject <WKScriptMessageHandler>
@property (nonatomic, assign) std::function<void(const std::string&)>* messageHandler;
@end

@implementation CppWebRenderScriptHandler
- (void)userContentController:(WKUserContentController *)userContentController didReceiveScriptMessage:(WKScriptMessage *)message {
    if (self.messageHandler && [message.body isKindOfClass:[NSString class]]) {
        NSString* body = (NSString*)message.body;
        (*self.messageHandler)([body UTF8String]);
    }
}
@end

namespace cppwebrender {

WKWebViewImpl::WKWebViewImpl(void* ns_window) : ns_window_(ns_window) {}

WKWebViewImpl::~WKWebViewImpl() = default;

bool WKWebViewImpl::initialize(const WindowOptions& options, const std::string& preload_script) {
    NSWindow* win = (__bridge NSWindow*)ns_window_;
    WKWebViewConfiguration* config = [[WKWebViewConfiguration alloc] init];
    WKUserContentController* ucc = [[WKUserContentController alloc] init];

    if (!preload_script.empty()) {
        NSString* src = [NSString stringWithUTF8String:preload_script.c_str()];
        WKUserScript* script = [[WKUserScript alloc] initWithSource:src
                                                      injectionTime:WKUserScriptInjectionTimeAtDocumentStart
                                                   forMainFrameOnly:YES];
        [ucc addUserScript:script];
    }

    CppWebRenderScriptHandler* handler = [[CppWebRenderScriptHandler alloc] init];
    handler.messageHandler = &message_handler_;
    [ucc addScriptMessageHandler:handler name:@"cppwebrender"];
    config.userContentController = ucc;

    WKWebView* webview = [[WKWebView alloc] initWithFrame:[win.contentView bounds] configuration:config];
    webview.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [win.contentView addSubview:webview];

    wk_webview_ = (__bridge_retained void*)webview;
    return true;
}

void WKWebViewImpl::navigate(const std::string& url) {
    WKWebView* webview = (__bridge WKWebView*)wk_webview_;
    if (!webview) return;
    NSString* ns_url = [NSString stringWithUTF8String:url.c_str()];
    NSURL* nsurl = [NSURL URLWithString:ns_url];
    [webview loadRequest:[NSURLRequest requestWithURL:nsurl]];
}

void WKWebViewImpl::eval_js(const std::string& script) {
    WKWebView* webview = (__bridge WKWebView*)wk_webview_;
    if (!webview) return;
    NSString* ns_script = [NSString stringWithUTF8String:script.c_str()];
    [webview evaluateJavaScript:ns_script completionHandler:nil];
}

void WKWebViewImpl::post_message(const std::string& json_str) {
    std::string js = "window.__cppwebrender__ && window.__cppwebrender__._onNativeMessage(" + json_str + ");";
    eval_js(js);
}

void WKWebViewImpl::set_virtual_host_folder(const std::string& host_name, const std::string& folder_path) {
    // macOS WKURLSchemeHandler setup
}

void WKWebViewImpl::set_message_handler(std::function<void(const std::string&)> handler) {
    message_handler_ = std::move(handler);
}

void* WKWebViewImpl::get_native_view() {
    return wk_webview_;
}

} // namespace cppwebrender

#endif // __APPLE__
