#include "falcon/Falcon.hpp"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace {
    FalconMiddlewareDescriptor registered{};
    std::vector<uint32_t> packets;
    std::string answers;
    std::string logged;
    int registeredForPlayer = 0;
    bool refuse = false;
    FalconTask scheduled = nullptr;
    void *scheduledData = nullptr;

    void require(bool condition, const char *message) {
        if (!condition)
            throw std::runtime_error(message);
    }

    uint64_t registerMiddleware(FalconPlugin *, const FalconMiddlewareDescriptor *descriptor) {
        registered = *descriptor;
        packets.assign(descriptor->packets, descriptor->packets + descriptor->packetCount);
        return refuse ? 0 : 7;
    }

    void run(uint64_t token, const std::string &data = std::string()) {
        const FalconMiddlewareCall call{token, reinterpret_cast<FalconPlayer *>(&registered), registered.step, 77,
                                        reinterpret_cast<const uint8_t *>(data.data()), (uint32_t) data.size()};
        registered.handler(&call, registered.userData);
    }
}

int main() {
    FalconServerApi api{};
    api.size = sizeof(api);
    api.log = [](FalconPlugin *, FalconLogLevel, const char *message) { logged = message; };
    api.registerMiddleware = &registerMiddleware;
    api.playerRegisterMiddleware = [](FalconPlugin *plugin, FalconPlayer *,
                                      const FalconMiddlewareDescriptor *descriptor) {
        ++registeredForPlayer;
        return registerMiddleware(plugin, descriptor);
    };
    api.removeMiddleware = [](FalconPlugin *, uint64_t id) { return id == 7 ? 1 : 0; };
    api.middlewareSettle = [](FalconPlugin *, uint64_t token, FalconMiddlewareResult result, const char *reason) {
        answers += std::to_string(token) + ":" + std::to_string(result) + ":" + (reason == nullptr ? "-" : reason) + ";";
        return 1;
    };
    api.scheduleTask = [](FalconPlugin *, FalconTask task, void *userData, uint64_t, uint64_t) -> uint64_t {
        scheduled = task;
        scheduledData = userData;
        return 1;
    };
    api.playerEntity = [](FalconPlayer *player) { return reinterpret_cast<FalconEntity *>(player); };
    api.entityRuntimeId = [](FalconEntity *) -> uint64_t { return 42; };
    api.serverEntity = [](uint64_t) -> FalconEntity * { return nullptr; };
    falcon::detail::gApi = &api;
    falcon::detail::gPlugin = reinterpret_cast<FalconPlugin *>(&api);
    falcon::detail::gServerThread = std::this_thread::get_id();

    const falcon::Middlewares middlewares;
    falcon::Middleware middleware;
    middleware.name = "chat";
    require(middlewares.add(middleware) == 0, "a middleware without a handler was registered");
    middleware.step = falcon::MiddlewareStep::Packet;
    middleware.packets = {9, 77};
    middleware.once = true;
    middleware.whileLoading = true;
    middleware.priority = falcon::EventPriority::High;
    const auto alive = std::make_shared<int>(0);
    std::vector<falcon::MiddlewareContext> kept;
    middleware.handle = [&kept, alive](const falcon::MiddlewareContext &context) {
        if (context.data() == "throw")
            throw std::runtime_error("broken");
        require(context.playerId() == 42 && context.packetId() == 77 && !context.player(), "the context is wrong");
        kept.push_back(context);
    };
    require(middlewares.add(middleware) == 7 && packets == std::vector<uint32_t>{9, 77} && registered.once == 1
            && registered.states == (FALCON_MIDDLEWARE_WHILE_LOADING | FALCON_MIDDLEWARE_WHILE_SPAWNED)
            && registered.priority == FALCON_PRIORITY_HIGH && registered.step == FALCON_MIDDLEWARE_PACKET,
            "the descriptor is wrong");

    run(1, "hello");
    require(kept.at(0).data() == "hello" && answers.empty(), "a middleware answered by itself");
    kept[0].next();
    run(2);
    kept[1].drop();
    run(3);
    kept[2].disconnect("no");
    require(answers == "1:0:-;2:1:-;3:2:no;", "the answers are wrong");

    answers.clear();
    run(4, "throw");
    require(answers == "4:1:-;" && logged == "broken", "an exception let the packet go on");

    answers.clear();
    run(5);
    std::thread([context = kept.back()] { context.disconnect("late"); }).join();
    require(answers.empty() && scheduled != nullptr, "another thread called the server");
    scheduled(scheduledData);
    require(answers == "5:2:late;", "the answer of another thread was lost");

    middleware.handle = nullptr;
    require(alive.use_count() == 2, "the handler is not kept once");
    registered.release(registered.userData);
    require(alive.use_count() == 1, "the handler leaks");

    middleware.handle = [alive](const falcon::MiddlewareContext &) {};
    refuse = true;
    require(middlewares.add(falcon::Player(reinterpret_cast<FalconPlayer *>(&registered)), std::move(middleware)) == 0
            && registeredForPlayer == 1, "a player middleware went elsewhere");
    require(middlewares.remove(7) && !middlewares.remove(8), "remove lost its result");

    // an older server gives a shorter table
    api.size = (uint32_t) offsetof(FalconServerApi, registerMiddleware);
    require(!falcon::Middlewares::available() && !middlewares.remove(7), "a server without middlewares was called");
}
