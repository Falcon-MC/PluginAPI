package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/**
 * A player's data is about to be read from them to be saved: what a plugin keeps apart, it puts on the player now and it
 * is part of this save. Not cancellable.
 */
public final class PlayerDataPrepareEvent extends Event {
    PlayerDataPrepareEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    /** Whether this is the last save of a player who left. */
    public boolean isLeaving() {
        return eventState();
    }
}
