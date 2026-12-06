package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player starts or stops gliding. */
public final class PlayerToggleGlideEvent extends Event {
    PlayerToggleGlideEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    /** The new state. */
    public boolean isGliding() {
        return eventState();
    }
}
