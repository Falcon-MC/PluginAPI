#pragma once

#include <falcon/Falcon.hpp>

#include <chrono>
#include <string>
#include <unordered_map>

/** An attribute of this plugin: a player waits this long between two uses of a branch. */
struct Cooldown {
    int seconds;

    bool allows(const falcon::CommandContext &context) {
        const std::optional<falcon::Player> player = context.player();
        if (!player)
            return true;

        const auto now = std::chrono::steady_clock::now();
        const auto [last, first] = mLastUse.try_emplace(player->uuid(), now);
        if (first)
            return true;
        const auto left = std::chrono::ceil<std::chrono::seconds>(last->second + std::chrono::seconds(seconds) - now);
        if (left.count() > 0) {
            context.reply("Wait " + std::to_string(left.count()) + "s before using this again");
            return false;
        }
        last->second = now;
        return true;
    }

    std::unordered_map<std::string, std::chrono::steady_clock::time_point> mLastUse = {};
};
