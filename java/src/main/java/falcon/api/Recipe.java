package falcon.api;

import falcon.api.config.ConfigKey;

import java.util.ArrayList;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Optional;

/**
 * A copy of a recipe, or one to add; a configuration file can hold some too. Each type has the fields it has in a behavior
 * pack. Shaped: the pattern has one text per row, ["XXX", " # "], the key says what each symbol is, and a space is an empty
 * cell; its size is the one of the pattern, 3 x 3 at most. Shapeless: the ingredients. Furnace: the input. Brewing: the
 * potion as input, and the reagent. Of those only read, STONECUTTER has an input, and SMITHING its template, base and
 * addition as ingredients. The experience is the one of a furnace, for one result.
 */
public record Recipe(String identifier, RecipeType type,
                     @ConfigKey(description = "the blocks that make it, and tags of your own") List<String> tags,
                     @ConfigKey(optional = true) List<String> pattern,
                     @ConfigKey(optional = true) Map<String, RecipeItem> key,
                     @ConfigKey(optional = true) List<RecipeItem> ingredients,
                     Optional<RecipeItem> input, Optional<RecipeItem> reagent,
                     RecipeItem result, @ConfigKey(fallback = "0") float experience) {
    public Recipe {
        tags = List.copyOf(tags);
        pattern = List.copyOf(pattern);
        key = Collections.unmodifiableMap(new LinkedHashMap<>(key));
        ingredients = List.copyOf(ingredients);
        for (String row : pattern) {
            for (int column = 0; column < row.length(); column++) {
                String symbol = row.substring(column, column + 1);
                if (!symbol.equals(" ") && !key.containsKey(symbol)) {
                    throw new IllegalArgumentException("the key has no \"" + symbol + "\"");
                }
            }
        }
    }

    public static Recipe shaped(String identifier, List<String> tags, List<String> pattern, Map<String, RecipeItem> key,
                                RecipeItem result) {
        return new Recipe(identifier, RecipeType.SHAPED, tags, pattern, key, List.of(), Optional.empty(),
                Optional.empty(), result, 0);
    }

    public static Recipe shapeless(String identifier, List<String> tags, List<RecipeItem> ingredients,
                                   RecipeItem result) {
        return new Recipe(identifier, RecipeType.SHAPELESS, tags, List.of(), Map.of(), ingredients, Optional.empty(),
                Optional.empty(), result, 0);
    }

    public static Recipe furnace(String identifier, List<String> tags, RecipeItem input, RecipeItem result,
                                 float experience) {
        return new Recipe(identifier, RecipeType.FURNACE, tags, List.of(), Map.of(), List.of(), Optional.of(input),
                Optional.empty(), result, experience);
    }

    public static Recipe brewing(String identifier, List<String> tags, RecipeItem potion, RecipeItem reagent,
                                 RecipeItem result) {
        return new Recipe(identifier, RecipeType.BREWING, tags, List.of(), Map.of(), List.of(), Optional.of(potion),
                Optional.of(reagent), result, 0);
    }

    public boolean hasTag(String tag) {
        return tags.contains(tag);
    }

    /**
     * The longest row of the pattern, 0 without one: the game fills the shorter ones with spaces.
     */
    public int width() {
        return pattern.stream().mapToInt(String::length).max().orElse(0);
    }

    public int height() {
        return pattern.size();
    }

    /**
     * What it takes, whatever its type: the cells of a pattern row by row, width x height of them and without item when
     * empty, and the input then the reagent for brewing.
     */
    public List<RecipeItem> slots() {
        RecipeItem empty = new RecipeItem("");
        return switch (type) {
            case SHAPED -> cells(empty);
            case SHAPELESS, SMITHING -> ingredients;
            case FURNACE, STONECUTTER -> List.of(input.orElse(empty));
            case BREWING -> List.of(input.orElse(empty), reagent.orElse(empty));
        };
    }

    private List<RecipeItem> cells(RecipeItem empty) {
        int width = width();
        List<RecipeItem> cells = new ArrayList<>();
        for (String row : pattern) {
            for (int column = 0; column < width; column++) {
                cells.add(column < row.length() ? key.getOrDefault(row.substring(column, column + 1), empty) : empty);
            }
        }
        return cells;
    }
}
