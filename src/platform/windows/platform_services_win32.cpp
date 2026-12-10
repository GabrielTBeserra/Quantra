#ifdef _WIN32

#include <quantra/platform_services.hpp>
#include <quantra/logger.hpp>
#include <windows.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <wrl.h>
#include <filesystem>
#include <vector>
#include <array>

namespace quantra::platform {

namespace {

std::wstring to_wide(const std::string& str) {
    if (str.empty()) return L"";
    int size = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
    std::wstring result(size, 0);
    MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, &result[0], size);
    if (!result.empty() && result.back() == L'\0') result.pop_back();
    return result;
}

std::string to_utf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string result(size, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &result[0], size, nullptr, nullptr);
    if (!result.empty() && result.back() == L'\0') result.pop_back();
    return result;
}

std::string env_path(const wchar_t* name) {
    wchar_t buf[MAX_PATH * 4];
    DWORD n = GetEnvironmentVariableW(name, buf, static_cast<DWORD>(std::size(buf)));
    return n ? to_utf8(std::wstring(buf, n)) : "";
}

std::string known_folder(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    std::string out;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) && p) {
        out = to_utf8(p);
        CoTaskMemFree(p);
    }
    return out;
}

std::string exe_dir() {
    wchar_t buf[MAX_PATH];
    if (GetModuleFileNameW(nullptr, buf, MAX_PATH)) {
        return std::filesystem::path(buf).parent_path().string();
    }
    return "";
}

// Build COMDLG_FILTERSPEC vector from json filters: [{name, extensions:[..]}]
struct FilterStorage {
    std::vector<std::wstring> names;
    std::vector<std::wstring> specs;
    std::vector<COMDLG_FILTERSPEC> out;
};

FilterStorage build_filters(const json& opts) {
    FilterStorage fs;
    for (const auto& f : opts.value("filters", json::array())) {
        std::string name = f.value("name", "Files");
        std::wstring spec;
        for (const auto& ext : f.value("extensions", json::array())) {
            std::string e = ext.get<std::string>();
            if (!e.empty() && e[0] == '.') e = e.substr(1);
            if (!spec.empty()) spec += L';';
            spec += L"*." + to_wide(e);
        }
        if (spec.empty()) spec = L"*.*";
        fs.names.push_back(to_wide(name));
        fs.specs.push_back(spec);
        fs.out.push_back({fs.names.back().c_str(), fs.specs.back().c_str()});
    }
    return fs;
}

std::string item_path(IShellItem* item) {
    PWSTR p = nullptr;
    std::string out;
    if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) {
        out = to_utf8(p);
        CoTaskMemFree(p);
    }
    return out;
}

struct ComInit {
    ComInit() { CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); }
    ~ComInit() { CoUninitialize(); }
};

} // namespace

std::string os_name() { return "windows"; }

json os_info() {
    SYSTEM_INFO si;
    GetNativeSystemInfo(&si);
    std::string arch = "unknown";
    switch (si.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_AMD64: arch = "x64"; break;
        case PROCESSOR_ARCHITECTURE_ARM64: arch = "arm64"; break;
        case PROCESSOR_ARCHITECTURE_INTEL: arch = "x86"; break;
        case PROCESSOR_ARCHITECTURE_ARM: arch = "arm"; break;
    }
    wchar_t host[MAX_COMPUTERNAME_LENGTH + 1];
    DWORD host_size = std::size(host);
    GetComputerNameW(host, &host_size);
    MEMORYSTATUSEX mem{sizeof(mem)};
    GlobalMemoryStatusEx(&mem);
    return {
        {"platform", "windows"},
        {"arch", arch},
        {"hostname", to_utf8(host)},
        {"cpuCount", static_cast<int>(si.dwNumberOfProcessors)},
        {"totalMemoryMB", static_cast<int64_t>(mem.ullTotalPhys / (1024 * 1024))}
    };
}

json system_paths() {
    return {
        {"appData", known_folder(FOLDERID_RoamingAppData)},
        {"localAppData", known_folder(FOLDERID_LocalAppData)},
        {"home", known_folder(FOLDERID_Profile)},
        {"temp", env_path(L"TEMP")},
        {"desktop", known_folder(FOLDERID_Desktop)},
        {"documents", known_folder(FOLDERID_Documents)},
        {"downloads", known_folder(FOLDERID_Downloads)},
        {"exeDir", exe_dir()},
        {"cwd", std::filesystem::current_path().string()}
    };
}

