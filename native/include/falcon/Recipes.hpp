#pragma once

#include "falcon/Api.hpp"
#include "falcon/ConfigStruct.hpp"

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace falcon {
    /** The blocks of the game that make recipes. Any other text is a tag of your own, such as "myplugin:forge". */
    namespace RecipeTag {
        inline constexpr const char *CraftingTable = FALCON_RECIPE_TAG_CRAFTING_TABLE;
        inline constexpr const char *Furnace = FALCON_RECIPE_TAG_FURNACE;
        inline constexpr const char *BlastFurnace = FALCON_RECIPE_TAG_BLAST_FURNACE;
        inline constexpr const char *Smoker = FALCON_RECIPE_TAG_SMOKER;
        inline constexpr const char *Campfire = FALCON_RECIPE_TAG_CAMPFIRE;
        inline constexpr const char *SoulCampfire = FALCON_RECIPE_TAG_SOUL_CAMPFIRE;
        inline constexpr const char *BrewingStand = FALCON_RECIPE_TAG_BREWING_STAND;
        inline constexpr const char *Stonecutter = FALCON_RECIPE_TAG_STONECUTTER;
        inline constexpr const char *SmithingTable = FALCON_RECIPE_TAG_SMITHING_TABLE;
    }

    /** Stonecutter and Smithing recipes are only read: none can be added. */
    enum class RecipeType : uint32_t {
        Shaped = FALCON_RECIPE_SHAPED,
        Shapeless = FALCON_RECIPE_SHAPELESS,
        Furnace = FALCON_RECIPE_FURNACE,
        Brewing = FALCON_RECIPE_BREWING,
        Stonecutter = FALCON_RECIPE_STONECUTTER,
        Smithing = FALCON_RECIPE_SMITHING,
    };

    FALCON_CONFIG_ENUM(RecipeType, {RecipeType::Shaped, "shaped"}, {RecipeType::Shapeless, "shapeless"},
                       {RecipeType::Furnace, "furnace"}, {RecipeType::Brewing, "brewing"},
                       {RecipeType::Stonecutter, "stonecutter"}, {RecipeType::Smithing, "smithing"})

    /** In a configuration file: {item: "minecraft:potion", data: 4, count: 1}, where only item has to be there. */
    struct RecipeItem : ConfigStruct<RecipeItem> {
        static constexpr int32_t ANY_DATA = -1;

        RecipeItem() = default;

        RecipeItem(std::string identifier, int32_t data = ANY_DATA, uint32_t count = 1)
                : identifier(std::move(identifier)), data(data), count(count) {}

        RecipeItem(const char *identifier, int32_t data = ANY_DATA, uint32_t count = 1)
                : identifier(identifier), data(data), count(count) {}

        FALCON_CONFIG(identifier, "item", nullptr)
        std::string identifier;

        FALCON_CONFIG(data, "data", nullptr, Default{-1})
        int32_t data = ANY_DATA;

        FALCON_CONFIG(count, "count", nullptr, Default{1})
        uint32_t count = 1;
    };

    /**
     * A copy of a recipe, or one to add; a configuration file can hold some too. Each type has the fields it has in a
     * behavior pack. Shaped: the pattern has one text per row, {"XXX", " # "}, the key says what each symbol is, and a
     * space is an empty cell; its size is the one of the pattern, 3 x 3 at most. Shapeless: the ingredients. Furnace:
     * the input. Brewing: the potion as input, and the reagent. Of those only read, Stonecutter has an input, and
     * Smithing its template, base and addition as ingredients.
     */
    struct Recipe : ConfigStruct<Recipe> {
        bool hasTag(const std::string &tag) const {
            return std::find(tags.begin(), tags.end(), tag) != tags.end();
        }

        /** The longest row of the pattern, 0 without one: the game fills the shorter ones with spaces. */
        uint32_t width() const {
            size_t longest = 0;
            for (const std::string &row: pattern)
                longest = std::max(longest, row.size());
            return static_cast<uint32_t>(longest);
        }

        uint32_t height() const {
            return static_cast<uint32_t>(pattern.size());
        }

        /**
         * What it takes, whatever its type: the cells of a pattern row by row, width x height of them and without item
         * when empty, and the input then the reagent for brewing.
         */
        std::vector<RecipeItem> slots() const {
            if (type == RecipeType::Furnace || type == RecipeType::Stonecutter)
                return {input};
            if (type == RecipeType::Brewing)
                return {input, reagent};
            if (type != RecipeType::Shaped)
                return ingredients;
            std::vector<RecipeItem> cells;
            for (const std::string &row: pattern) {
                for (size_t column = 0; column < width(); column++) {
                    const auto found = column < row.size() ? key.find(std::string(1, row[column])) : key.end();
                    cells.push_back(found == key.end() ? RecipeItem("") : found->second);
                }
            }
            return cells;
        }

        /** The first symbol of the pattern the key does not have, empty when it has them all. */
        std::string unknownSymbol() const {
            for (const std::string &row: pattern) {
                for (const char symbol: row) {
                    if (symbol != ' ' && key.count(std::string(1, symbol)) == 0)
                        return std::string(1, symbol);
                }
            }
            return "";
        }

        FALCON_CONFIG(identifier, "identifier", nullptr)
        std::string identifier;

        FALCON_CONFIG(type, "type", nullptr)
        RecipeType type = RecipeType::Shapeless;

        FALCON_CONFIG(tags, "tags", "the blocks that make it, and tags of your own")
        std::vector<std::string> tags;

        FALCON_CONFIG(pattern, "pattern", nullptr, Default{})
        std::vector<std::string> pattern;

        FALCON_CONFIG(key, "key", nullptr, Default{})
        std::map<std::string, RecipeItem> key;

        FALCON_CONFIG(ingredients, "ingredients", nullptr, Default{})
        std::vector<RecipeItem> ingredients;

        FALCON_CONFIG(input, "input", nullptr, Default{})
        RecipeItem input;

        FALCON_CONFIG(reagent, "reagent", nullptr, Default{})
        RecipeItem reagent;

        FALCON_CONFIG(result, "result", nullptr)
        RecipeItem result;

        FALCON_CONFIG(experience, "experience", nullptr, Default{0.0})
        float experience = 0;
    };

    template<>
    struct ConfigType<Recipe> {
        static Recipe read(const ConfigNode &node) {
            Recipe recipe = ConfigStruct<Recipe>::read(node);
            const std::vector<std::string> needed = fieldsOf(recipe.type);
            for (const char *field: FIELDS) {
                const bool needs = std::find(needed.begin(), needed.end(), field) != needed.end();
                const ConfigNode *given = node.find(field);
                if (needs && (given == nullptr || given->isNull()))
                    throw node.error("a " + node.get<std::string>("type") + " recipe needs " + field);
                if (!needs && given != nullptr && !given->isNull())
                    throw given->error("a " + node.get<std::string>("type") + " recipe has none");
            }
            const std::string symbol = recipe.unknownSymbol();
            if (!symbol.empty())
                throw node.find("pattern")->error("the key has no \"" + symbol + "\"");
            return recipe;
        }

        static ConfigNode write(const Recipe &recipe) {
            ConfigNode node = ConfigStruct<Recipe>::write(recipe);
            const std::vector<std::string> needed = fieldsOf(recipe.type);
            for (const char *field: FIELDS) {
                if (std::find(needed.begin(), needed.end(), field) == needed.end())
                    node.remove(field);
            }
            return node;
        }

    private:
        static constexpr const char *FIELDS[] = {"pattern", "key", "ingredients", "input", "reagent"};

        static std::vector<std::string> fieldsOf(RecipeType type) {
            switch (type) {
                case RecipeType::Shaped:
                    return {"pattern", "key"};
                case RecipeType::Furnace:
                case RecipeType::Stonecutter:
                    return {"input"};
                case RecipeType::Brewing:
                    return {"input", "reagent"};
                default:
                    return {"ingredients"};
            }
        }
    };

    /**
     * The recipes of crafting tables, furnaces and brewing stands. Players online get the new recipe book at once. What
     * a plugin adds, removes or tags is undone when it is disabled.
     */
    class Recipes {
    public:
        /** Ingredients row by row, width x height of them; an empty string leaves the cell empty. */
        static bool addShaped(const std::string &identifier, uint32_t width, uint32_t height,
                              const std::vector<std::string> &ingredients, const std::string &result,
                              uint32_t count = 1) {
            return addCrafting(identifier, true, width, height, ingredients, result, count);
        }

        /** As in a behavior pack: addShaped("a:pick", {"XXX", " # "}, {{"X", "a:ruby"}, {"#", "stick"}}, "a:pick"). */
        static bool addShaped(const std::string &identifier, const std::vector<std::string> &pattern,
                              const std::map<std::string, RecipeItem> &key, const std::string &result,
                              uint32_t count = 1) {
            Recipe recipe;
            recipe.identifier = identifier;
            recipe.type = RecipeType::Shaped;
            recipe.tags = {RecipeTag::CraftingTable};
            recipe.pattern = pattern;
            recipe.key = key;
            recipe.result = {result, RecipeItem::ANY_DATA, count};
            return add(recipe);
        }

        static bool addShapeless(const std::string &identifier, const std::vector<std::string> &ingredients,
                                 const std::string &result, uint32_t count = 1) {
            return addCrafting(identifier, false, 0, 0, ingredients, result, count);
        }

        /** The tags say which furnaces and campfires cook it: RecipeTag::Furnace, RecipeTag::Smoker... */
        static bool addFurnace(const std::string &identifier, const RecipeItem &input, const std::string &result,
                               const std::vector<const char *> &tags, uint32_t count = 1, float experience = 0) {
            return add(identifier, RecipeType::Furnace, tags, 0, 0, {input}, {result, RecipeItem::ANY_DATA, count},
                       experience);
        }

        /** A potion of any data keeps its data and only changes item: leave the data of the result out too. */
        static bool addBrewing(const std::string &identifier, const RecipeItem &potion, const RecipeItem &reagent,
                               const RecipeItem &result,
                               const std::vector<const char *> &tags = {RecipeTag::BrewingStand}) {
            return add(identifier, RecipeType::Brewing, tags, 0, 0,{potion, reagent}, result, 0);
        }

        /** A recipe of any type, with the tags you want. */
        static bool add(const Recipe &recipe) {
            if (!recipe.unknownSymbol().empty())
                return false;
            std::vector<const char *> tags;
            tags.reserve(recipe.tags.size());
            for (const std::string &tag: recipe.tags)
                tags.push_back(tag.c_str());
            return add(recipe.identifier, recipe.type, tags, recipe.width(), recipe.height(), recipe.slots(),
                       recipe.result, recipe.experience);
        }

        /** Removes a recipe of a plugin, a pack or the game from every block that makes it. */
        static bool remove(const std::string &identifier) {
            return detail::api().removeRecipe(identifier.c_str()) != 0;
        }

        static std::vector<Recipe> all() {
            return list(nullptr);
        }

        /** By a tag of your own, one of RecipeTag or the name of a block, lit or not. */
        static std::vector<Recipe> withTag(const std::string &tag) {
            return list(tag.c_str());
        }

        static std::optional<Recipe> find(const std::string &identifier) {
            FalconRecipe recipe{};
            if (detail::api().recipeFind(identifier.c_str(), &recipe) == 0)
                return std::nullopt;
            return copy(recipe);
        }

        /**
         * With the tag of a block, that block makes the recipe too. False when the recipe is of another type: a potion
         * never goes in a furnace. A tag of your own goes on every recipe.
         */
        static bool addTag(const std::string &identifier, const std::string &tag) {
            return detail::api().recipeAddTag(detail::plugin(), identifier.c_str(), tag.c_str()) != 0;
        }

        static bool removeTag(const std::string &identifier, const std::string &tag) {
            return detail::api().recipeRemoveTag(detail::plugin(), identifier.c_str(), tag.c_str()) != 0;
        }

    private:
        static bool addCrafting(const std::string &identifier, bool shaped, uint32_t width, uint32_t height,
                                const std::vector<std::string> &ingredients, const std::string &result,
                                uint32_t count) {
            std::vector<const char *> items;
            items.reserve(ingredients.size());
            for (const std::string &ingredient: ingredients)
                items.push_back(ingredient.c_str());

            const FalconRecipeDescriptor descriptor{identifier.c_str(), shaped ? 1 : 0, width, height, items.data(),
                                                    static_cast<uint32_t>(items.size()), result.c_str(), count};
            return detail::api().registerRecipe(detail::plugin(), &descriptor) != 0;
        }

        static bool add(const std::string &identifier, RecipeType type, const std::vector<const char *> &tags,
                        uint32_t width, uint32_t height, const std::vector<RecipeItem> &ingredients,
                        const RecipeItem &result, float experience) {
            std::vector<FalconRecipeItem> items;
            items.reserve(ingredients.size());
            for (const RecipeItem &ingredient: ingredients)
                items.push_back({ingredient.identifier.c_str(), ingredient.data, ingredient.count});

            const FalconRecipe recipe{identifier.c_str(),
                                      static_cast<FalconRecipeType>(type),
                                      tags.data(),
                                      static_cast<uint32_t>(tags.size()),
                                      width,
                                      height,
                                      items.data(),
                                      static_cast<uint32_t>(items.size()),
                                      {result.identifier.c_str(), result.data, result.count},
                                      experience};
            return detail::api().registerTaggedRecipe(detail::plugin(), &recipe) != 0;
        }

        static std::vector<Recipe> list(const char *tag) {
            const uint32_t count = detail::api().recipeCount(tag);
            std::vector<Recipe> recipes;
            recipes.reserve(count);
            for (uint32_t index = 0; index < count; ++index) {
                FalconRecipe recipe{};
                if (detail::api().recipeAt(tag, index, &recipe) != 0)
                    recipes.push_back(copy(recipe));
            }
            return recipes;
        }

        static RecipeItem copy(const FalconRecipeItem &item) {
            return {item.identifier, item.data, item.count};
        }

        // the server keeps the cells, not the symbols: A, B, C in the order of the items
        static void copyPattern(const FalconRecipe &source, Recipe &recipe) {
            for (uint32_t index = 0; index < source.ingredientCount; ++index) {
                if (index % source.width == 0)
                    recipe.pattern.emplace_back();
                const RecipeItem item = copy(source.ingredients[index]);
                if (item.identifier.empty()) {
                    recipe.pattern.back() += ' ';
                    continue;
                }
                const auto known = std::find_if(recipe.key.begin(), recipe.key.end(), [&](const auto &entry) {
                    return entry.second.identifier == item.identifier && entry.second.data == item.data
                           && entry.second.count == item.count;
                });
                const std::string symbol = known != recipe.key.end()
                                                   ? known->first
                                                   : std::string(1, static_cast<char>('A' + recipe.key.size()));
                recipe.pattern.back() += symbol;
                recipe.key.emplace(symbol, item);
            }
        }

        static Recipe copy(const FalconRecipe &source) {
            Recipe recipe;
            recipe.identifier = source.identifier;
            recipe.type = static_cast<RecipeType>(source.type);
            recipe.tags.assign(source.tags, source.tags + source.tagCount);
            if (recipe.type == RecipeType::Shaped) {
                copyPattern(source, recipe);
            } else if (recipe.type == RecipeType::Furnace || recipe.type == RecipeType::Stonecutter) {
                recipe.input = copy(source.ingredients[0]);
            } else if (recipe.type == RecipeType::Brewing) {
                recipe.input = copy(source.ingredients[0]);
                recipe.reagent = copy(source.ingredients[1]);
            } else {
                recipe.ingredients.reserve(source.ingredientCount);
                for (uint32_t index = 0; index < source.ingredientCount; ++index)
                    recipe.ingredients.push_back(copy(source.ingredients[index]));
            }
            recipe.result = copy(source.result);
            recipe.experience = source.experience;
            return recipe;
        }
    };
}
