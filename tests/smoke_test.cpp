// Smoke test for Quantra core IPC — no UI, uses a fake webview.
#include <quantra/ipc.hpp>
#include <quantra/thread_pool.hpp>
#include <quantra/event.hpp>
#include <quantra/webview.hpp>
#include <iostream>
#include <cassert>
#include <atomic>
#include <thread>
#include <chrono>

using namespace quantra;

class FakeWebView : public IWebView {
public:
    void navigate(const std::string&) override {}
    void eval_js(const std::string&, std::function<void(const std::string&)> cb = nullptr) override {
        if (cb) cb("\"ok\"");
    }
    void post_message(const std::string& json_str) override { posted.push_back(json_str); }
    void set_virtual_host_folder(const std::string&, const std::string&) override {}
    void set_message_handler(std::function<void(const std::string&)>) override {}
    void* get_native_view() override { return nullptr; }

    std::vector<std::string> posted;
};

static int failures = 0;
static void check(bool cond, const char* what) {
    if (cond) {
        std::cout << "  PASS  " << what << "\n";
    } else {
        std::cout << "  FAIL  " << what << "\n";
        failures++;
    }
}

int main() {
    ThreadPool pool(2);
    EventBus bus;
    IPCDispatcher ipc(pool, bus);
    auto wv = std::make_shared<FakeWebView>();

    ipc.register_handler("greet", [](const json& args) -> json {
        return {{"msg", "hi " + args.value("name", std::string("?"))}};
    });

    // 1. sync invoke dispatches and posts a response
    ipc.handle_message(R"({"type":"invoke","cmd":"greet","callbackId":1,"payload":{"name":"x"}})", wv);
    // sync handlers run on the pool — wait for the response
    for (int i = 0; i < 100 && wv->posted.empty(); i++) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    check(!wv->posted.empty(), "sync handler posts response");
    if (!wv->posted.empty()) {
        auto resp = json::parse(wv->posted[0]);
        check(resp["status"] == "ok" && resp["payload"]["msg"] == "hi x", "response payload correct");
    }

    // 2. unknown command -> structured error
    wv->posted.clear();
    ipc.handle_message(R"({"type":"invoke","cmd":"nope","callbackId":2,"payload":{}})", wv);
    check(!wv->posted.empty(), "unknown command replies");
    if (!wv->posted.empty()) {
        auto resp = json::parse(wv->posted[0]);
        check(resp["status"] == "error" && resp["error"]["code"] == "NOT_FOUND", "error has code NOT_FOUND");
    }

    // 3. malformed JSON -> parse error reply
    wv->posted.clear();
    ipc.handle_message("{not json", wv);
    check(!wv->posted.empty(), "parse error replies");
    if (!wv->posted.empty()) {
        auto resp = json::parse(wv->posted[0]);
        check(resp["status"] == "error" && resp["error"]["code"] == "PARSE_ERROR", "error has code PARSE_ERROR");
    }

    // 4. JS-originated events relay back to webview (target-aware: 0 = broadcast)
    //    The relay simulates App::emit — bus emit + webview post — exactly once.
    wv->posted.clear();
    std::atomic<int> bus_fires{0};
    bus.listen("ping", [&bus_fires](const json&) { bus_fires++; });
    ipc.set_event_relay([&ipc, &bus, wv](const std::string& ev, const json& p, uint64_t target) {
        bus.emit(ev, p);
        if (target == 0) ipc.emit_to_webview(ev, p, wv);
    });
    ipc.handle_message(R"({"type":"event","event":"ping","payload":{"v":1}})", wv);
    check(!wv->posted.empty(), "event relayed back to webview");
    if (!wv->posted.empty()) {
        auto resp = json::parse(wv->posted[0]);
        check(resp["type"] == "event" && resp["event"] == "ping", "relayed event shape correct");
    }

    // 5. event bus listeners fire exactly once per send (A1 regression) + exceptions don't propagate
    bus.listen("ping", [](const json&) { throw std::runtime_error("boom"); }); // must not kill emit
    int before = bus_fires.load();
    ipc.handle_message(R"({"type":"event","event":"ping","payload":{}})", wv);
    check(bus_fires.load() - before == 1, "native event listener fired exactly once (no double-emit)");
    check(true, "throwing listener did not propagate");

    // 5b. targeted events (target != 0) still hit the bus but not broadcast webviews
    wv->posted.clear();
    before = bus_fires.load();
    ipc.handle_message(R"({"type":"event","event":"ping","target":42,"payload":{}})", wv);
    check(bus_fires.load() - before == 1, "targeted event still fired native listener");
    check(wv->posted.empty(), "targeted event not broadcast to webview");

    // 6. async handler resolve + double-resolve guard
    wv->posted.clear();
    ipc.register_async_handler("slow", [](const json&, auto resolve, auto reject) {
        resolve({{"done", true}});
        resolve({{"done", false}}); // second resolve must be dropped
    });
    ipc.handle_message(R"({"type":"invoke","cmd":"slow","callbackId":3,"payload":{}})", wv);
    for (int i = 0; i < 100 && wv->posted.empty(); i++) std::this_thread::sleep_for(std::chrono::milliseconds(10));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    check(wv->posted.size() == 1, "async double-resolve dropped");

    // 7. client script exists and has protocol version
    auto script = IPCDispatcher::get_client_script();
    check(script.find("protocolVersion") != std::string::npos, "client script has protocolVersion");
    check(script.find("TIMEOUT") != std::string::npos, "client script has invoke timeout");

    std::cout << (failures == 0 ? "\nAll smoke tests passed.\n" : "\nFAILURES detected.\n");
    return failures;
}
