package falcon.api.event;

import falcon.api.Entity;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A dropped item is about to despawn. */
public final class ItemDespawnEvent extends Event {
    ItemDespawnEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    /** The dropped item entity. */
    public Entity item() {
        return eventEntity();
    }
}
