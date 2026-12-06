package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player used an item. */
public final class PlayerItemUseAfterEvent extends Event {
    PlayerItemUseAfterEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public String itemId() {
        return eventBlockName();
    }
}
