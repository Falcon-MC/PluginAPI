#pragma once

#include "falcon/Api.hpp"
#include "falcon/Events.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace falcon {
    class CustomEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_CUSTOM;

        using Event::Event;

        std::string name() const {
            return detail::text(detail::api().eventName(mHandle));
        }

        std::string data() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        void setData(const std::string &data) const {
            detail::api().eventSetData(mHandle, data.c_str());
        }

        std::string source() const {
            return detail::text(detail::api().eventCause(mHandle));
        }
    };

    struct CustomEventResult {
        bool cancelled = false;
        std::string data;
    };

    class Services {
    public:
        using Handler = std::function<std::string(const std::string &request)>;
        using CustomHandler = std::function<void(CustomEvent &event)>;

        bool provide(const std::string &name, Handler handler) const {
            if (!detail::onServerThread("provide must run on the server thread"))
                return false;
            auto stored = std::make_shared<detail::Callback<Handler>>(std::move(handler));
            const auto [slot, inserted] = detail::gServices.try_emplace(name);
            if (detail::api().registerService(detail::plugin(), name.c_str(), &serve, stored.get()) == 0) {
                if (inserted)
                    detail::gServices.erase(slot);
                return false;
            }
            auto previous = std::exchange(slot->second, std::move(stored));
            return true;
        }

        void withdraw(const std::string &name) const {
            if (!detail::onServerThread("withdraw must run on the server thread"))
                return;
            detail::api().unregisterService(detail::plugin(), name.c_str());
            auto removed = detail::gServices.extract(name);
        }

        bool has(const std::string &name) const {
            return detail::api().hasService(name.c_str()) != 0;
        }

        std::optional<std::string> provider(const std::string &name) const {
            const char *plugin = detail::api().serviceProvider(name.c_str());
            if (plugin == nullptr)
                return std::nullopt;
            return std::string(plugin);
        }

        std::optional<std::string> call(const std::string &name, const std::string &request = std::string()) const {
            int found = 0;
            const char *response = detail::api().callService(name.c_str(), request.c_str(), &found);
            if (found == 0)
                return std::nullopt;
            return detail::text(response);
        }

        /** The subscription ends with events().off or off. */
        uint64_t on(const std::string &name, CustomHandler handler, EventPriority priority = EventPriority::Normal,
                    bool ignoreCancelled = false) const {
            auto stored = std::make_shared<detail::Callback<CustomHandler>>(std::move(handler));
            const uint64_t subscription = detail::api().subscribeCustomEvent(
                    detail::plugin(), name.c_str(), (FalconEventPriority) priority, ignoreCancelled ? 1 : 0, &dispatch,
                    stored.get());
            return detail::rememberSubscription(subscription, stored);
        }

        void off(uint64_t subscription) const {
            detail::unsubscribe(subscription);
        }

        CustomEventResult fire(const std::string &name, const std::string &data = std::string(),
                               bool cancellable = false) const {
            int cancelled = 0;
            const char *result = detail::api().fireCustomEvent(detail::plugin(), name.c_str(), data.c_str(),
                                                               cancellable ? 1 : 0, &cancelled);
            CustomEventResult outcome;
            outcome.cancelled = cancelled != 0;
            outcome.data = detail::text(result);
            return outcome;
        }

    private:
        static const char *serve(const char *request, void *userData) {
            std::string value;
            detail::guarded("A service handler threw an exception", [&] {
                auto callback = static_cast<detail::Callback<Handler> *>(userData)->shared_from_this();
                value = callback->mHandler(detail::text(request));
            });
            thread_local std::string response;
            response = std::move(value);
            return response.c_str();
        }

        static void dispatch(FalconEvent *handle, void *userData) {
            detail::guarded("A custom event handler threw an exception", [&] {
                auto callback = static_cast<detail::Callback<CustomHandler> *>(userData)->shared_from_this();
                CustomEvent event(handle);
                callback->mHandler(event);
            });
        }
    };
}
