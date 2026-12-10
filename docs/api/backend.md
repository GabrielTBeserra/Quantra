# C++20 Backend API Reference

Quantra provides an idiomatic modern C++20 API designed for clarity, safety, and performance.

---

## Include Header

```cpp
#include <quantra/app.hpp>
```

---

## Class: `quantra::App`

The main application class managing the window lifecycle, event loop, thread pool, and IPC command dispatching.

### `App::App()`
Initializes the application instance, allocates the worker thread pool, and prepares the event bus.

---

### `void App::handle(const std::string& cmd, CommandHandler handler)`
Registers a synchronous command handler.

```cpp
app.handle("get_info", [](const quantra::json& args) -> quantra::json {
    return {
        {"version", "1.0.0"},
        {"os", "Windows"}
    };
});
```

---

### `void App::handle_async(const std::string& cmd, AsyncCommandHandler handler)`
Registers an asynchronous command handler that automatically runs on background worker threads.

```cpp
app.handle_async("fetch_remote_data", [](const quantra::json& args, auto resolve, auto reject) {
    try {
        std::string result = perform_heavy_download();
        resolve({ {"data", result} });
    } catch (const std::exception& e) {
        reject(e.what());
    }
});
```

---

### `void App::emit(const std::string& event, const quantra::json& payload)`
Emits a global event to all open WebViews and internal C++ listeners.

```cpp
app.emit("download_progress", {
    {"percent", 75},
    {"speed", "12MB/s"}
});
```

---

### `std::shared_ptr<IWindow> App::create_window(const WindowOptions& options)`
Creates and displays a new native desktop window with the specified options.

```cpp
quantra::WindowOptions options;
options.title = "Custom Window";
options.width = 800;
options.height = 600;
options.dist_path = "dist";

auto window = app.create_window(options);
```

---

### `std::shared_ptr<IWindow> App::create_window_from_config(const std::string& config_file = "quantra.config.json")`
Loads window settings from `quantra.config.json` and creates the window.

```cpp
auto window = app.create_window_from_config("quantra.config.json");
```

---

### `int App::run()`
Enters the native operating system message pump (Win32 message loop, GTK main loop, Cocoa run loop). Returns the application exit code when all windows are closed.

```cpp
return app.run();
```

---

### `void App::quit(int exit_code = 0)`
Requests application termination and breaks the message loop.

---

## Struct: `quantra::WindowOptions`

```cpp
quantra::WindowOptions opt;
opt.app_name        = "my-app";       // user-data folder + single-instance key
opt.title           = "My App";
opt.width           = 1024;
opt.height          = 768;
opt.resizable       = true;
opt.frameless       = false;
opt.fullscreen      = false;
opt.dev_tools       = true;
opt.single_instance = false;
opt.zoom_factor     = 1.0;
opt.icon_path       = "assets/app.ico";
opt.dev_url         = "http://localhost:5173";
opt.dist_path       = "dist";
opt.custom_scheme_host = "app.localhost";
opt.allowed_origins = { "https://cdn.example.com" };
opt.fs_allowlist    = { "$APPDATA/my-app", "$HOME/Documents" };
opt.menu            = json::parse(R"([{"label":"File","submenu":[{"id":"quit","label":"Quit"}]}])");
```

- `fs_allowlist` gates every `quantra:fs_*` IPC command — empty means fs is disabled for that window. Aliases: `$APPDATA`, `$LOCALAPPDATA`, `$HOME`, `$TEMP`, `$CWD`, `$EXE_DIR`, `$DESKTOP`, `$DOCUMENTS`, `$DOWNLOADS`.
- `allowed_origins` extends the IPC origin check beyond `dev_url`/`custom_scheme_host`/`url`.

---

## Class: `quantra::IWindow`

Handle returned by `create_window` / `create_window_from_config`.

```cpp
window->show(); window->hide(); window->close();
window->set_title("Title");
window->set_size(1280, 800);
window->set_fullscreen(true);
window->minimize(); window->maximize(); window->focus(); window->center();
bool m = window->is_maximized();
auto pos  = window->get_position(); // {"x":..,"y":..}
auto size = window->get_size();     // {"width":..,"height":..}
window->start_drag();               // frameless drag
window->set_zoom(1.25);

// Lifecycle + events
window->set_on_closed([] { /* window closed */ });
window->set_window_event_callback([](const std::string& event, const quantra::json& data) {
    // "focus", "blur", "close-requested", "resized", ...
});

// Tray / notifications / menus
window->set_tray("assets/tray.ico", "My App");
window->remove_tray();
window->notify("Title", "Body");
window->set_menu(menu_json);
window->set_menu_event_callback([](const std::string& item_id) { /* menu click */ });
```

The last window closing quits the app; intermediate windows closing only destroy that window (multi-window support).

---

## Logging

```cpp
#include <quantra/logger.hpp>
quantra::log::info("starting");   // also: quantra::log::warn / error
```

---

## Version

```cpp
#include <quantra/version.hpp>
std::string v = QUANTRA_VERSION;    // e.g. "0.2.0"
```
