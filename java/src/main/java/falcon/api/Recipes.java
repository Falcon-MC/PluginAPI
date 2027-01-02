package falcon.api;

import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.NativeApi;
import falcon.api.internal.PluginContext;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Optional;

/**
 * The recipes of crafting tables, furnaces and brewing stands. Players online get the new recipe book at once. What a
 * plugin adds, removes or tags is undone when it is disabled.
 */
public final class Recipes {
    private final PluginContext mContext;

    Recipes(PluginContext context) {
        mContext = context;
    }

    /**
     * Ingredients row by row, width x height of them; an empty string leaves the cell empty.
     */
    public boolean addShaped(String identifier, int width, int height, List<String> ingredients, String result,
                             int count) {
        return addCrafting(identifier, true, width, height, ingredients, result, count);
    }

    /**
     * As in a behavior pack: the pattern has one text per row, the key says what each symbol is.
     */
    public boolean addShaped(String identifier, List<String> pattern, Map<String, RecipeItem> key, String result,
                             int count) {
        return add(Recipe.shaped(identifier, List.of(RecipeTag.CRAFTING_TABLE), pattern, key,
                new RecipeItem(result, RecipeItem.ANY_DATA, count)));
    }

    public boolean addShapeless(String identifier, List<String> ingredients, String result, int count) {
        return addCrafting(identifier, false, 0, 0, ingredients, result, count);
    }

    /**
     * The tags say which furnaces and campfires cook it: RecipeTag.FURNACE, RecipeTag.SMOKER...
     */
    public boolean addFurnace(String identifier, RecipeItem input, String result, List<String> tags, int count,
                              float experience) {
        return add(Recipe.furnace(identifier, tags, input, new RecipeItem(result, RecipeItem.ANY_DATA, count),
                experience));
    }

    /**
     * A potion of any data keeps its data and only changes item: leave the data of the result out too.
     */
    public boolean addBrewing(String identifier, RecipeItem potion, RecipeItem reagent, RecipeItem result,
                              List<String> tags) {
        return add(Recipe.brewing(identifier, tags, potion, reagent, result));
    }

    /**
     * A recipe of any type, with the tags you want.
     */
    public boolean add(Recipe recipe) {
        try (Arena arena = Arena.ofConfined()) {
            List<RecipeItem> ingredients = recipe.slots();
            long size = FalconAbi.RecipeItem.LAYOUT.byteSize();
            MemorySegment items = arena.allocate(FalconAbi.RecipeItem.LAYOUT, Math.max(ingredients.size(), 1));
            for (int index = 0; index < ingredients.size(); index++) {
                write(arena, items.asSlice(index * size, size), ingredients.get(index));
            }

            MemorySegment out = arena.allocate(FalconAbi.Recipe.LAYOUT);
            out.set(ValueLayout.ADDRESS, FalconAbi.Recipe.IDENTIFIER, Interop.text(arena, recipe.identifier()));
            out.set(ValueLayout.JAVA_INT, FalconAbi.Recipe.TYPE, recipe.type().value());
            out.set(ValueLayout.ADDRESS, FalconAbi.Recipe.TAGS, texts(arena, recipe.tags()));
            out.set(ValueLayout.JAVA_INT, FalconAbi.Recipe.TAG_COUNT, recipe.tags().size());
            out.set(ValueLayout.JAVA_INT, FalconAbi.Recipe.WIDTH, recipe.width());
            out.set(ValueLayout.JAVA_INT, FalconAbi.Recipe.HEIGHT, recipe.height());
            out.set(ValueLayout.ADDRESS, FalconAbi.Recipe.INGREDIENTS, items);
            out.set(ValueLayout.JAVA_INT, FalconAbi.Recipe.INGREDIENT_COUNT, ingredients.size());
            write(arena, out.asSlice(FalconAbi.Recipe.RESULT, size), recipe.result());
            out.set(ValueLayout.JAVA_FLOAT, FalconAbi.Recipe.EXPERIENCE, recipe.experience());
            return api().registerTaggedRecipe(mContext.handle(), out) != 0;
        }
    }

