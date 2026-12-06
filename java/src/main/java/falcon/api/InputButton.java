package falcon.api;

import falcon.api.internal.FalconAbi;

public enum InputButton {
    JUMP(FalconAbi.BUTTON_JUMP),
    SNEAK(FalconAbi.BUTTON_SNEAK);

    private final int mValue;

    InputButton(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static InputButton of(int value) {
        for (InputButton entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
