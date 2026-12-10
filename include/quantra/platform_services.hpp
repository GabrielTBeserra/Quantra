#pragma once

#include <string>
#include <quantra/types.hpp>

namespace quantra::platform {

// "windows" | "linux" | "macos" | "unknown"
std::string os_name();

// {platform, arch, hostname, cpuCount, totalMemoryMB}
json os_info();

// {appData, temp, home, exeDir, cwd}
json system_paths();

// Expand $APPDATA/$HOME/$TEMP/$CWD/$EXE_DIR prefixes in a path spec.
std::string expand_path(const std::string& spec);

// Open a file/URL with the OS default handler. Returns false + sets err on failure.
bool shell_open(const std::string& target, std::string& err);

std::string clipboard_read_text();
bool clipboard_write_text(const std::string& text, std::string& err);

// parent is a native window handle (HWND on Windows, may be nullptr).
// Return {cancelled:true} or {paths:[...]} / {path:"..."}
json dialog_open_file(void* parent, const json& opts);
json dialog_save_file(void* parent, const json& opts);
json dialog_pick_folder(void* parent, const json& opts);

// Native context menu. items: [{id, label, enabled}]. Returns clicked item id
// or "" if dismissed. Blocks while the menu is open.
std::string context_menu(void* parent, const json& items, int x, int y);

// Single-instance enforcement. Returns false if another instance is already
// running (the existing window is focused before returning).
bool acquire_single_instance(const std::string& app_name);
void release_single_instance();

} // namespace quantra::platform
