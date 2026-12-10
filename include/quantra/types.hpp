#pragma once

#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <nlohmann/json.hpp>

namespace quantra {

using json = nlohmann::json;

struct WindowOptions {
    std::string app_name = "QuantraApp";    // used for user-data folder, single-instance key
    std::string title = "Quantra Application";
    int width = 1024;
    int height = 768;
    int min_width = 300;
    int min_height = 200;
    bool resizable = true;
    bool frameless = false;
    bool fullscreen = false;
    bool dev_tools = true;
    bool single_instance = false;
    double zoom_factor = 1.0;

    std::string icon_path = "";             // path to .ico (Windows)

    // URL or local asset path
    std::string url = "";
    std::string dev_url = "";      // e.g. "http://localhost:5173" for Vite dev
    std::string dist_path = "";    // e.g. "dist" or relative path to web build
    std::string custom_scheme_host = "app.localhost"; // e.g. https://app.localhost/

    // Origins allowed to use IPC (in addition to dev_url / scheme host / url)
    std::vector<std::string> allowed_origins;

    // Allowed filesystem roots for the fs_* IPC commands (empty = fs disabled)
    // Supports $APPDATA, $HOME, $TEMP, $CWD, $EXE_DIR aliases
    std::vector<std::string> fs_allowlist;

    // Native menu bar spec: [{label, submenu:[{id,label,accelerator,enabled}]}]
    json menu = json();
};

using InvokeResolveCallback = std::function<void(const json& response)>;
using InvokeRejectCallback = std::function<void(const std::string& error_message)>;

using CommandHandler = std::function<json(const json& args)>;
using AsyncCommandHandler = std::function<void(const json& args, InvokeResolveCallback resolve, InvokeRejectCallback reject)>;

using EventListener = std::function<void(const json& payload)>;

} // namespace quantra
