package falcon.api;

import falcon.api.internal.FalconAbi;

public enum InputMode {
    UNKNOWN(FalconAbi.INPUT_MODE_UNKNOWN),
    KEYBOARD_AND_MOUSE(FalconAbi.INPUT_MODE_KEYBOARD_AND_MOUSE),
    TOUCH(FalconAbi.INPUT_MODE_TOUCH),
    GAMEPAD(FalconAbi.INPUT_MODE_GAMEPAD),
    MOTION_CONTROLLER(FalconAbi.INPUT_MODE_MOTION_CONTROLLER);

    private final int mValue;

    InputMode(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static InputMode of(int value) {
        for (InputMode entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
