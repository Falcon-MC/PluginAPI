package falcon.api;

import falcon.api.internal.FalconAbi;

public enum TextKind {
    POPUP(FalconAbi.TEXT_POPUP),
    TIP(FalconAbi.TEXT_TIP);

    private final int mValue;

    TextKind(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static TextKind of(int value) {
        for (TextKind entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
