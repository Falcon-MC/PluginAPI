package falcon.api.middleware;

/** Disconnects the player with its message, thrown by a middleware or completing its stage. */
public final class MiddlewareRefusal extends RuntimeException {
    private static final long serialVersionUID = 1L;

    public MiddlewareRefusal(String reason) {
        super(reason, null, false, false);
    }
}
