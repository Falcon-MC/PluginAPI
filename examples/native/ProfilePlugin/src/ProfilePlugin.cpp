#include <falcon/Falcon.hpp>

#include <chrono>
#include <cstdint>
#include <fstream>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>

namespace {
    // stands for a slow database; runs on the worker thread, so it only reads what it is given
    int loadVisits(const std::string &file) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        int visits = 0;
        std::ifstream(file) >> visits;
        return visits;
    }
}

class ProfilePlugin : public falcon::Plugin {
public:
    bool onEnable() override {
        falcon::Middleware middleware;
        middleware.name = "profile";
        middleware.step = falcon::MiddlewareStep::Spawn;
        middleware.handle = [this](const falcon::MiddlewareContext &context) { load(context); };
        if (middlewares().add(std::move(middleware)) == 0)
            return false;

        // the profile is there: the player waited for it
        events().on<falcon::PlayerJoinEvent>([this](falcon::PlayerJoinEvent &event) {
            const falcon::Player player = event.player();
            const int visits = ++mVisits[player.entity().runtimeId()];
            player.sendMessage("Visit number " + std::to_string(visits));
            std::ofstream(fileOf(player)) << visits;
        });
        events().on<falcon::PlayerQuitEvent>(
                [this](falcon::PlayerQuitEvent &event) { mVisits.erase(event.player().entity().runtimeId()); });
        return true;
    }

private:
    void load(const falcon::MiddlewareContext &context) {
        const std::string file = fileOf(*context.player());
        const auto visits = std::make_shared<int>(0);
        scheduler().async([file, visits] { *visits = loadVisits(file); },
                          [this, context, visits] {
                              // left while it loaded
                              if (!context.player())
                                  return;
                              mVisits[context.playerId()] = *visits;
                              context.next();
                          });
    }

    std::string fileOf(const falcon::Player &player) const {
        return dataFolder() + "/" + player.uuid() + ".txt";
    }

    std::unordered_map<uint64_t, int> mVisits;
};

FALCON_PLUGIN(ProfilePlugin)
