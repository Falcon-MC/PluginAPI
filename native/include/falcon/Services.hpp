#pragma once

#include "falcon/Api.hpp"
#include "falcon/Events.hpp"
#include "falcon/ServiceValues.hpp"

#include <array>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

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

    /** A login that came through a proxy of trusted-proxies. */
    struct ProxyLogin {
        /** The XUID the proxy signed in the login token, empty without one. */
        std::string tokenXuid;
        /** The client data of the login, a JSON object: where the proxy writes who the player is. */
        std::string clientData;
    };

    struct ProxyPlayer {
        /** The player's own, without a port. The server refuses the login when it is not an address. */
        std::string address;
        /** Only for an Xbox account the proxy checked, else empty. */
        std::string xuid;
    };

    class Services {
    public:
        using Handler = std::function<std::string(const std::string &request)>;
        using ProxyReader = std::function<std::optional<ProxyPlayer>(const ProxyLogin &login)>;
        using CustomHandler = std::function<void(CustomEvent &event)>;

        bool provide(const std::string &name, Handler handler) const {
            if (!detail::onServerThread("provide must run on the server thread"))
                return false;
            auto stored = std::make_shared<detail::Callback<Handler>>(std::move(handler));
            void *userData = stored.get();
            return store(name, std::move(stored), [&] {
                return detail::api().registerService(detail::plugin(), name.c_str(), &serve, userData);
            });
        }

        /** False on a server older than provideValues and the call that passes values. */
        static bool valuesAvailable() {
            return detail::offers(&FalconServerApi::callServiceValues);
        }

        /**
         * A service that takes numbers, texts, arrays and objects as they are, from a const ServiceArguments &, and
         * returns one of them or nothing. The text call reaches it too, with its request as the one argument.
         */
        template<typename ValueHandler>
        bool provideValues(const std::string &name, ValueHandler handler) const {
            static_assert(std::is_invocable_v<ValueHandler &, const ServiceArguments &>,
                          "The handler takes a const falcon::ServiceArguments &");
            if (!valuesAvailable() || !detail::onServerThread("provideValues must run on the server thread"))
                return false;
            auto stored = std::make_shared<detail::Callback<ValueHandler>>(std::move(handler));
            void *userData = stored.get();
            return store(name, std::move(stored), [&] {
                return detail::api().registerServiceValues(detail::plugin(), name.c_str(), &serveValues<ValueHandler>,
                                                           userData);
            });
        }

        /**
         * With proxy-mode on, the server asks this plugin who each player is. No answer refuses the login. False when
         * another plugin reads them already.
         */
        bool readProxyLogins(ProxyReader reader) const {
            return provide("falcon:proxy-login", [reader = std::move(reader)](const std::string &request) {
                const size_t line = request.find('\n');
                if (line == std::string::npos)
                    return std::string();
                const std::optional<ProxyPlayer> player = reader({request.substr(0, line), request.substr(line + 1)});
                return player ? player->address + '\n' + player->xuid : std::string();
            });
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

        /**
         * Passes the arguments as they are, objects by reference, and returns the answer as a Result: empty when there
         * is none or when it has another type. call<void> returns whether the service answered. A service of provide
         * gets a lone text as it is, and anything else as a JSON array.
         */
        template<typename Result, typename... Arguments>
        auto call(const detail::ServiceName &name, const Arguments &...arguments) const {
            constexpr size_t COUNT = sizeof...(Arguments);
            [[maybe_unused]] std::array<std::vector<FalconServiceText>, COUNT> texts;
            [[maybe_unused]] size_t next = 0;
            // braces: evaluated from left to right
            const std::array<FalconServiceValue, COUNT> values{detail::lowerService(arguments, texts[next++])...};
            if constexpr (std::is_void_v<Result>) {
                return valuesAvailable()
                       && detail::api().callServiceValues(name.text(), values.data(), (uint32_t) COUNT, nullptr,
                                                          nullptr) != 0;
            } else {
                detail::ServiceAnswer<Result> answer;
                if (valuesAvailable())
                    detail::api().callServiceValues(name.text(), values.data(), (uint32_t) COUNT,
                                                    &detail::ServiceAnswer<Result>::receive, &answer);
                if (answer.mFailure != nullptr)
                    std::rethrow_exception(answer.mFailure);
                return std::move(answer.mValue);
            }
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
        // a running handler keeps its own callback: the previous one may be it
        template<typename Register>
        static bool store(const std::string &name, std::shared_ptr<void> handler, Register &&registerHandler) {
            const auto [slot, inserted] = detail::gServices.try_emplace(name);
            if (registerHandler() == 0) {
                if (inserted)
                    detail::gServices.erase(slot);
                return false;
            }
            auto previous = std::exchange(slot->second, std::move(handler));
            return true;
        }

        template<typename ValueHandler>
        static void serveValues(const FalconServiceValue *arguments, uint32_t count, FalconServiceReply reply,
                                void *replyData, void *userData) {
            detail::guarded("A service handler threw an exception", [&] {
                auto callback = static_cast<detail::Callback<ValueHandler> *>(userData)->shared_from_this();
                const ServiceArguments values(arguments, count);
                std::vector<FalconServiceText> texts;
                if constexpr (std::is_void_v<std::invoke_result_t<ValueHandler &, const ServiceArguments &>>) {
                    callback->mHandler(values);
                    const FalconServiceValue nothing = detail::lowerService(nullptr, texts);
                    reply(&nothing, replyData);
                } else {
                    const auto &answer = callback->mHandler(values);
                    const FalconServiceValue value = detail::lowerService(answer, texts);
                    reply(&value, replyData);
                }
            });
        }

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
