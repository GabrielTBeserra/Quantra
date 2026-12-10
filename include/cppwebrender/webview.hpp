#pragma once

#include <string>
#include <functional>
#include <memory>
#include <cppwebrender/types.hpp>

namespace cppwebrender {

class IWebView {
public:
    virtual ~IWebView() = default;

    virtual void navigate(const std::string& url) = 0;
    virtual void eval_js(const std::string& script) = 0;
    virtual void post_message(const std::string& json_str) = 0;
    virtual void set_virtual_host_folder(const std::string& host_name, const std::string& folder_path) = 0;
    virtual void set_message_handler(std::function<void(const std::string&)> handler) = 0;
    virtual void* get_native_view() = 0;
};

} // namespace cppwebrender
