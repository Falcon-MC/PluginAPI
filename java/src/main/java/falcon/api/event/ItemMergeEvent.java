package falcon.api.event;

import falcon.api.Entity;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** A dropped item merges into another. */
public final class ItemMergeEvent extends Event {
    ItemMergeEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    /** The item that disappears. */
    public Entity item() {
        return eventEntity();
    }

    /** The item that grows. */
    public Optional<Entity> into() {
        return eventTarget();
    }
}