std::string expand_path(const std::string& spec) {
    if (spec.empty()) return spec;
    static const std::pair<std::string, std::string> aliases[] = {
        {"$APPDATA", ""}, {"$LOCALAPPDATA", ""}, {"$HOME", ""}, {"$TEMP", ""},
        {"$CWD", ""}, {"$EXE_DIR", ""}, {"$DESKTOP", ""}, {"$DOCUMENTS", ""}, {"$DOWNLOADS", ""}
    };
    for (auto& [alias, _] : aliases) {
        if (spec.rfind(alias, 0) == 0) {
            std::string base;
            if (alias == "$APPDATA") base = known_folder(FOLDERID_RoamingAppData);
            else if (alias == "$LOCALAPPDATA") base = known_folder(FOLDERID_LocalAppData);
            else if (alias == "$HOME") base = known_folder(FOLDERID_Profile);
            else if (alias == "$TEMP") base = env_path(L"TEMP");
            else if (alias == "$CWD") base = std::filesystem::current_path().string();
            else if (alias == "$EXE_DIR") base = exe_dir();
            else if (alias == "$DESKTOP") base = known_folder(FOLDERID_Desktop);
            else if (alias == "$DOCUMENTS") base = known_folder(FOLDERID_Documents);
            else if (alias == "$DOWNLOADS") base = known_folder(FOLDERID_Downloads);
            if (base.empty()) return "";
            std::string rest = spec.substr(alias.size());
            if (!rest.empty() && rest[0] != '/' && rest[0] != '\\') rest = "/" + rest;
            return base + rest;
        }
    }
    return spec;
}

bool shell_open(const std::string& target, std::string& err) {
    std::wstring w = to_wide(target);
    HINSTANCE r = ShellExecuteW(nullptr, L"open", w.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR>(r) <= 32) {
        err = "ShellExecute failed (code " + std::to_string(reinterpret_cast<INT_PTR>(r)) + ")";
        return false;
    }
    return true;
}

std::string clipboard_read_text() {
    if (!OpenClipboard(nullptr)) return "";
    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    std::string out;
    if (h) {
        wchar_t* data = static_cast<wchar_t*>(GlobalLock(h));
        if (data) {
            out = to_utf8(data);
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
    return out;
}

bool clipboard_write_text(const std::string& text, std::string& err) {
    std::wstring w = to_wide(text);
    if (!OpenClipboard(nullptr)) {
        err = "OpenClipboard failed";
        return false;
    }
    EmptyClipboard();
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (w.size() + 1) * sizeof(wchar_t));
    if (!h) {
        CloseClipboard();
        err = "GlobalAlloc failed";
        return false;
    }
    wchar_t* buf = static_cast<wchar_t*>(GlobalLock(h));
    memcpy(buf, w.c_str(), (w.size() + 1) * sizeof(wchar_t));
    GlobalUnlock(h);
    if (!SetClipboardData(CF_UNICODETEXT, h)) {
        GlobalFree(h);
        CloseClipboard();
        err = "SetClipboardData failed";
        return false;
    }
    CloseClipboard();
    return true;
}

json dialog_open_file(void* parent, const json& opts) {
    ComInit com;
    Microsoft::WRL::ComPtr<IFileOpenDialog> dlg;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL,
                              IID_PPV_ARGS(&dlg)))) {
        return {{"cancelled", true}};
    }
    dlg->SetTitle(to_wide(opts.value("title", "Open")).c_str());
    DWORD flags = 0;
    dlg->GetOptions(&flags);
    if (opts.value("multiple", false)) flags |= FOS_ALLOWMULTISELECT;
    dlg->SetOptions(flags | FOS_FORCEFILESYSTEM);

    FilterStorage fs = build_filters(opts);
    if (!fs.out.empty()) dlg->SetFileTypes(static_cast<UINT>(fs.out.size()), fs.out.data());

    if (FAILED(dlg->Show(static_cast<HWND>(parent)))) {
        return {{"cancelled", true}};
    }
    json paths = json::array();
    Microsoft::WRL::ComPtr<IShellItemArray> items;
    if (SUCCEEDED(dlg->GetResults(&items)) && items) {
        DWORD count = 0;
        items->GetCount(&count);
        for (DWORD i = 0; i < count; i++) {
            Microsoft::WRL::ComPtr<IShellItem> item;
            if (SUCCEEDED(items->GetItemAt(i, &item)) && item) {
                paths.push_back(item_path(item.Get()));
            }
        }
    }
    return {{"cancelled", false}, {"paths", paths}};
}

