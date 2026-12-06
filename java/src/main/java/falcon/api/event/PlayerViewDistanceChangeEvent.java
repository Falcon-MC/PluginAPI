package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player's view distance changed. Not cancellable. */
public final class PlayerViewDistanceChangeEvent extends Event {
    PlayerViewDistanceChangeEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    /** In chunks. */
    public int distance() {
        return (int) eventAmount();
    }

    /** -1 for the first request. */
    public int previousDistance() {
        return (int) eventPreviousAmount();
    }
}
