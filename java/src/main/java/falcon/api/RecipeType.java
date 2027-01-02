package falcon.api;

import falcon.api.internal.FalconAbi;

/**
 * STONECUTTER and SMITHING recipes are only read: none can be added.
 */
public enum RecipeType {
    SHAPED(FalconAbi.RECIPE_SHAPED),
    SHAPELESS(FalconAbi.RECIPE_SHAPELESS),
    FURNACE(FalconAbi.RECIPE_FURNACE),
    BREWING(FalconAbi.RECIPE_BREWING),
    STONECUTTER(FalconAbi.RECIPE_STONECUTTER),
    SMITHING(FalconAbi.RECIPE_SMITHING);

    private final int mValue;

    RecipeType(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    static RecipeType of(int value) {
        for (RecipeType type : values()) {
            if (type.mValue == value) {
                return type;
            }
        }
        throw new IllegalArgumentException("Unknown recipe type " + value);
    }
}
