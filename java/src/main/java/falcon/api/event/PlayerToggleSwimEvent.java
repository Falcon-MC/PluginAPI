package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player starts or stops swimming. */
public final class PlayerToggleSwimEvent extends Event {
    PlayerToggleSwimEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    /** The new state. */
    public boolean isSwimming() {
        return eventState();
    }
}
