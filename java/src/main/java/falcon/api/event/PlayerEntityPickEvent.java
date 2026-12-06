package falcon.api.event;

import falcon.api.Entity;
import falcon.api.Item;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player picks an entity with the middle button. */
public final class PlayerEntityPickEvent extends Event {
    PlayerEntityPickEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public Entity entity() {
        return eventEntity();
    }

    /** The item the player gets. Borrowed for the event. */
    public Item item() {
        return eventResult();
    }

    public void setItem(Item item) {
        eventSetResult(item);
    }
}
