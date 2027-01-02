#include "falcon/ConfigFile.hpp"
#include "falcon/Recipes.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

enum class Color { Red, Blue };

template<>
struct falcon::ConfigKey<Color> {
    static constexpr const char *NAME = "a color";

    static std::optional<Color> read(const std::string &text) {
        return text == "red" ? std::optional(Color::Red) : text == "blue" ? std::optional(Color::Blue) : std::nullopt;
    }

    static std::string write(Color key) {
        return key == Color::Red ? "red" : "blue";
    }
};

namespace {
    std::string answer;
    std::string asked;
    std::string written = R"({"text":"written"})";

    void require(bool condition, const std::string &message) {
        if (!condition)
            throw std::runtime_error(message);
    }

    template<typename Function>
    void refuses(const std::string &expected, Function &&function) {
        try {
            function();
        } catch (const falcon::ConfigError &error) {
            require(error.what() == expected, "expected <" + expected + ">, got <" + error.what() + ">");
            return;
        }
        throw std::runtime_error("nothing refused, expected <" + expected + ">");
    }

    struct Lot : falcon::ConfigStruct<Lot> {
        FALCON_CONFIG(item, "item", "what is given")
        std::string item;

        FALCON_CONFIG(count, "count", "how many", falcon::Default{1}, falcon::Range{1, 64})
        int count = 0;
    };

    struct Quest : falcon::ConfigStruct<Quest> {
        FALCON_CONFIG(name, "name", "shown to the player")
        std::string name;

        FALCON_CONFIG(type, "objective.type", "what to do", falcon::Choices{"mine", "kill"}, falcon::Default{"mine"})
        std::string type;

        FALCON_CONFIG(lots, "lots", nullptr, falcon::Default{})
        std::vector<Lot> lots;

        FALCON_CONFIG(world, "world", "where")
        std::optional<std::string> world;

        FALCON_CONFIG(extra, "extra", "free", falcon::Default{})
        falcon::ConfigNode extra;
    };

    // its defaults could not be written: nothing may try before main
    struct Strict : falcon::ConfigStruct<Strict> {
        struct Inner : falcon::ConfigStruct<Inner> {
            FALCON_CONFIG(type, "type", "", falcon::Choices{"a", "b"})
            std::string type;
        };

        FALCON_CONFIG(inner, "inner", "", falcon::Default{})
        Inner inner;
    };

    struct Arena : falcon::ConfigStruct<Arena> {
        struct Spawn : falcon::ConfigStruct<Spawn> {
            struct Delay : falcon::ConfigStruct<Delay> {
                FALCON_CONFIG(seconds, "seconds", "", falcon::Default{5})
                int seconds = 0;
            };

            FALCON_CONFIG(x, "x", "")
            double x = 0;

            FALCON_CONFIG(delay, "delay", "", falcon::Default{})
            Delay delay;
        };

        FALCON_CONFIG(spawn, "spawn", "")
        Spawn spawn;

        FALCON_CONFIG(teams, "teams", "", falcon::Default{})
        std::map<std::string, Spawn> teams;

        FALCON_CONFIG(extra, "extra", "", falcon::Default{})
        std::vector<Spawn> extra;
    };

    std::string read(const std::string &path) {
        std::ifstream file(path, std::ios::binary);
        return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    }

    void write(const std::string &path, const std::string &text) {
        std::filesystem::create_directories(std::filesystem::path(path).parent_path());
        std::ofstream(path, std::ios::binary) << text;
    }

    void rawValues(const std::string &folder) {
        const std::string path = folder + "/raw.yml";
        write(path, "the text");
        answer = R"({"value":{"name":"a \"b\" \\ \u0007\n","objective":{"amount":9007199254740993,"rate":0.5},)"
                 R"("a.b":true,"list":["x","y"],"none":null},"lines":[1,1,2,3,4,5,6,6,7,8]})";
        falcon::ConfigFile<> file(path, "raw.yml");
        require(file.load() && asked == "0:the text", "the file was not given to the server");
        require(file->get<std::string>("name") == "a \"b\" \\ \a\n", "a text was not read back");
        require(file->get<int64_t>("objective.amount") == 9007199254740993, "a large number lost its precision");
        require(file->get("objective.rate", 1.0) == 0.5 && file->get<bool>("a.b"), "a path was not found");
        require(file->get("none", 7) == 7 && file->get("absent", "other") == "other", "a fallback was not used");
        require(file->get<std::vector<std::string>>("list") == std::vector<std::string>{"x", "y"}, "a list");
        require(file->get<std::map<std::string, falcon::ConfigNode>>("objective").size() == 2, "a map");
        std::string keys;
        for (const auto &[key, value]: file->entries())
            keys += key + (value.isMap() ? "{} " : " ");
        require(keys == "name objective{} a.b list none ", "the entries: " + keys);

