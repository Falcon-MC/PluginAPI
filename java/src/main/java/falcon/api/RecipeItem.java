package falcon.api;

import falcon.api.config.ConfigKey;

/**
 * The identifier is "" for an empty cell, and "#minecraft:planks" for any item of that tag in the recipes read only. In a
 * configuration file: {item: "minecraft:potion", data: 4, count: 1}, where only item has to be there.
 */
public record RecipeItem(@ConfigKey("item") String identifier, @ConfigKey(fallback = "-1") int data,
                         @ConfigKey(fallback = "1") int count) {
    public static final int ANY_DATA = -1;

    public RecipeItem(String identifier, int data) {
        this(identifier, data, 1);
    }

    public RecipeItem(String identifier) {
        this(identifier, ANY_DATA, 1);
    }
}
