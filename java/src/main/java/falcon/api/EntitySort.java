package falcon.api;

import falcon.api.internal.FalconAbi;

public enum EntitySort {
    NONE(FalconAbi.ENTITY_SORT_NONE),
    NEAREST(FalconAbi.ENTITY_SORT_NEAREST),
    FARTHEST(FalconAbi.ENTITY_SORT_FARTHEST);

    private final int mValue;

    EntitySort(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static EntitySort of(int value) {
        for (EntitySort entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
