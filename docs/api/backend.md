# C++20 Backend API Reference

Velox provides an idiomatic modern C++20 API designed for clarity, safety, and performance.

---

## Include Header

```cpp
#include <velox/app.hpp>
```

---

## Class: `velox::App`

The main application class managing the window lifecycle, event loop, thread pool, and IPC command dispatching.

### `App::App()`
Initializes the application instance, allocates the worker thread pool, and prepares the event bus.

---

### `void App::handle(const std::string& cmd, CommandHandler handler)`
Registers a synchronous command handler.

```cpp
app.handle("get_info", [](const velox::json& args) -> velox::json {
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
app.handle_async("fetch_remote_data", [](const velox::json& args, auto resolve, auto reject) {
    try {
        std::string result = perform_heavy_download();
        resolve({ {"data", result} });
    } catch (const std::exception& e) {
        reject(e.what());
    }
});
```

---

### `void App::emit(const std::string& event, const velox::json& payload)`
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
velox::WindowOptions options;
options.title = "Custom Window";
options.width = 800;
options.height = 600;
options.dist_path = "dist";

auto window = app.create_window(options);
```

---

### `std::shared_ptr<IWindow> App::create_window_from_config(const std::string& config_file = "velox.config.json")`
Loads window settings from `velox.config.json` and creates the window.

```cpp
auto window = app.create_window_from_config("velox.config.json");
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
