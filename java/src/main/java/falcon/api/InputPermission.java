package falcon.api;

import falcon.api.internal.FalconAbi;

public enum InputPermission {
    CAMERA(FalconAbi.INPUT_CAMERA),
    MOVEMENT(FalconAbi.INPUT_MOVEMENT),
    LATERAL_MOVEMENT(FalconAbi.INPUT_LATERAL_MOVEMENT),
    SNEAK(FalconAbi.INPUT_SNEAK),
    JUMP(FalconAbi.INPUT_JUMP),
    MOUNT(FalconAbi.INPUT_MOUNT),
    DISMOUNT(FalconAbi.INPUT_DISMOUNT),
    MOVE_FORWARD(FalconAbi.INPUT_MOVE_FORWARD),
    MOVE_BACKWARD(FalconAbi.INPUT_MOVE_BACKWARD),
    MOVE_LEFT(FalconAbi.INPUT_MOVE_LEFT),
    MOVE_RIGHT(FalconAbi.INPUT_MOVE_RIGHT);

    private final int mValue;

    InputPermission(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static InputPermission of(int value) {
        for (InputPermission entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
