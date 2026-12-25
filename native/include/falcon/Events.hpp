#pragma once

#include "falcon/Player.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace falcon {
    enum class EventPriority : uint32_t {
        Lowest = FALCON_PRIORITY_LOWEST,
        Low = FALCON_PRIORITY_LOW,
        Normal = FALCON_PRIORITY_NORMAL,
        High = FALCON_PRIORITY_HIGH,
        Highest = FALCON_PRIORITY_HIGHEST,
        Monitor = FALCON_PRIORITY_MONITOR
    };

    class Event {
    public:
        explicit Event(FalconEvent *handle) : mHandle(handle) {
        }

        /** One of the FALCON_EVENT_* values. */
        FalconEventType type() const {
            return detail::api().eventType(mHandle);
        }

        bool isCancellable() const {
            return detail::api().eventIsCancellable(mHandle) != 0;
        }

        bool isCancelled() const {
            return detail::api().eventIsCancelled(mHandle) != 0;
        }

        void setCancelled(bool cancelled) const {
            detail::api().eventSetCancelled(mHandle, cancelled ? 1 : 0);
        }

        void cancel() const {
            setCancelled(true);
        }

    protected:
        FalconEvent *mHandle;
    };

    /** Fires before the join message goes out, which the handler may replace. */
    class PlayerJoinEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_JOIN;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The join message everyone sees, in English while it is still the game's own. */
        std::string message() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        /** Replaces the join message; an empty one sends none. */
        void setMessage(const std::string &message) const {
            detail::api().eventSetMessage(mHandle, message.c_str());
        }

        /** True while the message is the game's own, which each client shows in its language. */
        bool messageIsDefault() const {
            return detail::api().eventMessageIsDefault(mHandle) != 0;
        }
    };

    /** Fires before the leave message goes out, which the handler may replace. */
    class PlayerQuitEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_QUIT;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** Why the player left: the kick reason, or what the connection gave. */
        std::string reason() const {
            return detail::text(detail::api().eventCause(mHandle));
        }

        /** The leave message everyone sees, in English while it is still the game's own. */
        std::string message() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        /** Replaces the leave message; an empty one sends none. */
        void setMessage(const std::string &message) const {
            detail::api().eventSetMessage(mHandle, message.c_str());
        }

        /** True while the message is the game's own, which each client shows in its language. */
        bool messageIsDefault() const {
            return detail::api().eventMessageIsDefault(mHandle) != 0;
        }
    };

    class PlayerChatEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_CHAT;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        std::string message() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        void setMessage(const std::string &message) const {
            detail::api().eventSetMessage(mHandle, message.c_str());
        }

        /**
         * The channel it is said in, empty for the public chat. A plugin that copies the chat elsewhere has to look, or
         * it gives away what was said to a few.
         */
        std::string channel() const {
            return detail::offers(&FalconServerApi::eventChatChannel)
                           ? detail::text(detail::api().eventChatChannel(mHandle))
                           : std::string();
        }
    };

    class Events {
    public:
        template<typename T>
        uint64_t on(std::function<void(T &)> handler, EventPriority priority = EventPriority::Normal,
                    bool ignoreCancelled = false) const {
            // custom events are matched by name: an unnamed subscription would never fire
            static_assert(T::TYPE != FALCON_EVENT_CUSTOM, "subscribe to custom events with services().on(name, ...)");
            auto stored = std::make_shared<std::function<void(T &)>>(std::move(handler));
            const uint64_t subscription = detail::api().subscribe(detail::plugin(), T::TYPE,
                                                                  (FalconEventPriority) priority,
                                                                  ignoreCancelled ? 1 : 0, &dispatch<T>, stored.get());
            if (subscription != 0)
                detail::gSubscriptions[subscription] = std::move(stored);
            return subscription;
        }

        /** Also ends subscriptions made with services().on. */
        void off(uint64_t subscription) const {
            detail::api().unsubscribe(subscription);
            detail::retire(detail::gSubscriptions, subscription);
        }

    private:
        template<typename T>
        static void dispatch(FalconEvent *handle, void *userData) {
            detail::guarded("An event handler threw an exception", [&] {
                T event(handle);
                (*static_cast<std::function<void(T &)> *>(userData))(event);
            });
        }
    };
}
