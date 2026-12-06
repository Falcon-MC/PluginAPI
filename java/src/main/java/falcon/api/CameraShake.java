package falcon.api;

import falcon.api.internal.FalconAbi;

public enum CameraShake {
    POSITIONAL(FalconAbi.CAMERA_SHAKE_POSITIONAL),
    ROTATIONAL(FalconAbi.CAMERA_SHAKE_ROTATIONAL);

    private final int mValue;

    CameraShake(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static CameraShake of(int value) {
        for (CameraShake entry : values()) {
            if (entry.mValue == value) {
                return entry;
            }
        }
        throw new IllegalArgumentException("Unknown value " + value);
    }
}
