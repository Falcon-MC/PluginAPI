#include <falcon/Falcon.hpp>

#include <map>
#include <string>
#include <vector>

struct Quest : falcon::ConfigStruct<Quest> {
    struct Objective : falcon::ConfigStruct<Objective> {
        FALCON_CONFIG(type, "type", "what to do", falcon::Choices{"mine", "kill"})
        std::string type;

        FALCON_CONFIG(amount, "amount", "how many times", falcon::Default{1}, falcon::Range{1, 10000})
        int amount = 1;
    };

    struct Reward : falcon::ConfigStruct<Reward> {
        FALCON_CONFIG(item, "item", nullptr)
        std::string item;

        FALCON_CONFIG(count, "count", nullptr,falcon::Default{1}, falcon::Range{1, 64})
        int count = 1;
    };

    FALCON_CONFIG(name, "name", "shown to the player")
    std::string name;

    FALCON_CONFIG(objective, "objective", nullptr)
    Objective objective;

    FALCON_CONFIG(rewards, "rewards", "given at the end", falcon::Default{})
    std::vector<Reward> rewards;
};

class QuestPlugin : public falcon::Plugin {
public:
    bool onEnable() override {
        if (configNames("quests").empty())
            writeExample();
        for (const std::string &name: configNames("quests")) {
            try {
                mQuests[name] = openConfig<Quest>(name).value();
            } catch (const falcon::ConfigError &error) {
                // one wrong file does not stop the others
                logger().error(error.what());
            }
        }
        logger().info(std::to_string(mQuests.size()) + " quests");

        // without a struct, the file is a map
        falcon::ConfigFile<> messages = openConfig("messages.yml");
        messages->setDefault("welcome", "Type /quests");
        messages.save();
        for (const auto &[key, text]: messages->entries())
            logger().info(key + ": " + text.get<std::string>());
        return true;
    }

private:
    void writeExample() {
        falcon::ConfigFile<Quest> quest = openConfig<Quest>("quests/first.yml");
        quest->name = "First steps";
        quest->objective.type = "mine";
        quest->objective.amount = 64;
        Quest::Reward reward;
        reward.item = "minecraft:diamond";
        reward.count = 3;
        quest->rewards.push_back(reward);
        quest.save();
    }

    std::map<std::string, Quest> mQuests;
};

FALCON_PLUGIN(QuestPlugin)