    /**
     * Removes a recipe of a plugin, a pack or the game from every block that makes it.
     */
    public boolean remove(String identifier) {
        try (Arena arena = Arena.ofConfined()) {
            return api().removeRecipe(Interop.text(arena, identifier)) != 0;
        }
    }

    public List<Recipe> all() {
        return list(null);
    }

    /**
     * By a tag of your own, one of RecipeTag or the name of a block, lit or not.
     */
    public List<Recipe> withTag(String tag) {
        return list(tag);
    }

    public Optional<Recipe> find(String identifier) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment out = arena.allocate(FalconAbi.Recipe.LAYOUT);
            if (api().recipeFind(Interop.text(arena, identifier), out) == 0) {
                return Optional.empty();
            }
            return Optional.of(read(out));
        }
    }

    /**
     * With the tag of a block, that block makes the recipe too. False when the recipe is of another type: a potion
     * never goes in a furnace. A tag of your own goes on every recipe.
     */
    public boolean addTag(String identifier, String tag) {
        try (Arena arena = Arena.ofConfined()) {
            return api().recipeAddTag(mContext.handle(), Interop.text(arena, identifier),
                    Interop.text(arena, tag)) != 0;
        }
    }

    public boolean removeTag(String identifier, String tag) {
        try (Arena arena = Arena.ofConfined()) {
            return api().recipeRemoveTag(mContext.handle(), Interop.text(arena, identifier),
                    Interop.text(arena, tag)) != 0;
        }
    }

    private static List<Recipe> list(String tag) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment wanted = tag == null ? MemorySegment.NULL : Interop.text(arena, tag);
            MemorySegment out = arena.allocate(FalconAbi.Recipe.LAYOUT);
            int count = api().recipeCount(wanted);
            List<Recipe> recipes = new ArrayList<>(count);
            for (int index = 0; index < count; index++) {
                if (api().recipeAt(wanted, index, out) != 0) {
                    recipes.add(read(out));
                }
            }
            return recipes;
        }
    }

    private static Recipe read(MemorySegment recipe) {
        int tagCount = recipe.get(ValueLayout.JAVA_INT, FalconAbi.Recipe.TAG_COUNT);
        MemorySegment names = recipe.get(ValueLayout.ADDRESS, FalconAbi.Recipe.TAGS)
                .reinterpret(tagCount * ValueLayout.ADDRESS.byteSize());
        List<String> tags = new ArrayList<>(tagCount);
        for (int index = 0; index < tagCount; index++) {
            tags.add(Interop.string(names.getAtIndex(ValueLayout.ADDRESS, index)));
        }

        long size = FalconAbi.RecipeItem.LAYOUT.byteSize();
        int itemCount = recipe.get(ValueLayout.JAVA_INT, FalconAbi.Recipe.INGREDIENT_COUNT);
        MemorySegment items = recipe.get(ValueLayout.ADDRESS, FalconAbi.Recipe.INGREDIENTS)
                .reinterpret(itemCount * size);
        List<RecipeItem> ingredients = new ArrayList<>(itemCount);
        for (int index = 0; index < itemCount; index++) {
            ingredients.add(readItem(items.asSlice(index * size, size)));
        }

        String identifier = Interop.string(recipe.get(ValueLayout.ADDRESS, FalconAbi.Recipe.IDENTIFIER));
        RecipeType type = RecipeType.of(recipe.get(ValueLayout.JAVA_INT, FalconAbi.Recipe.TYPE));
        RecipeItem result = readItem(recipe.asSlice(FalconAbi.Recipe.RESULT, size));
        return switch (type) {
            case SHAPED -> readShaped(identifier, tags, ingredients,
                    recipe.get(ValueLayout.JAVA_INT, FalconAbi.Recipe.WIDTH), result);
            case FURNACE -> Recipe.furnace(identifier, tags, ingredients.get(0), result,
                    recipe.get(ValueLayout.JAVA_FLOAT, FalconAbi.Recipe.EXPERIENCE));
            case BREWING -> Recipe.brewing(identifier, tags, ingredients.get(0), ingredients.get(1), result);
            case SHAPELESS -> Recipe.shapeless(identifier, tags, ingredients, result);
            case STONECUTTER -> new Recipe(identifier, type, tags, List.of(), Map.of(), List.of(),
                    Optional.of(ingredients.get(0)), Optional.empty(), result, 0);
            case SMITHING -> new Recipe(identifier, type, tags, List.of(), Map.of(), ingredients, Optional.empty(),
                    Optional.empty(), result, 0);
        };
    }

    // the server keeps the cells, not the symbols: A, B, C in the order of the items
    private static Recipe readShaped(String identifier, List<String> tags, List<RecipeItem> cells, int width,
                                     RecipeItem result) {
        Map<RecipeItem, String> symbols = new LinkedHashMap<>();
        List<String> pattern = new ArrayList<>();
        for (int first = 0; first < cells.size(); first += width) {
            StringBuilder row = new StringBuilder();
            for (RecipeItem cell : cells.subList(first, first + width)) {
                if (cell.identifier().isEmpty()) {
                    row.append(' ');
                    continue;
                }
                String next = String.valueOf((char) ('A' + symbols.size()));
                symbols.putIfAbsent(cell, next);
                row.append(symbols.get(cell));
            }
            pattern.add(row.toString());
        }
        Map<String, RecipeItem> key = new LinkedHashMap<>();
        symbols.forEach((item, symbol) -> key.put(symbol, item));
        return Recipe.shaped(identifier, tags, pattern, key, result);
    }

    private static RecipeItem readItem(MemorySegment item) {
        return new RecipeItem(Interop.string(item.get(ValueLayout.ADDRESS, FalconAbi.RecipeItem.IDENTIFIER)),
                item.get(ValueLayout.JAVA_INT, FalconAbi.RecipeItem.DATA),
                item.get(ValueLayout.JAVA_INT, FalconAbi.RecipeItem.COUNT));
    }

    private static void write(Arena arena, MemorySegment out, RecipeItem item) {
        out.set(ValueLayout.ADDRESS, FalconAbi.RecipeItem.IDENTIFIER, Interop.text(arena, item.identifier()));
        out.set(ValueLayout.JAVA_INT, FalconAbi.RecipeItem.DATA, item.data());
        out.set(ValueLayout.JAVA_INT, FalconAbi.RecipeItem.COUNT, item.count());
    }

    private static MemorySegment texts(Arena arena, List<String> values) {
        MemorySegment array = arena.allocate(ValueLayout.ADDRESS, Math.max(values.size(), 1));
        for (int index = 0; index < values.size(); index++) {
            array.setAtIndex(ValueLayout.ADDRESS, index, Interop.text(arena, values.get(index)));
        }
        return array;
    }

    private boolean addCrafting(String identifier, boolean shaped, int width, int height, List<String> ingredients,
                                String result, int count) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment descriptor = arena.allocate(FalconAbi.RecipeDescriptor.LAYOUT);
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.RecipeDescriptor.IDENTIFIER, Interop.text(arena, identifier));
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.RecipeDescriptor.SHAPED, shaped ? 1 : 0);
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.RecipeDescriptor.WIDTH, width);
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.RecipeDescriptor.HEIGHT, height);
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.RecipeDescriptor.INGREDIENTS, texts(arena, ingredients));
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.RecipeDescriptor.INGREDIENT_COUNT, ingredients.size());
            descriptor.set(ValueLayout.ADDRESS, FalconAbi.RecipeDescriptor.RESULT, Interop.text(arena, result));
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.RecipeDescriptor.RESULT_COUNT, count);
            return api().registerRecipe(mContext.handle(), descriptor) != 0;
        }
    }

    private static NativeApi api() {
        return Interop.api();
    }
}
