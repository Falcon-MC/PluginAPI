#pragma once

#include "falcon/Events.hpp"
#include "falcon/Level.hpp"

#include <cstdint>
#include <string>

namespace falcon {
    class ServerTickEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_SERVER_TICK;

        using Event::Event;

        uint64_t tick() const {
            return detail::api().eventTick(mHandle);
        }
    };

    class ServerCommandEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_SERVER_COMMAND;

        using Event::Event;

        std::string command() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        void setCommand(const std::string &command) const {
            detail::api().eventSetMessage(mHandle, command.c_str());
        }
    };
    /** Another plugin was enabled. */
    class PluginEnableEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLUGIN_ENABLE;

        using Event::Event;

        std::string pluginName() const {
            return detail::text(detail::api().eventCause(mHandle));
        }

        std::string pluginVersion() const {
            return detail::text(detail::api().eventData(mHandle));
        }
    };

    /** Another plugin was disabled. */
    class PluginDisableEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLUGIN_DISABLE;

        using Event::Event;

        std::string pluginName() const {
            return detail::text(detail::api().eventCause(mHandle));
        }

        std::string pluginVersion() const {
            return detail::text(detail::api().eventData(mHandle));
        }
    };

    /** The server listens and the startup worlds and scripts are loaded. */
    class ServerStartedEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_SERVER_STARTED;

        using Event::Event;
    };

    /** The server is stopping, before plugins are disabled. */
    class ServerStoppingEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_SERVER_STOPPING;

        using Event::Event;
    };

    /** A game rule is about to change in a world; cancellable. */
    class GameRuleChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_GAMERULE_CHANGE;

        using Event::Event;

        std::string rule() const {
            return detail::text(detail::api().eventCause(mHandle));
        }

        /** The new value as text. */
        std::string value() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        std::string worldName() const {
            return detail::text(detail::api().eventWorldName(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }
    };
}
