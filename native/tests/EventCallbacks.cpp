#include "falcon/Plugin.hpp"
#include "falcon/ServerEvents.hpp"

#include <memory>
#include <stdexcept>
#include <thread>
#include <unordered_map>

namespace {
    struct Listener {
        FalconEventHandler handler;
        void *userData;
    };

    std::unordered_map<uint64_t, Listener> listeners;
    uint64_t nextId = 1;
    bool rejectSubscription = false;
    bool failLoad = false;
    bool ranEnable = false;
    bool ranDisable = false;
    FalconServiceHandler service = nullptr;
    void *serviceData = nullptr;

    void require(bool condition, const char *message) {
        if (!condition)
            throw std::runtime_error(message);
    }

    uint64_t subscribe(FalconEventHandler handler, void *userData) {
        if (rejectSubscription)
            return 0;
        const uint64_t id = nextId++;
        listeners.emplace(id, Listener{handler, userData});
        return id;
    }

    class TestPlugin : public falcon::Plugin {
        void onLoad() override {
            events().on<falcon::ServerTickEvent>([](falcon::ServerTickEvent &) {});
            if (failLoad)
                throw std::runtime_error("load failed");
        }

        bool onEnable() override {
            ranEnable = true;
            return false;
        }

        void onDisable() override {
            ranDisable = true;
            throw std::runtime_error("disable failed");
        }
    };
}

int main() {
    FalconServerApi api{};
    api.size = sizeof(api);
    api.versionMajor = FALCON_API_VERSION_MAJOR;
    api.log = [](FalconPlugin *, FalconLogLevel, const char *) {};
    api.subscribe = [](FalconPlugin *, FalconEventType, FalconEventPriority, int, FalconEventHandler h, void *data) {
        return subscribe(h, data);
    };
    api.subscribeCustomEvent = [](FalconPlugin *, const char *, FalconEventPriority, int, FalconEventHandler h,
                                  void *data) { return subscribe(h, data); };
    api.unsubscribe = [](uint64_t id) { listeners.erase(id); };
    api.registerService = [](FalconPlugin *, const char *, FalconServiceHandler h, void *data) {
        service = h;
        serviceData = data;
        return 1;
    };
    api.unregisterService = [](FalconPlugin *, const char *) {
        service = nullptr;
        serviceData = nullptr;
    };

    FalconPluginCallbacks lifecycle{};
    auto *plugin = reinterpret_cast<FalconPlugin *>(&lifecycle);
    require(falcon::detail::entry<TestPlugin>(&api, plugin, &lifecycle) != 0, "could not initialize the test plugin");
    const falcon::Events events;
    const falcon::Services services;
    uint64_t id = 0;
    auto capture = std::make_shared<int>(17);
    const std::weak_ptr<int> weak = capture;
    int observed = 0;
    id = events.on<falcon::ServerTickEvent>([&, capture](falcon::ServerTickEvent &) {
        services.off(id);
        observed = *capture;
    });
    capture.reset();
    std::thread worker([&] { events.off(id); });
    worker.join();
    const Listener standard = listeners.at(id);
    standard.handler(nullptr, standard.userData);
    require(observed == 17 && listeners.count(id) == 0 && weak.expired(), "self-removal lost or leaked a callback");
    events.off(id);

    const uint64_t custom = services.on("test", [](falcon::CustomEvent &) {});
    events.off(custom);
    require(listeners.empty() && falcon::detail::gSubscriptions.empty(), "cross-removal left a custom listener");

    rejectSubscription = true;
    const uint64_t rejected = services.on("test", [](falcon::CustomEvent &) {});
    require(rejected == 0 && falcon::detail::gSubscriptions.empty(), "rejected subscription was retained");
    rejectSubscription = false;

    require(services.provide("test", [&](const std::string &request) {
        if (request == "inner")
            return std::string("inner reply");
        const auto nested = service;
        observed = std::string(nested("inner", serviceData)) == "inner reply" ? 1 : 0;
        services.withdraw("test");
        return std::string("done");
    }), "service was rejected");
    const auto serve = service;
    require(std::string(serve("", serviceData)) == "done" && observed == 1 && service == nullptr
            && falcon::detail::gServices.empty(), "withdrawing a running service broke its reply");

    falcon::ProxyLogin read;
    require(services.readProxyLogins([&read](const falcon::ProxyLogin &login) -> std::optional<falcon::ProxyPlayer> {
        read = login;
        if (login.clientData == "{}")
            return std::nullopt;
        return falcon::ProxyPlayer{"203.0.113.7", login.tokenXuid};
    }), "the proxy reader was rejected");
    const auto ask = [](const char *request) { return std::string(service(request, serviceData)); };
    require(ask("2535\n{\"Ip\":\n1}") == "203.0.113.7\n2535" && read.tokenXuid == "2535"
            && read.clientData == "{\"Ip\":\n1}", "the login or the player was cut wrong");
    require(ask("\n[]") == "203.0.113.7\n" && read.tokenXuid.empty(), "a login without a token XUID was misread");
    require(ask("\n{}").empty() && ask("").empty(), "an unread login got a player");
    services.withdraw("falcon:proxy-login");

    failLoad = true;
    lifecycle.onLoad(lifecycle.userData);
    require(lifecycle.onEnable(lifecycle.userData) == 0 && !ranEnable, "onEnable ran after a failed onLoad");
    lifecycle.onDisable(lifecycle.userData);
    require(!ranDisable && falcon::detail::gSubscriptions.empty(), "failed load left SDK callbacks");
    listeners.clear();

    failLoad = false;
    lifecycle.onLoad(lifecycle.userData);
    require(lifecycle.onEnable(lifecycle.userData) == 0 && ranEnable, "onEnable failure was lost");
    lifecycle.onDisable(lifecycle.userData);
    require(ranDisable && falcon::detail::gSubscriptions.empty(), "throwing onDisable left SDK callbacks");
    listeners.clear();
    falcon::detail::gInstance.reset();
}