json dialog_save_file(void* parent, const json& opts) {
    ComInit com;
    Microsoft::WRL::ComPtr<IFileSaveDialog> dlg;
    if (FAILED(CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_ALL,
                              IID_PPV_ARGS(&dlg)))) {
        return {{"cancelled", true}};
    }
    dlg->SetTitle(to_wide(opts.value("title", "Save")).c_str());
    std::string def = opts.value("defaultPath", "");
    if (!def.empty()) dlg->SetFileName(to_wide(def).c_str());

    FilterStorage fs = build_filters(opts);
    if (!fs.out.empty()) dlg->SetFileTypes(static_cast<UINT>(fs.out.size()), fs.out.data());

    if (FAILED(dlg->Show(static_cast<HWND>(parent)))) {
        return {{"cancelled", true}};
    }
    Microsoft::WRL::ComPtr<IShellItem> item;
    if (FAILED(dlg->GetResult(&item)) || !item) {
        return {{"cancelled", true}};
    }
    return {{"cancelled", false}, {"path", item_path(item.Get())}};
}

json dialog_pick_folder(void* parent, const json& opts) {
    ComInit com;
    Microsoft::WRL::ComPtr<IFileOpenDialog> dlg;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_ALL,
                              IID_PPV_ARGS(&dlg)))) {
        return {{"cancelled", true}};
    }
    dlg->SetTitle(to_wide(opts.value("title", "Select Folder")).c_str());
    DWORD flags = 0;
    dlg->GetOptions(&flags);
    dlg->SetOptions(flags | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);

    if (FAILED(dlg->Show(static_cast<HWND>(parent)))) {
        return {{"cancelled", true}};
    }
    Microsoft::WRL::ComPtr<IShellItem> item;
    if (FAILED(dlg->GetResult(&item)) || !item) {
        return {{"cancelled", true}};
    }
    return {{"cancelled", false}, {"path", item_path(item.Get())}};
}

std::string context_menu(void* parent, const json& items, int x, int y) {
    if (!items.is_array() || items.empty()) return "";
    HMENU menu = CreatePopupMenu();
    if (!menu) return "";

    std::vector<std::string> ids;
    UINT cmd_base = 1;
    for (const auto& item : items) {
        std::string label = item.value("label", item.value("id", ""));
        std::string id = item.value("id", label);
        UINT flags = MF_STRING;
        if (item.value("enabled", true) == false) flags |= MF_GRAYED;
        if (item.value("type", "") == "separator") {
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
            continue;
        }
        UINT cmd = cmd_base + static_cast<UINT>(ids.size());
        AppendMenuW(menu, flags, cmd, to_wide(label).c_str());
        ids.push_back(id);
    }
    if (ids.empty()) {
        DestroyMenu(menu);
        return "";
    }

    HWND hwnd = static_cast<HWND>(parent);
    if (x < 0 || y < 0) {
        POINT pt;
        GetCursorPos(&pt);
        x = pt.x;
        y = pt.y;
    }
    SetForegroundWindow(hwnd);
    UINT cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY, x, y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (cmd >= cmd_base && cmd - cmd_base < ids.size()) {
        return ids[cmd - cmd_base];
    }
    return "";
}

// ---------- single instance ----------

static HANDLE g_single_instance_mutex = nullptr;
static const wchar_t* SINGLE_INSTANCE_CLASS = L"QuantraWindowClass";

bool acquire_single_instance(const std::string& app_name) {
    std::wstring name = L"Local\\Quantra." + to_wide(app_name);
    SetLastError(0);
    HANDLE m = CreateMutexW(nullptr, TRUE, name.c_str());
    if (!m) return false;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(m);
        // Focus existing window (all Quantra windows share the class name)
        HWND existing = FindWindowW(SINGLE_INSTANCE_CLASS, nullptr);
        if (existing) {
            ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        return false;
    }
    g_single_instance_mutex = m;
    return true;
}

void release_single_instance() {
    if (g_single_instance_mutex) {
        ReleaseMutex(g_single_instance_mutex);
        CloseHandle(g_single_instance_mutex);
        g_single_instance_mutex = nullptr;
    }
}

} // namespace quantra::platform

#endif // _WIN32
