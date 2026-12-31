package falcon.api.middleware;

import java.util.concurrent.CompletionStage;

@FunctionalInterface
public interface MiddlewareHandler {
    /**
     * Runs on the server thread; the player waits until the stage completes, on any thread. Null lets them go on at once.
     * A {@link MiddlewareRefusal} disconnects them with its message. Any other exception is logged and drops the packet,
     * or disconnects at LOGIN and SPAWN.
     */
    CompletionStage<?> handle(MiddlewareContext context) throws Exception;
}
