package falcon.api;

import falcon.api.internal.FalconAbi;

/** What {@link Container#open} answers. */
public enum ContainerOpenResult {
    OPENED(FalconAbi.CONTAINER_OPENED),
    PLAYER_NOT_READY(FalconAbi.CONTAINER_PLAYER_NOT_READY),
    PLAYER_DEAD(FalconAbi.CONTAINER_PLAYER_DEAD),
    PLAYER_SLEEPING(FalconAbi.CONTAINER_PLAYER_SLEEPING),
    PLAYER_SPECTATING(FalconAbi.CONTAINER_PLAYER_SPECTATING),
    PREVIOUS_SCREEN_CLOSING(FalconAbi.CONTAINER_PREVIOUS_SCREEN_CLOSING),
    SCREEN_OPEN(FalconAbi.CONTAINER_SCREEN_OPEN),
    UNSUPPORTED(FalconAbi.CONTAINER_UNSUPPORTED),
    INVALID(FalconAbi.CONTAINER_INVALID);

    private final int mValue;

    ContainerOpenResult(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static ContainerOpenResult of(int value) {
        for (ContainerOpenResult result : values()) {
            if (result.mValue == value) {
                return result;
            }
        }
        throw new IllegalArgumentException("Unknown container open result " + value);
    }
}
