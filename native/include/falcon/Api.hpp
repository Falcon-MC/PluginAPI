#pragma once

#include "falcon/falcon_api.h"

#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace falcon::detail {
    inline const FalconServerApi *gApi = nullptr;
    inline FalconPlugin *gPlugin = nullptr;
    inline std::thread::id gServerThread;

    inline const FalconServerApi &api() {
        return *gApi;
    }

    inline FalconPlugin *plugin() {
        return gPlugin;
    }

    // whether the server has that entry of the table: an older one gives a shorter table
    template<typename Entry>
    bool offers(Entry FalconServerApi::*entry) {
        const auto *end = reinterpret_cast<const char *>(&(gApi->*entry) + 1);
        return static_cast<uint32_t>(end - reinterpret_cast<const char *>(gApi)) <= gApi->size
               && gApi->*entry != nullptr;
    }

    inline std::string text(const char *value) {
        if (value == nullptr)
            return std::string();
        return std::string(value);
    }

    // null stays apart from an empty string
    inline std::optional<std::string> optionalText(const char *value) {
        if (value == nullptr)
            return std::nullopt;
        return std::string(value);
    }

    inline const char *nullable(const std::string &value) {
        if (value.empty())
            return nullptr;
        return value.c_str();
    }

    inline void reportException(const char *where) {
        if (gApi != nullptr && gPlugin != nullptr)
            gApi->log(gPlugin, FALCON_LOG_ERROR, where);
    }

    template<typename Function>
    void guarded(const char *where, Function &&function) {
        try {
            function();
        } catch (const std::exception &exception) {
            reportException(exception.what());
        } catch (...) {
            reportException(where);
        }
    }

    // for handlers the server keeps until the plugin is gone: commands and custom content
    template<typename T>
    T *keep(std::unique_ptr<T> value) {
        static std::vector<std::unique_ptr<T>> storage;
        storage.push_back(std::move(value));
        return storage.back().get();
    }

    // handlers a plugin can drop again, by subscription or task id and by service name; main thread only
    inline std::unordered_map<uint64_t, std::shared_ptr<void>> gSubscriptions;
    inline std::unordered_map<uint64_t, std::shared_ptr<void>> gTasks;
    inline std::unordered_map<std::string, std::shared_ptr<void>> gServices;

    // pin a running callback even if it removes or replaces its own registration
    template<typename Handler>
    struct Callback : std::enable_shared_from_this<Callback<Handler>> {
        explicit Callback(Handler handler) : mHandler(std::move(handler)) {}

        Handler mHandler;
    };

    inline bool onServerThread(const char *message) {
        if (std::this_thread::get_id() == gServerThread)
            return true;
        if (gApi != nullptr && gPlugin != nullptr)
            gApi->log(gPlugin, FALCON_LOG_WARNING, message);
        return false;
    }

    inline uint64_t rememberSubscription(uint64_t id, const std::shared_ptr<void> &handler) {
        if (id == 0)
            return 0;
        try {
            gSubscriptions.emplace(id, handler);
        } catch (...) {
            api().unsubscribe(id);
            throw;
        }
        return id;
    }

    inline void unsubscribe(uint64_t id) {
        if (!onServerThread("unsubscribe must run on the server thread") || gSubscriptions.count(id) == 0)
            return;
        api().unsubscribe(id);
        auto removed = gSubscriptions.extract(id);
    }

    // deferred removal for scheduled callbacks
    inline void releaseLater(std::shared_ptr<void> handler) {
        if (handler == nullptr || gApi == nullptr)
            return;
        auto *held = new std::shared_ptr<void>(std::move(handler));
        const auto release = [](void *userData) {
            delete static_cast<std::shared_ptr<void> *>(userData);
        };
        if (gApi->scheduleTask(gPlugin, release, held, 1, 0) == 0)
            delete held;
    }

    template<typename Key>
    void retire(std::unordered_map<Key, std::shared_ptr<void>> &handlers, const Key &key) {
        const auto found = handlers.find(key);
        if (found == handlers.end())
            return;
        std::shared_ptr<void> handler = std::move(found->second);
        handlers.erase(found);
        releaseLater(std::move(handler));
    }
}
