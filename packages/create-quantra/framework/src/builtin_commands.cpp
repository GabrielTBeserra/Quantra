#include <quantra/builtin_commands.hpp>
#include <quantra/app.hpp>
#include <quantra/platform_services.hpp>
#include <quantra/version.hpp>
#include <quantra/logger.hpp>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <optional>
#include <algorithm>

namespace quantra {

namespace {

std::shared_ptr<IWindow> require_window(App& app, std::shared_ptr<IWebView> webview) {
    auto w = app.find_window(webview.get());
    if (!w) throw std::runtime_error("No window associated with this webview");
    return w;
}

json err(const std::string& msg) {
    throw std::runtime_error(msg);
}

// ---------- fs allowlist ----------

std::filesystem::path canonical_or(const std::string& p) {
    std::error_code ec;
    auto c = std::filesystem::weakly_canonical(std::filesystem::path(p), ec);
    if (ec) return std::filesystem::path(p).lexically_normal();
    return c;
}

std::optional<std::filesystem::path> resolve_fs_path(const std::string& spec, const WindowOptions& opts) {
    std::string expanded = platform::expand_path(spec);
    if (expanded.empty()) return std::nullopt;
    auto target = canonical_or(expanded);
    for (const auto& root_spec : opts.fs_allowlist) {
        std::string root_exp = platform::expand_path(root_spec);
        if (root_exp.empty()) continue;
        auto root = canonical_or(root_exp);
        auto [r_end, t_end] = std::mismatch(root.begin(), root.end(), target.begin(), target.end());
        if (r_end == root.end()) {
            return target; // target is root itself or under it
        }
    }
    return std::nullopt;
}

std::string b64_encode(const std::string& in) {
    static const char* tbl = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    int val = 0, valb = -6;
    for (unsigned char c : in) {
        val = (val << 8) + c;
        valb += 8;
        while (valb >= 0) {
            out.push_back(tbl[(val >> valb) & 0x3F]);
            valb -= 6;
        }
    }
    if (valb > -6) out.push_back(tbl[((val << 8) >> (valb + 8)) & 0x3F]);
    while (out.size() % 4) out.push_back('=');
    return out;
}

std::string b64_decode(const std::string& in) {
    static int T[256] = {0};
    static bool init = [] {
        std::fill(std::begin(T), std::end(T), -1);
        const char* tbl = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        for (int i = 0; i < 64; i++) T[static_cast<unsigned char>(tbl[i])] = i;
        return true;
    }();
    std::string out;
    int val = 0, valb = -8;
    for (unsigned char c : in) {
        if (T[c] == -1) break;
        val = (val << 6) + T[c];
        valb += 6;
        if (valb >= 0) {
            out.push_back(static_cast<char>((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    return out;
}

void* window_handle(App& app, std::shared_ptr<IWebView> webview) {
    auto w = app.find_window(webview.get());
    return w ? w->get_native_handle() : nullptr;
}

} // namespace

void register_builtin_commands(App& app) {

    // ---------- window controls ----------

    auto window_cmd = [&app](const char* name, std::function<json(std::shared_ptr<IWindow>, const json&)> fn) {
        app.ipc().register_internal_handler(name, [&app, fn](const json& args, std::shared_ptr<IWebView> wv) -> json {
            auto w = require_window(app, wv);
            return fn(w, args);
        });
    };

    window_cmd("quantra:window_minimize", [](auto w, const json&) -> json { w->minimize(); return true; });
    window_cmd("quantra:window_maximize", [](auto w, const json&) -> json { w->maximize(); return true; });
    window_cmd("quantra:window_close", [](auto w, const json&) -> json { w->close(); return true; });
    window_cmd("quantra:window_focus", [](auto w, const json&) -> json { w->focus(); return true; });
    window_cmd("quantra:window_center", [](auto w, const json&) -> json { w->center(); return true; });
    window_cmd("quantra:window_start_drag", [](auto w, const json&) -> json { w->start_drag(); return true; });
    window_cmd("quantra:window_show", [](auto w, const json&) -> json { w->show(); return true; });
    window_cmd("quantra:window_hide", [](auto w, const json&) -> json { w->hide(); return true; });
    window_cmd("quantra:window_get_position", [](auto w, const json&) -> json { return w->get_position(); });
    window_cmd("quantra:window_get_size", [](auto w, const json&) -> json { return w->get_size(); });

    window_cmd("quantra:window_set_title", [](auto w, const json& a) -> json {
        w->set_title(a.value("title", ""));
        return true;
    });
    window_cmd("quantra:window_set_size", [](auto w, const json& a) -> json {
        w->set_size(a.value("width", 800), a.value("height", 600));
        return true;
    });
    window_cmd("quantra:window_set_fullscreen", [](auto w, const json& a) -> json {
        w->set_fullscreen(a.value("fullscreen", true));
        return true;
    });
    window_cmd("quantra:window_set_zoom", [](auto w, const json& a) -> json {
        w->set_zoom(a.value("factor", 1.0));
        return true;
    });
    window_cmd("quantra:window_get_state", [](auto w, const json&) -> json {
        return {
            {"maximized", w->is_maximized()},
            {"minimized", w->is_minimized()},
            {"closed", w->is_closed()}
        };
    });
    window_cmd("quantra:tray_set", [](auto w, const json& a) -> json {
        w->set_tray(a.value("icon", ""), a.value("tooltip", ""));
        return true;
    });
    window_cmd("quantra:tray_remove", [](auto w, const json&) -> json { w->remove_tray(); return true; });
    window_cmd("quantra:notify", [](auto w, const json& a) -> json {
        w->notify(a.value("title", ""), a.value("body", ""));
        return true;
    });
    window_cmd("quantra:menu_set", [](auto w, const json& a) -> json {
        if (a.contains("menu")) w->set_menu(a["menu"]);
        return true;
    });

    app.ipc().register_internal_handler("quantra:context_menu", [&app](const json& args, std::shared_ptr<IWebView> wv) -> json {
        void* hwnd = window_handle(app, wv);
        auto items = args.value("items", json::array());
        int x = args.value("x", -1), y = args.value("y", -1);
        std::string id = platform::context_menu(hwnd, items, x, y);
        return {{"id", id}, {"cancelled", id.empty()}};
    });

    // ---------- multi-window ----------

    app.ipc().register_internal_handler("quantra:window_create", [&app](const json& args, std::shared_ptr<IWebView>) -> json {
        WindowOptions opts = app.last_window_options();
        if (args.contains("title")) opts.title = args["title"].get<std::string>();
        if (args.contains("width")) opts.width = args["width"].get<int>();
        if (args.contains("height")) opts.height = args["height"].get<int>();
        if (args.contains("url")) { opts.url = args["url"].get<std::string>(); opts.dist_path.clear(); opts.dev_url.clear(); }
        if (args.contains("frameless")) opts.frameless = args["frameless"].get<bool>();
        opts.fullscreen = false;
        opts.single_instance = false;
        auto w = app.create_window(opts);
        if (!w) return {{"ok", false}};
        return {{"ok", true}};
    });

    // ---------- app ----------

    app.ipc().register_internal_handler("quantra:app_quit", [&app](const json& args, std::shared_ptr<IWebView>) -> json {
        app.quit(args.value("code", 0));
        return true;
    });

    app.ipc().register_internal_handler("quantra:app_version", [](const json&, std::shared_ptr<IWebView>) -> json {
        return {
            {"version", QUANTRA_VERSION},
            {"protocolVersion", QUANTRA_IPC_PROTOCOL_VERSION}
        };
    });

    // ---------- system ----------

    app.ipc().register_internal_handler("quantra:os_info", [](const json&, std::shared_ptr<IWebView>) -> json {
        return platform::os_info();
    });

    app.ipc().register_internal_handler("quantra:paths", [](const json&, std::shared_ptr<IWebView>) -> json {
        return platform::system_paths();
    });

    app.ipc().register_internal_handler("quantra:shell_open", [](const json& args, std::shared_ptr<IWebView>) -> json {
        std::string target = args.value("target", "");
        if (target.empty()) err("shell_open requires 'target'");
        std::string e;
        if (!platform::shell_open(target, e)) err(e);
        return true;
    });

    app.ipc().register_internal_handler("quantra:clipboard_read", [](const json&, std::shared_ptr<IWebView>) -> json {
        return {{"text", platform::clipboard_read_text()}};
    });

    app.ipc().register_internal_handler("quantra:clipboard_write", [](const json& args, std::shared_ptr<IWebView>) -> json {
        std::string e;
        if (!platform::clipboard_write_text(args.value("text", ""), e)) err(e);
        return true;
    });

    // ---------- dialogs ----------

    app.ipc().register_internal_handler("quantra:dialog_open", [&app](const json& args, std::shared_ptr<IWebView> wv) -> json {
        return platform::dialog_open_file(window_handle(app, wv), args);
    });
    app.ipc().register_internal_handler("quantra:dialog_save", [&app](const json& args, std::shared_ptr<IWebView> wv) -> json {
        return platform::dialog_save_file(window_handle(app, wv), args);
    });
    app.ipc().register_internal_handler("quantra:dialog_pick_folder", [&app](const json& args, std::shared_ptr<IWebView> wv) -> json {
        return platform::dialog_pick_folder(window_handle(app, wv), args);
    });

    // ---------- fs (allowlist-gated) ----------

    auto fs_opts = [&app](std::shared_ptr<IWebView> wv) { return app.options_for(wv.get()); };

    app.ipc().register_internal_handler("quantra:fs_read", [fs_opts](const json& args, std::shared_ptr<IWebView> wv) -> json {
        auto p = resolve_fs_path(args.value("path", ""), fs_opts(wv));
        if (!p) err("fs access denied — path not in fsAllowlist");
        std::ifstream f(*p, std::ios::binary);
        if (!f) err("Cannot open file: " + p->string());
        std::ostringstream ss; ss << f.rdbuf();
        return {{"content", ss.str()}};
    });

    app.ipc().register_internal_handler("quantra:fs_read_binary", [fs_opts](const json& args, std::shared_ptr<IWebView> wv) -> json {
        auto p = resolve_fs_path(args.value("path", ""), fs_opts(wv));
        if (!p) err("fs access denied — path not in fsAllowlist");
        std::ifstream f(*p, std::ios::binary);
        if (!f) err("Cannot open file: " + p->string());
        std::ostringstream ss; ss << f.rdbuf();
        return {{"base64", b64_encode(ss.str())}};
    });

    app.ipc().register_internal_handler("quantra:fs_write", [fs_opts](const json& args, std::shared_ptr<IWebView> wv) -> json {
        auto p = resolve_fs_path(args.value("path", ""), fs_opts(wv));
        if (!p) err("fs access denied — path not in fsAllowlist");
        auto mode = std::ios::binary | (args.value("append", false) ? std::ios::app : std::ios::trunc);
        std::ofstream f(*p, mode);
        if (!f) err("Cannot write file: " + p->string());
        f << args.value("content", "");
        return true;
    });

    app.ipc().register_internal_handler("quantra:fs_write_binary", [fs_opts](const json& args, std::shared_ptr<IWebView> wv) -> json {
        auto p = resolve_fs_path(args.value("path", ""), fs_opts(wv));
        if (!p) err("fs access denied — path not in fsAllowlist");
        std::ofstream f(*p, std::ios::binary | std::ios::trunc);
        if (!f) err("Cannot write file: " + p->string());
        f << b64_decode(args.value("base64", ""));
        return true;
    });

    app.ipc().register_internal_handler("quantra:fs_readdir", [fs_opts](const json& args, std::shared_ptr<IWebView> wv) -> json {
        auto p = resolve_fs_path(args.value("path", ""), fs_opts(wv));
        if (!p) err("fs access denied — path not in fsAllowlist");
        json entries = json::array();
        for (const auto& e : std::filesystem::directory_iterator(*p)) {
            entries.push_back({
                {"name", e.path().filename().string()},
                {"path", e.path().string()},
                {"isDir", e.is_directory()},
                {"size", e.is_regular_file() ? static_cast<int64_t>(e.file_size()) : 0}
            });
        }
        return {{"entries", entries}};
    });

    app.ipc().register_internal_handler("quantra:fs_mkdir", [fs_opts](const json& args, std::shared_ptr<IWebView> wv) -> json {
        auto p = resolve_fs_path(args.value("path", ""), fs_opts(wv));
        if (!p) err("fs access denied — path not in fsAllowlist");
        std::filesystem::create_directories(*p);
        return true;
    });

    app.ipc().register_internal_handler("quantra:fs_remove", [fs_opts](const json& args, std::shared_ptr<IWebView> wv) -> json {
        auto p = resolve_fs_path(args.value("path", ""), fs_opts(wv));
        if (!p) err("fs access denied — path not in fsAllowlist");
        std::error_code ec;
        std::filesystem::remove_all(*p, ec);
        if (ec) err(ec.message());
        return true;
    });

    app.ipc().register_internal_handler("quantra:fs_exists", [fs_opts](const json& args, std::shared_ptr<IWebView> wv) -> json {
        auto p = resolve_fs_path(args.value("path", ""), fs_opts(wv));
        if (!p) return {{"exists", false}};
        return {{"exists", std::filesystem::exists(*p)}};
    });

    app.ipc().register_internal_handler("quantra:fs_stat", [fs_opts](const json& args, std::shared_ptr<IWebView> wv) -> json {
        auto p = resolve_fs_path(args.value("path", ""), fs_opts(wv));
        if (!p) err("fs access denied — path not in fsAllowlist");
        if (!std::filesystem::exists(*p)) err("Path does not exist: " + p->string());
        return {
            {"isDir", std::filesystem::is_directory(*p)},
            {"size", std::filesystem::is_regular_file(*p) ? static_cast<int64_t>(std::filesystem::file_size(*p)) : 0}
        };
    });

    // ---------- eval (async) ----------

    app.ipc().register_internal_async_handler("quantra:eval", [](const json& args, std::shared_ptr<IWebView> wv,
                                                          InvokeResolveCallback resolve, InvokeRejectCallback reject) {
        wv->eval_js(args.value("script", ""), [resolve](const std::string& result) {
            json parsed = nullptr;
            try { parsed = json::parse(result); } catch (...) { parsed = result; }
            resolve(parsed);
        });
    });
}

} // namespace quantra
