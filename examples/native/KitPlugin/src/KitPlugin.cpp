#include "KitPlugin/KitCommand.h"

class KitPlugin : public falcon::Plugin {
public:
    bool onEnable() override {
        mKit = std::make_unique<KitCommand>(*this);

        // the same writing without a class
        falcon::BranchedCommand(*this, "coin", "Flips a coin", falcon::CommandPermission::Any)
                .branch("flip [times: int]",
                        [](falcon::CommandContext &context, std::optional<int32_t> times) {
                            context.reply("Flipped " + std::to_string(times.value_or(1)) + " times");
                            return true;
                        }, Cooldown{5})
                .branch("bet <side: heads|tails>", [](falcon::CommandContext &context, const std::string &side) {
                    context.reply("You bet on " + side);
                    return true;
                });
        return true;
    }

private:
    std::unique_ptr<KitCommand> mKit;
};

FALCON_PLUGIN(KitPlugin)
