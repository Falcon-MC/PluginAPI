package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player picked an item up. */
public final class EntityItemPickupAfterEvent extends Event {
    EntityItemPickupAfterEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public String itemId() {
        return eventBlockName();
    }

    public int count() {
        return (int) eventAmount();
    }
}
