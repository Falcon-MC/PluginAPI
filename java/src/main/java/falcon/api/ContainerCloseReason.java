package falcon.api;

import falcon.api.internal.FalconAbi;

/** Why a virtual container screen closed. */
public enum ContainerCloseReason {
    PLAYER_CLOSED(FalconAbi.CONTAINER_CLOSED_BY_PLAYER),
    PLAYER_DIED(FalconAbi.CONTAINER_CLOSED_DEATH),
    PLAYER_LEFT(FalconAbi.CONTAINER_CLOSED_LEFT),
    PLAYER_SPECTATING(FalconAbi.CONTAINER_CLOSED_SPECTATING),
    SERVER_CLOSED(FalconAbi.CONTAINER_CLOSED_BY_SERVER),
    USER_BUSY(FalconAbi.CONTAINER_CLOSED_USER_BUSY);

    private final int mValue;

    ContainerCloseReason(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static ContainerCloseReason of(int value) {
        for (ContainerCloseReason reason : values()) {
            if (reason.mValue == value) {
                return reason;
            }
        }
        throw new IllegalArgumentException("Unknown container close reason " + value);
    }
}
