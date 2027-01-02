#include "falcon/Plugin.hpp"

#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
    struct Provider {
        FalconServiceValueHandler handler;
        void *userData;
    };

    struct Payment {
        std::string player;
        int64_t amount;
    };

    enum class Rank : uint8_t { Member, Knight };

    std::map<std::string, Provider> providers;
    std::vector<FalconServiceValueType> passed;
    std::vector<std::string> logged;

    void require(bool condition, const char *message) {
        if (!condition)
            throw std::runtime_error(message);
    }

    class TestPlugin : public falcon::Plugin {
    };
}

int main() {
    FalconServerApi api{};
    api.size = sizeof(api);
    api.versionMajor = FALCON_API_VERSION_MAJOR;
    api.log = [](FalconPlugin *, FalconLogLevel, const char *message) { logged.emplace_back(message); };
    api.registerServiceValues = [](FalconPlugin *, const char *name, FalconServiceValueHandler handler, void *data) {
        providers[name] = Provider{handler, data};
        return 1;
    };
    api.unregisterService = [](FalconPlugin *, const char *name) { providers.erase(name); };
    api.callServiceValues = [](const char *name, const FalconServiceValue *arguments, uint32_t count,
                               FalconServiceReply reply, void *replyData) {
        passed.clear();
        for (uint32_t index = 0; index < count; ++index)
            passed.push_back(arguments[index].type);
        const auto found = providers.find(name);
        if (found == providers.end())
            return 0;
        struct Answer {
            FalconServiceReply reply;
            void *data;
            int count = 0;
        } answer{reply, replyData};
        found->second.handler(arguments, count, [](const FalconServiceValue *value, void *data) {
            auto &target = *static_cast<Answer *>(data);
            ++target.count;
            if (target.reply != nullptr)
                target.reply(value, target.data);
        }, &answer, found->second.userData);
        require(answer.count <= 1, "a service answered twice");
        return answer.count;
    };

    FalconPluginCallbacks lifecycle{};
    auto *plugin = reinterpret_cast<FalconPlugin *>(&lifecycle);
    require(falcon::detail::entry<TestPlugin>(&api, plugin, &lifecycle) != 0, "could not initialize the test plugin");
    const falcon::Services services;

    require(services.provideValues("pay", [](const falcon::ServiceArguments &arguments) {
        const auto player = arguments.get<std::string_view>(0);
        const auto amount = arguments.get<int64_t>(1);
        const auto rate = arguments.get<float>(2);
        return player == "Steve" && amount == 50 && rate == 1.5f && arguments.get<bool>(3) == true
               && arguments.size() == 4 && !arguments.get<bool>(4);
    }), "the service was refused");
    require(services.call<bool>("pay", "Steve", 50, 1.5f, true) == true, "the plain values were misread");
    require(passed == std::vector<FalconServiceValueType>{FALCON_SERVICE_VALUE_TEXT, FALCON_SERVICE_VALUE_INTEGER,
                                                          FALCON_SERVICE_VALUE_NUMBER, FALCON_SERVICE_VALUE_BOOL},
            "the plain values have other types");
    require(services.call<bool>(std::string("pay"), std::string("Steve"), (uint8_t) 50, 1.5, true) == true,
            "other widths were misread");
    require(!services.call<int>("pay") && !services.call<bool>("nobody") && !services.call<void>("nobody")
            && services.call<void>("pay"), "the absence of an answer");

    services.provideValues("echo", [](const falcon::ServiceArguments &arguments) { return arguments.get<int64_t>(0); });
    require(services.call<int64_t>("echo", std::numeric_limits<int64_t>::min()) == std::numeric_limits<int64_t>::min()
            && services.call<uint64_t>("echo", std::numeric_limits<uint64_t>::max())
               == std::numeric_limits<uint64_t>::max(), "a 64 bit integer was changed");
    require(!services.call<int8_t>("echo", 200) && services.call<uint8_t>("echo", 200) == 200
            && !services.call<uint32_t>("echo", -1), "an integer that does not fit");
    require(services.call<Rank>("echo", Rank::Knight) == Rank::Knight, "an enum");
    require(services.call<double>("echo", 3) == 3.0 && !services.call<int64_t>("echo", 3.0)
            && !services.call<int64_t>("echo", nullptr), "a value of another type");

    const std::string binary("a\0b", 3);
    services.provideValues("text", [](const falcon::ServiceArguments &arguments) {
        return arguments.get<std::string>(0).value_or("none") + "!";
    });
    require(services.call<std::string>("text", binary) == binary + "!" && services.call<std::string>("text", "") == "!"
            && services.call<std::string>("text", 1) == "none!", "a text was cut");

    const std::vector<int64_t> longs = {1, 2, 3};
    services.provideValues("arrays", [&longs](const falcon::ServiceArguments &arguments) {
        const auto view = arguments.get<falcon::ServiceArray<int64_t>>(0);
        const auto floats = arguments.get<std::vector<float>>(1);
        const auto names = arguments.get<std::vector<std::string_view>>(2);
        const auto bytes = arguments.get<falcon::ServiceArray<uint8_t>>(3);
        require(view && view->data() == longs.data() && view->size() == 3, "the array was copied");
        require(floats == std::vector<float>{0.5f, 1.5f} && !arguments.get<std::vector<double>>(1), "the floats");
        require(names == std::vector<std::string_view>{"a", "", "c"} && bytes && bytes->empty(), "the texts");
        return std::vector<std::string>{"x", "y"};
    });
    const float floats[] = {0.5f, 1.5f};
    require(services.call<std::vector<std::string>>("arrays", longs, floats, std::vector<std::string>{"a", "", "c"},
                                                    std::array<uint8_t, 0>{}) == std::vector<std::string>{"x", "y"},
            "the list of texts");

    const std::vector<Payment> payments = {{"Steve", 50}, {"Alex", 20}};
    services.provideValues("objects", [&payments](const falcon::ServiceArguments &arguments) {
        require(arguments.object<std::vector<Payment>>(0) == &payments, "the object was copied");
        require(arguments.object<std::vector<int>>(0) == nullptr && arguments.object<Payment>(9) == nullptr
                && arguments.mutableObject<std::vector<Payment>>(0) == nullptr, "the object was read as another");
        return arguments.object<std::vector<Payment>>(0)->back();
    });
    const std::optional<Payment> last = services.call<Payment>("objects", payments);
    require(last && last->player == "Alex" && last->amount == 20, "the struct of the answer");

    services.provideValues("raise", [](const falcon::ServiceArguments &arguments) {
        if (auto *payment = arguments.mutableObject<Payment>(0))
            payment->amount += 5;
    });
    Payment payment{"Steve", 50};
    require(services.call<void>("raise", std::ref(payment)) && payment.amount == 55, "std::ref");
    require(services.call<void>("raise", std::cref(payment)) && services.call<void>("raise", payment)
            && payment.amount == 55, "an object changed without std::ref");

    std::shared_ptr<Payment> kept;
    services.provideValues("keep", [&kept](const falcon::ServiceArguments &arguments) {
        if (const auto *shared = arguments.object<std::shared_ptr<Payment>>(0))
            kept = *shared;
        if (auto *unique = arguments.mutableObject<std::unique_ptr<Payment>>(0))
            kept = std::move(*unique);
    });
    services.call<void>("keep", std::make_shared<Payment>(Payment{"Alex", 1}));
    require(kept != nullptr && kept.use_count() == 1 && kept->player == "Alex", "the shared pointer");
    auto unique = std::make_unique<Payment>(Payment{"Zuri", 2});
    services.call<void>("keep", std::ref(unique));
    require(unique == nullptr && kept->player == "Zuri", "the unique pointer");

    services.provideValues("fails", [](const falcon::ServiceArguments &) -> int { throw std::runtime_error("broken"); });
    require(!services.call<int>("fails") && !services.call<void>("fails") && logged.size() == 2
            && logged[0] == "broken", "a service that fails");

    services.provideValues("once", [&services](const falcon::ServiceArguments &arguments) {
        services.withdraw("once");
        return arguments.get<int>(0);
    });
    require(services.call<int>("once", 7) == 7 && !services.call<int>("once", 7)
            && falcon::detail::gServices.count("once") == 0, "a service that withdraws itself");

    api.size = offsetof(FalconServerApi, registerServiceValues);
    require(!falcon::Services::valuesAvailable() && !services.call<int>("echo", 1)
            && !services.provideValues("late", [](const falcon::ServiceArguments &) {}), "an older server was called");
    falcon::detail::gInstance.reset();
}
