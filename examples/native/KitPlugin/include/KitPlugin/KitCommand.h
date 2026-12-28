#pragma once

#include "KitPlugin/Cooldown.h"
#include "KitPlugin/Duration.h"

#include <falcon/Falcon.hpp>

class KitCommand : public falcon::LabelledCommand<KitCommand> {
public:
    explicit KitCommand(const falcon::Plugin &plugin);

    FALCON_COMMAND(give, "<targets: target> give <kit: starter|builder> [amount: int]", Cooldown{30})
    bool give(falcon::CommandContext &context, const std::vector<falcon::Player> &targets, const std::string &kit,
              std::optional<int32_t> amount);

    FALCON_COMMAND(addWait, "<targets: target> add <wait: duration>")
    bool addWait(falcon::CommandContext &context, const std::vector<falcon::Player> &targets,
                 Duration wait);

    /** Hidden from the players without the node. */
    FALCON_COMMAND(ban, "<targets: target> ban [reason: message]", falcon::Permission{"kit.ban"})
    bool ban(falcon::CommandContext &context, const std::vector<falcon::Player> &targets,
             const std::optional<std::string> &reason);
};
