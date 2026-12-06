package falcon.api;

import falcon.api.internal.FalconAbi;

/** COPY refuses overlapping regions, FORCE copies anyway, MOVE leaves air behind. */
public enum CloneMode {
    COPY(FalconAbi.CLONE_COPY),
    FORCE(FalconAbi.CLONE_FORCE),
    MOVE(FalconAbi.CLONE_MOVE);

    private final int mValue;

    CloneMode(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static CloneMode of(int value) {
        for (CloneMode entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
