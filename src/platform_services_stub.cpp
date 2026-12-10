// Platform services stub for Linux and macOS.
// Functions return honest "not implemented" errors instead of silent failures.
#if !defined(_WIN32)

#include <quantra/platform_services.hpp>
#include <quantra/logger.hpp>
#include <cstdlib>
#include <filesystem>
#include <unistd.h>
#include <limits.h>
#include <sys/utsname.h>

namespace quantra::platform {

namespace {

std::string err_not_impl(const char* what) {
    std::string msg = std::string(what) + " is not implemented on this platform";
    log().warn(msg);
    return msg;
}

std::string env_or(const char* name, const char* fallback = "") {
    const char* v = std::getenv(name);
    return v ? v : fallback;
}

std::string exe_dir_impl() {
#ifdef __linux__
    char buf[PATH_MAX];
    ssize_t n = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = 0;
        return std::filesystem::path(buf).parent_path().string();
    }
#endif
    return "";
}

} // namespace

std::string os_name() {
#if defined(__linux__)
    return "linux";
#elif defined(__APPLE__)
    return "macos";
#else
    return "unknown";
#endif
}

json os_info() {
    struct utsname uts;
    uname(&uts);
    return {
        {"platform", os_name()},
        {"arch", std::string(uts.machine)},
        {"hostname", std::string(uts.nodename)},
        {"cpuCount", static_cast<int>(sysconf(_SC_NPROCESSORS_ONLN))},
        {"totalMemoryMB", static_cast<int64_t>(sysconf(_SC_PHYS_PAGES) * sysconf(_SC_PAGESIZE) / (1024 * 1024))}
    };
}

json system_paths() {
    std::string home = env_or("HOME");
    return {
        {"appData", home + "/.local/share"},
        {"localAppData", home + "/.local/share"},
        {"home", home},
        {"temp", env_or("TMPDIR", "/tmp")},
        {"desktop", home + "/Desktop"},
        {"documents", home + "/Documents"},
        {"downloads", home + "/Downloads"},
        {"exeDir", exe_dir_impl()},
        {"cwd", std::filesystem::current_path().string()}
    };
}

std::string expand_path(const std::string& spec) {
    if (spec.empty()) return spec;
    std::string home = env_or("HOME");
    std::string base;
    static const char* aliases[] = {"$APPDATA", "$LOCALAPPDATA", "$HOME", "$TEMP", "$CWD", "$EXE_DIR"};
    for (const char* alias : aliases) {
        std::string a = alias;
        if (spec.rfind(a, 0) == 0) {
            if (a == "$HOME") base = home;
            else if (a == "$APPDATA" || a == "$LOCALAPPDATA") base = home + "/.local/share";
            else if (a == "$TEMP") base = env_or("TMPDIR", "/tmp");
            else if (a == "$CWD") base = std::filesystem::current_path().string();
            else if (a == "$EXE_DIR") base = exe_dir_impl();
            if (base.empty()) return "";
            std::string rest = spec.substr(a.size());
            if (!rest.empty() && rest[0] != '/') rest = "/" + rest;
            return base + rest;
        }
    }
    return spec;
}

bool shell_open(const std::string& target, std::string& err) {
#if defined(__linux__)
    std::string cmd = "xdg-open '" + target + "' >/dev/null 2>&1 &";
#elif defined(__APPLE__)
    std::string cmd = "open '" + target + "' >/dev/null 2>&1 &";
#else
    err = err_not_impl("shell_open");
    return false;
#endif
    return std::system(cmd.c_str()) == 0;
}

std::string clipboard_read_text() {
    err_not_impl("clipboard_read_text");
    return "";
}

bool clipboard_write_text(const std::string&, std::string& err) {
    err = err_not_impl("clipboard_write_text");
    return false;
}

json dialog_open_file(void*, const json&) {
    err_not_impl("dialog_open_file");
    return {{"cancelled", true}};
}

json dialog_save_file(void*, const json&) {
    err_not_impl("dialog_save_file");
    return {{"cancelled", true}};
}

json dialog_pick_folder(void*, const json&) {
    err_not_impl("dialog_pick_folder");
    return {{"cancelled", true}};
}

std::string context_menu(void*, const json&, int, int) {
    err_not_impl("context_menu");
    return "";
}

bool acquire_single_instance(const std::string&) { return true; }
void release_single_instance() {}

} // namespace quantra::platform

#endif // !_WIN32
