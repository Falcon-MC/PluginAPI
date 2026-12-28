#include "KitPlugin/KitCommand.h"

KitCommand::KitCommand(const falcon::Plugin &plugin)
        : LabelledCommand(plugin, "kit", "Gives kits", falcon::CommandPermission::Any) {
    branch("list", [](falcon::CommandContext &context) {
        context.reply("Kits: starter, builder");
        return true;
    });
}

bool KitCommand::give(falcon::CommandContext &context, const std::vector<falcon::Player> &targets,
                      const std::string &kit, std::optional<int32_t> amount) {
    for (const falcon::Player &target: targets)
        context.reply(target.name() + " gets " + std::to_string(amount.value_or(1)) + " " + kit);
    return true;
}

bool KitCommand::ban(falcon::CommandContext &context, const std::vector<falcon::Player> &targets,
                     const std::optional<std::string> &reason) {
    for (const falcon::Player &target: targets)
        context.reply(target.name() + " gets no more kits: " + reason.value_or("no reason"));
    return true;
}

bool KitCommand::addWait(falcon::CommandContext &context, const std::vector<falcon::Player> &targets,
                         Duration wait) {
    for (const falcon::Player &target: targets)
        context.reply(target.name() + " waits " + std::to_string(wait.seconds) + " seconds more");
    return true;
}
