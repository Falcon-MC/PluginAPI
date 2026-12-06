package falcon.api;

import falcon.api.internal.FalconAbi;

public enum ItemLock {
    NONE(FalconAbi.ITEM_LOCK_NONE),
    SLOT(FalconAbi.ITEM_LOCK_SLOT),
    INVENTORY(FalconAbi.ITEM_LOCK_INVENTORY);

    private final int mValue;

    ItemLock(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static ItemLock of(int value) {
        for (ItemLock entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
