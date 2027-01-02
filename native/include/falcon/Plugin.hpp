#pragma once

#include "falcon/Channels.hpp"
#include "falcon/Commands.hpp"
#include "falcon/Config.hpp"
#include "falcon/ConfigFile.hpp"
#include "falcon/Content.hpp"
#include "falcon/Events.hpp"
#include "falcon/Logger.hpp"
#include "falcon/Middlewares.hpp"
#include "falcon/Permissions.hpp"
#include "falcon/ResourcePacks.hpp"
#include "falcon/Scheduler.hpp"
#include "falcon/Services.hpp"
#include "falcon/Translatable.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

namespace falcon {
    class Plugin {
    public:
        virtual ~Plugin() = default;

        virtual void onLoad() {
        }

        virtual bool onEnable() {
            return true;
        }

        virtual void onDisable() {
        }

        std::string name() const {
            return detail::api().pluginName(detail::plugin());
        }

        std::string dataFolder() const {
            return detail::api().pluginDataFolder(detail::plugin());
        }

        const Logger &logger() const {
            return mLogger;
        }

        const Events &events() const {
            return mEvents;
        }

        const Commands &commands() const {
            return mCommands;
        }

        const Scheduler &scheduler() const {
            return mScheduler;
        }

        const Permissions &permissions() const {
            return mPermissions;
        }

        const Content &content() const {
            return mContent;
        }

        const Services &services() const {
            return mServices;
        }

        const Translations &translations() const {
            return mTranslations;
        }

        const Channels &channels() const {
            return mChannels;
        }

        const Middlewares &middlewares() const {
            return mMiddlewares;
        }

        Config &config() {
            if (!mConfigLoaded) {
                mConfig = Config(dataFolder() + "/config.yml");
                mConfig.load();
                mConfigLoaded = true;
            }
            return mConfig;
        }

        void saveConfig() {
            config().save();
        }

        /**
         * Reads a file of the data folder, "quests/first.yml", into a struct with labels or, without a type, a map.
         * Without that file the value is the defaults: save() makes it. Throws a ConfigError that says what is wrong.
         * ConfigFormat::Old reads the file config() made.
         */
        template<typename T = ConfigNode>
        ConfigFile<T> openConfig(const std::string &name, ConfigFormat format = ConfigFormat::Auto) const {
            ConfigFile<T> file(dataFolder() + "/" + name, name, format);
            file.load();
            return file;
        }

        /** The configuration files of a folder of the data folder, in alphabetical order, as openConfig takes them. */
        std::vector<std::string> configNames(const std::string &folder) const {
            std::vector<std::string> names;
            std::error_code error;
            for (std::filesystem::directory_iterator entry(dataFolder() + "/" + folder, error), end;
                 !error && entry != end; entry.increment(error)) {
                const std::string name = entry->path().filename().string();
                if (entry->is_regular_file() && detail::configFormat(name))
                    names.push_back(folder + "/" + name);
            }
            std::sort(names.begin(), names.end());
            return names;
        }

        /**
         * Replaces this plugin's resource packs for the players who join from now on; main thread. No packs and
         * required = false remove them. False when an archive is invalid: the previous packs stay.
         */
        bool replaceResourcePacks(const std::vector<ResourcePack> &packs, bool required) const {
            std::vector<FalconResourcePackDescriptor> descriptors;
            descriptors.reserve(packs.size());
            for (const ResourcePack &pack: packs) {
                descriptors.push_back(FalconResourcePackDescriptor{reinterpret_cast<const char *>(pack.data.data()),
                                                                   static_cast<uint32_t>(pack.data.size()),
                                                                   detail::nullable(pack.contentKey)});
            }
            return detail::api().resourcePacksReplace(detail::plugin(), descriptors.data(),
                                                      static_cast<uint32_t>(descriptors.size()), required ? 1 : 0) != 0;
        }

    private:
        Config mConfig;
        bool mConfigLoaded = false;
        Logger mLogger;
        Events mEvents;
        Commands mCommands;
        Scheduler mScheduler;
        Permissions mPermissions;
        Content mContent;
        Services mServices;
        Translations mTranslations;
        Channels mChannels;
        Middlewares mMiddlewares;
    };

    namespace detail {
        inline std::unique_ptr<Plugin> gInstance;
        inline bool gLoadSucceeded = false;

        inline void clearEventCallbacks() {
            decltype(gSubscriptions) subscriptions;
            decltype(gServices) services;
            subscriptions.swap(gSubscriptions);
            services.swap(gServices);
        }

        inline void onLoad(void *) {
            gLoadSucceeded = false;
            guarded("onLoad threw an exception", [] {
                gInstance->onLoad();
                gLoadSucceeded = true;
            });
        }

        inline int onEnable(void *) {
            if (!gLoadSucceeded)
                return 0;
            int result = 0;
            guarded("onEnable threw an exception", [&] {
                result = gInstance->onEnable() ? 1 : 0;
            });
            return result;
        }

        inline void onDisable(void *) {
            if (gLoadSucceeded) {
                guarded("onDisable threw an exception", [] {
                    gInstance->onDisable();
                });
            }
            clearEventCallbacks();
        }

        template<typename T>
        int entry(const FalconServerApi *api, FalconPlugin *plugin, FalconPluginCallbacks *callbacks,
                  std::size_t minimumApiSize = sizeof(FalconServerApi)) {
            if (api == nullptr || plugin == nullptr || callbacks == nullptr)
                return 0;

            // A different major version cannot be trusted to have the same log function.
            if (api->versionMajor != FALCON_API_VERSION_MAJOR) {
                std::fprintf(stderr, "Falcon plugin requires API major %d, server provides %u.\n",
                             FALCON_API_VERSION_MAJOR, static_cast<unsigned>(api->versionMajor));
                return 0;
            }

            if (api->size < minimumApiSize) {
                char message[320];
                std::snprintf(message, sizeof(message),
                              "Built with PluginAPI %d.%d.%d. Requires an API table of at least %zu bytes, "
                              "server provides %u. Update Falcon or rebuild the plugin with matching headers.",
                              FALCON_API_VERSION_MAJOR, FALCON_API_VERSION_MINOR, FALCON_API_VERSION_PATCH,
                              minimumApiSize, static_cast<unsigned>(api->size));
                if (api->size >= offsetof(FalconServerApi, log) + sizeof(api->log) && api->log != nullptr)
                    api->log(plugin, FALCON_LOG_ERROR, message);
                else
                    std::fprintf(stderr, "%s\n", message);
                return 0;
            }

            gApi = api;
            gPlugin = plugin;
            gServerThread = std::this_thread::get_id();
            try {
                gInstance = std::make_unique<T>();
            } catch (const std::exception &error) {
                char message[1024];
                std::snprintf(message, sizeof(message), "The plugin constructor threw an exception: %s", error.what());
                reportException(message);
                clearEventCallbacks();
                return 0;
            } catch (...) {
                reportException("The plugin constructor threw an unknown exception");
                clearEventCallbacks();
                return 0;
            }

            callbacks->onLoad = &onLoad;
            callbacks->onEnable = &onEnable;
            callbacks->onDisable = &onDisable;
            callbacks->userData = nullptr;
            return 1;
        }
    }
}

#define FALCON_PLUGIN(Type) \
    extern "C" FALCON_EXPORT int falcon_plugin_entry(const FalconServerApi *api, FalconPlugin *plugin, \
                                                     FalconPluginCallbacks *callbacks) { \
        return falcon::detail::entry<Type>(api, plugin, callbacks); \
    }