        refuses("raw.yml:3: objective.amount: 9007199254740993 is out of range",
                [&] { file->get<int>("objective.amount"); });
        refuses("raw.yml:6: list[0]: expected a whole number, found the text \"x\"",
                [&] { file->get<std::vector<int>>("list"); });
        refuses("raw.yml:4: objective.rate: expected a text, found a decimal number: put it between quotes",
                [&] { file->get("objective.rate", "text"); });
        refuses("raw.yml:2: objective.type: missing",
                [&] { file->get<falcon::ConfigNode>("objective").get<std::string>("type"); });
        refuses("raw.yml:2: objective: unknown key", [&] { file->onlyKeys({"name"}); });

        asked.clear();
        file.save();
        require(asked.empty() && read(path) == "the text", "a file nobody changed was written");
        file->set("objective.amount", 2);
        file->set("new.deep.key", "value");
        file->setDefault("name", "unused");
        file->remove("a.b");
        file->remove("objective.rate");
        file->remove("list");
        file->remove("none");
        file.save();
        require(asked == R"(0:{"value":{"name":"a \"b\" \\ \u0007\u000a","objective":{"amount":2},)"
                         R"("new":{"deep":{"key":"value"}}},"comments":["","","","","","",""]})",
                "written: " + asked);
        require(read(path) == "written" && !std::filesystem::exists(path + ".tmp"), "the text was not written");
        refuses("raw.yml:3: objective.amount: expected a map, found the number 9007199254740993", [&] {
            file.load();
            file->set("objective.amount.deep", 1);
        });
    }

    void structsInStructs(const std::string &folder) {
        const std::string path = folder + "/arena.yml";
        falcon::ConfigFile<Arena> file(path, "arena.yml");
        require(!file.load() && file->spawn.delay.seconds == 5, "the defaults of a struct two levels down");

        write(path, "the text");
        answer = R"({"value":{"spawn":{"x":1},"teams":{"red":{"x":2,"delay":{"seconds":9}},"blue":{"x":3}},)"
                 R"("extra":[{"x":4.5}]},"lines":[1,1,2,3,4,4,5,6,7,7,8,9,9]})";
        require(file.load() && file->spawn.x == 1 && file->spawn.delay.seconds == 5
                        && file->teams.at("red").delay.seconds == 9 && file->teams.at("blue").x == 3
                        && file->extra.at(0).x == 4.5,
                "a struct in a struct was not filled");

        answer = R"({"value":{"spawn":{"x":1},"teams":{"red":{"x":2,"delay":{"secnds":9}}}},"lines":[1,1,2,3,4,4,5,6]})";
        refuses("arena.yml:6: teams.red.delay.secnds: unknown key", [&] { file.load(); });
        answer = R"({"value":{"spawn":{}},"lines":[1,2]})";
        refuses("arena.yml:2: spawn.x: missing", [&] { file.load(); });
        answer = R"({"value":{"spawn":7},"lines":[1,2]})";
        refuses("arena.yml:2: spawn: expected a map, found the number 7", [&] { file.load(); });

        file->teams.clear();
        file->extra.clear();
        file->spawn.delay.seconds = 8;
        file.save();
        require(asked.find(R"("spawn":{"x":1.0,"delay":{"seconds":8}})") != std::string::npos, "written: " + asked);
    }

    struct RecipeList : falcon::ConfigStruct<RecipeList> {
        FALCON_CONFIG(recipes, "recipes", nullptr, falcon::Default{})
        std::vector<falcon::Recipe> recipes;
    };

    void recipes(const std::string &folder) {
        const std::string path = folder + "/recipes.yml";
        write(path, "the text");
        answer = R"({"value":{"recipes":[{"identifier":"a:gem","type":"furnace","tags":["furnace","a:forge"],)"
                 R"("input":{"item":"a:ore"},"result":{"item":"a:gem","count":2}}]},)"
                 R"("lines":[1,1,2,2,3,4,4,4,5,5,6,6,6]})";
        falcon::ConfigFile<RecipeList> file(path, "recipes.yml");
        require(file.load() && file->recipes.size() == 1, "the recipes were not read");
        falcon::Recipe &recipe = file->recipes.front();
        require(recipe.identifier == "a:gem" && recipe.type == falcon::RecipeType::Furnace && recipe.hasTag("a:forge")
                        && recipe.width() == 0 && recipe.input.identifier == "a:ore"
                        && recipe.input.data == falcon::RecipeItem::ANY_DATA && recipe.input.count == 1
                        && recipe.result.count == 2 && recipe.experience == 0,
                "a recipe was not filled");

        recipe.experience = 1.5f;
        file.save();
        require(asked.find(R"("type":"furnace","tags":["furnace","a:forge"],)"
                           R"("input":{"item":"a:ore","data":-1,"count":1},)"
                           R"("result":{"item":"a:gem","data":-1,"count":2},"experience":1.5)")
                        != std::string::npos,
                "written: " + asked);

        const std::string shaped =
                R"({"value":{"recipes":[{"identifier":"a:pick","type":"shaped","tags":["crafting_table"],)"
                R"("pattern":["XXX"," #"],"key":{"X":{"item":"a:gem"},"#":{"item":"stick"}},)"
                R"("result":{"item":"a:pick"}}]},"lines":[1,1,2,2,3,4,4,5,5,5,6,6,6,6,6,7,7]})";
        answer = shaped;
        file.load();
        const falcon::Recipe &pick = file->recipes.at(0);
        const std::vector<falcon::RecipeItem> slots = pick.slots();
        require(pick.width() == 3 && pick.height() == 2 && slots.size() == 6 && slots[2].identifier == "a:gem"
                        && slots[3].identifier.empty() && slots[4].identifier == "stick" && slots[5].identifier.empty(),
                "the size does not come from the pattern");
        answer = std::string(shaped).replace(shaped.find(R"("#":)"), 4, R"("Y":)");
        refuses("recipes.yml:5: recipes[0].pattern: the key has no \"#\"", [&] { file.load(); });

        answer = R"({"value":{"recipes":[{"identifier":"a:gem","type":"brewing","tags":[],"input":{"item":"a:ore"},)"
                 R"("result":{"item":"a:gem"}}]},"lines":[1,1,2,2,3,4,5,5,6,6]})";
        refuses("recipes.yml:2: recipes[0]: a brewing recipe needs reagent", [&] { file.load(); });
        answer = R"({"value":{"recipes":[{"identifier":"a:gem","type":"furnace","tags":[],"ingredients":[],)"
                 R"("input":{"item":"a:ore"},"result":{"item":"a:gem"}}]},"lines":[1,1,2,2,3,4,5,6,6,7,7]})";
        refuses("recipes.yml:5: recipes[0].ingredients: a furnace recipe has none", [&] { file.load(); });

        answer = R"({"value":{"recipes":[{"identifier":"a:gem","type":"oven"}]},"lines":[1,1,2,2,3]})";
        refuses("recipes.yml:3: recipes[0].type: expected shaped, shapeless, furnace, brewing, stonecutter, smithing, "
                "found the text \"oven\"",
                [&] { file.load(); });
    }

    struct Old : falcon::ConfigStruct<Old> {
        FALCON_CONFIG(color, "color", "")
        std::string color;

        FALCON_CONFIG(id, "id", "", falcon::Range{1, 9})
        int id = 0;

        FALCON_CONFIG(rate, "rate", "")
        double rate = 0;

        FALCON_CONFIG(on, "on", "")
        bool on = false;
    };

    void oldFormat(const std::string &folder) {
        const std::string path = folder + "/config.yml";
        write(path, "the text");
        answer = R"({"value":{"color":"#ff0000","id":"007","rate":"0.100000","on":"true"},"lines":[1,1,2,3,4]})";
        falcon::ConfigFile<Old> file(path, "config.yml", falcon::ConfigFormat::Old);
        require(file.load() && asked == "4:the text" && file->color == "#ff0000" && file->id == 7 && file->rate == 0.1
                        && file->on,
                "the old format");
        falcon::ConfigFile<> raw(path, "config.yml", falcon::ConfigFormat::Old);
        raw.load();
        require(raw->get<std::string>("id") == "007" && raw->get<int>("id") == 7 && raw->get("none", 3) == 3,
                "a text that is a number");
        refuses("config.yml:1: color: expected a whole number, found the text \"#ff0000\"", [&] { raw->get<int>("color"); });

        answer = R"({"value":{"color":"#ff0000","id":"7","rate":"0.100000","on":"yes"},"lines":[1,1,2,3,4]})";
        file.load();
        asked.clear();
        file.save();
        require(asked.empty(), "a file nobody changed was written: " + asked);
        file->id = 8;
        file.save();
        require(asked.find(R"("id":8,"rate":0.1)") != std::string::npos && asked[0] == '4', "written: " + asked);
        answer = R"({"value":{"color":"","id":"10","rate":"1","on":"no"},"lines":[1,1,2,3,4]})";
        refuses("config.yml:2: id: expected a number from 1 to 9", [&] { file.load(); });
    }

    enum class Goal { Mine = 3, KillMob };
    FALCON_CONFIG_ENUM(Goal, {Goal::Mine, "mine"}, {Goal::KillMob, "kill-mob"})

    struct Task : falcon::ConfigStruct<Task> {
        FALCON_CONFIG(goal, "goal", "what to do", falcon::Default{Goal::KillMob})
        Goal goal = Goal::Mine;

        FALCON_CONFIG(next, "next", "", falcon::Default{})
        std::vector<Goal> next;

        FALCON_CONFIG(points, "points", "", falcon::Default{})
        std::map<Goal, int> points;

        FALCON_CONFIG(last, "last", "")
        std::optional<Goal> last;
    };

    void enums(const std::string &folder) {
        falcon::ConfigFile<Task> file(folder + "/task.yml", "task.yml");
        require(!file.load() && file->goal == Goal::KillMob, "the default of an enum");
        const falcon::ConfigLabel label = Task::labels()[0];
        require(label.type == falcon::ConfigNode::Type::String && label.fallback->get<std::string>() == "kill-mob"
                        && label.choices == std::vector<std::string>{"mine", "kill-mob"},
                "the label of an enum");

        file->next = {Goal::Mine};
        file->points[Goal::KillMob] = 5;
        file.save();
        require(asked == R"(0:{"value":{"goal":"kill-mob","next":["mine"],"points":{"kill-mob":5}},)"
                         R"("comments":["","what to do: mine, kill-mob","","","",""]})",
                "written: " + asked);

        answer = R"({"value":{"goal":"mine","next":["kill-mob"],"points":{"mine":2},"last":"mine"},"lines":[1,1,2,2,3,4,5]})";
        require(file.load() && file->goal == Goal::Mine && file->next == std::vector<Goal>{Goal::KillMob}
                        && file->points.at(Goal::Mine) == 2 && file->last == Goal::Mine,
                "an enum was not read");

        answer = R"({"value":{"goal":"kil-mob"},"lines":[1,3]})";
        refuses("task.yml:3: goal: expected mine, kill-mob, found the text \"kil-mob\"", [&] { file.load(); });
        answer = R"({"value":{"goal":1},"lines":[1,3]})";
        refuses("task.yml:3: goal: expected a text, found the number 1: put it between quotes", [&] { file.load(); });
        answer = R"({"value":{"points":{"run":1}},"lines":[1,1,2]})";
        refuses("task.yml:2: points.run: this key is not one of mine, kill-mob", [&] { file.load(); });
        file->goal = static_cast<Goal>(9);
        refuses("task.yml: goal: this value of the enum has no name in its FALCON_CONFIG_ENUM", [&] { file.save(); });
    }

    void mapsOfAnyKey(const std::string &folder) {
        falcon::ConfigFile<std::map<int, Lot>> levels(folder + "/levels.yml", "levels.yml");
        write(levels.path(), "the text");
        answer = R"({"value":{"-5":{"item":"a"},"10":{"item":"b","count":3}},"lines":[1,1,2,3,4,5]})";
        require(levels.load() && levels->at(-5).count == 1 && levels->at(10).item == "b", "a map by number");
        (*levels)[7].item = "c";
        (*levels)[7].count = 1;
        levels.save();
        require(asked.find(R"({"-5":{"item":"a","count":1},"7":{"item":"c","count":1},"10":)") != std::string::npos,
                "written: " + asked);

        const auto refused = [&](const std::string &key, const std::string &message) {
            answer = "{\"value\":{\"" + key + "\":{\"item\":\"a\"}},\"lines\":[1,4,5]}";
            refuses("levels.yml:4: " + key + ": this key is not a whole number in range", [&] { levels.load(); });
            require(levels->size() == 3, message);
        };
        refused("ten", "a refused map replaced the value");
        refused("5x", "a key with more than a number");
        refused("99999999999", "a key too large");

        answer = R"({"value":{"1":{"item":"a"},"01":{"item":"b"}},"lines":[1,1,2,3,4]})";
        refuses("levels.yml:3: 01: this key is there twice", [&] { levels.load(); });

        falcon::ConfigNode lot = falcon::ConfigNode::map();
        lot.set("item", "a");
        lot.set("note", "for another program");
        refuses("unknown key", [&] { Lot::read(lot); });
        require(Lot::read(lot, true).item == "a", "a key for another program was refused");

        falcon::ConfigNode node = falcon::ConfigNode::map();
        node.set("blue", std::vector<int>{1, 2});
        const auto colors = node.get<std::unordered_map<std::string, std::vector<int>>>();
        require(colors.at("blue").size() == 2, "a map of lists");
        require(node.get<std::map<Color, std::vector<int>>>().at(Color::Blue).size() == 2, "a key of a plugin");
        node.set("green", std::vector<int>{});
        refuses("this key is not a color", [&] { node.get<std::map<Color, std::vector<int>>>(); });
    }

    void structuredValues(const std::string &folder) {
        const std::string path = folder + "/quests/first.toml";
        falcon::ConfigFile<Quest> file(path, "quests/first.toml");
        require(!file.load() && file->type == "mine" && file->lots.empty(), "the defaults without a file");
        file->name = "First";
        file->lots.push_back(Lot{});
        file->lots[0].item = "stone";
        file->lots[0].count = 2;
        file.save();
        require(asked == R"(2:{"value":{"name":"First","objective":{"type":"mine"},"lots":[{"item":"stone","count":2}]},)"
                         R"("comments":["","shown to the player","","what to do: mine, kill","","","what is given",)"
                         R"("how many"]})",
                "written: " + asked);
        require(read(path) == "written", "the folder was not made");

        require(Strict::labels()[0].type == falcon::ConfigNode::Type::Map, "the label of a struct in a struct");
        const std::vector<falcon::ConfigLabel> labels = Quest::labels();
        require(labels.size() == 5 && labels[0].key == "name" && !labels[0].fallback
                        && labels[1].description == "what to do" && labels[1].choices.size() == 2
                        && labels[1].fallback->get<std::string>() == "mine" && labels[2].fallback->isList()
                        && labels[3].fallback->isNull() && Lot::labels()[1].range->max == 64
                        && Lot::labels()[1].type == falcon::ConfigNode::Type::Integer,
                "the labels do not say what the struct does");

        answer = R"({"value":{"name":"N","lots":[{"item":"dirt"}],"extra":{"a":1}},"lines":[1,1,2,3,3,4,4]})";
        require(file.load() && file->lots.at(0).count == 1 && !file->world && file->extra.get<int>("a") == 1,
                "a default of a field was not used");

        const auto refused = [&](const std::string &value, const std::string &lines, const std::string &message) {
            answer = "{\"value\":" + value + ",\"lines\":" + lines + "}";
            refuses("quests/first.toml" + message, [&] { file.load(); });
            require(file->name == "N", "a refused file replaced the value");
        };
        refused(R"({"lots":[]})", "[1,1]", ":1: name: missing");
        refused(R"({"name":"N","nmae":1})", "[1,1,2]", ":2: nmae: unknown key");
        refused(R"({"name":"N","objective":{"tpye":1}})", "[1,1,2,3]", ":3: objective.tpye: unknown key");
        refused(R"({"name":"N","objective":{"type":"run"}})", "[1,1,2,3]",
                ":3: objective.type: expected mine, kill, found the text \"run\"");
        refused(R"({"name":"N","lots":[{"item":"a","count":65}]})", "[1,1,2,3,3,4]",
                ":4: lots[0].count: expected a number from 1 to 64");

        answer = R"({"error":"the text is broken","line":9})";
        refuses("quests/first.toml:9: the text is broken", [&] { file.load(); });
        file->lots[0].count = 100;
        refuses("quests/first.toml: lots: count: expected a number from 1 to 64", [&] { file.save(); });
    }
}

int main() {
    FalconServerApi api{};
    api.size = sizeof(api);
    api.configRead = [](FalconConfigFormat format, const char *text) {
        asked = std::to_string(format) + ":" + text;
        return answer.c_str();
    };
    api.configWrite = [](FalconConfigFormat format, const char *json) {
        asked = std::to_string(format) + ":" + json;
        return written.c_str();
    };
    falcon::detail::gApi = &api;
    falcon::detail::gPlugin = reinterpret_cast<FalconPlugin *>(&api);

    const std::string folder = (std::filesystem::temp_directory_path() / "falcon-config-files").string();
    std::filesystem::remove_all(folder);
    try {
        rawValues(folder);
        structuredValues(folder);
        structsInStructs(folder);
        recipes(folder);
        mapsOfAnyKey(folder);
        enums(folder);
        oldFormat(folder);
        refuses("a.txt: expected a .yml, .yaml, .json, .toml or .ini file", [] { falcon::ConfigFile<> file("a.txt"); });
        api.size = offsetof(FalconServerApi, configRead);
        refuses("a.yml: this server is too old to read configuration files",
                [] { falcon::ConfigFile<>("a.yml").load(); });
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::filesystem::remove_all(folder);
    return 0;
}
