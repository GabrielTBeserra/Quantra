#pragma once

#include <string>
#include <functional>
#include <memory>
#include <nlohmann/json.hpp>

namespace velox {

using json = nlohmann::json;

struct WindowOptions {
    std::string title = "Velox Application";
    int width = 1024;
    int height = 768;
    int min_width = 300;
    int min_height = 200;
    bool resizable = true;
    bool frameless = false;
    bool fullscreen = false;
    bool dev_tools = true;
    
    // URL or local asset path
    std::string url = "";
    std::string dev_url = "";      // e.g. "http://localhost:5173" for Vite dev
    std::string dist_path = "";    // e.g. "dist" or relative path to web build
    std::string custom_scheme_host = "app.localhost"; // e.g. https://app.localhost/
};

using InvokeResolveCallback = std::function<void(const json& response)>;
using InvokeRejectCallback = std::function<void(const std::string& error_message)>;

using CommandHandler = std::function<json(const json& args)>;
using AsyncCommandHandler = std::function<void(const json& args, InvokeResolveCallback resolve, InvokeRejectCallback reject)>;

using EventListener = std::function<void(const json& payload)>;

} // namespace velox

namespace cppwebrender = velox;
