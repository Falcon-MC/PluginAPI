package falcon.api;

import falcon.api.internal.FalconAbi;

/**
 * The blocks of the game that make recipes. Any other text is a tag of your own, such as "myplugin:forge".
 */
public final class RecipeTag {
    public static final String CRAFTING_TABLE = FalconAbi.RECIPE_TAG_CRAFTING_TABLE;
    public static final String FURNACE = FalconAbi.RECIPE_TAG_FURNACE;
    public static final String BLAST_FURNACE = FalconAbi.RECIPE_TAG_BLAST_FURNACE;
    public static final String SMOKER = FalconAbi.RECIPE_TAG_SMOKER;
    public static final String CAMPFIRE = FalconAbi.RECIPE_TAG_CAMPFIRE;
    public static final String SOUL_CAMPFIRE = FalconAbi.RECIPE_TAG_SOUL_CAMPFIRE;
    public static final String BREWING_STAND = FalconAbi.RECIPE_TAG_BREWING_STAND;
    public static final String STONECUTTER = FalconAbi.RECIPE_TAG_STONECUTTER;
    public static final String SMITHING_TABLE = FalconAbi.RECIPE_TAG_SMITHING_TABLE;

    private RecipeTag() {
    }
}
