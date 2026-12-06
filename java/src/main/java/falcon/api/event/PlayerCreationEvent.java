package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A connection becomes a player, before it spawns. Not cancellable. */
public final class PlayerCreationEvent extends Event {
    PlayerCreationEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    /** The client port. */
    public int port() {
        return (int) eventAmount();
    }
}
