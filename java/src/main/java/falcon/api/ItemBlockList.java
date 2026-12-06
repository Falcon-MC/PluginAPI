package falcon.api;

import falcon.api.internal.FalconAbi;

/** The blocks an adventure mode player may place the item on, or break with it. */
public enum ItemBlockList {
    CAN_PLACE_ON(FalconAbi.ITEM_CAN_PLACE_ON),
    CAN_DESTROY(FalconAbi.ITEM_CAN_DESTROY);

    private final int mValue;

    ItemBlockList(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static ItemBlockList of(int value) {
        for (ItemBlockList entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
