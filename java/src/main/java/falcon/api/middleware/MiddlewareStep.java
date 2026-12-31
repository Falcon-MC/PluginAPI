package falcon.api.middleware;

import falcon.api.internal.FalconAbi;

/** Where a middleware makes the player wait. */
public enum MiddlewareStep {
    /** The account passed every check of the server and has no resource packs yet. */
    LOGIN(FalconAbi.MIDDLEWARE_LOGIN),
    /** The world is sent and the client still shows its loading screen, before PlayerJoinEvent. */
    SPAWN(FalconAbi.MIDDLEWARE_SPAWN),
    /** A packet the server read and has not handled yet. */
    PACKET(FalconAbi.MIDDLEWARE_PACKET);

    private final int mValue;

    MiddlewareStep(int value) {
        mValue = value;
    }

    public int value() {
        return mValue;
    }

    public static MiddlewareStep of(int value) {
        for (MiddlewareStep step : values()) {
            if (step.mValue == value) {
                return step;
            }
        }
        throw new IllegalArgumentException("Unknown middleware step " + value);
    }
}
