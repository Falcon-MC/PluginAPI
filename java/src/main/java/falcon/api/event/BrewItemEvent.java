package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Item;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A brewing stand finishes one bottle. */
public final class BrewItemEvent extends Event {
    BrewItemEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** The bottle slot. */
    public int slot() {
        return eventSourceSlot();
    }

    /** A copy of the bottle before brewing. */
    public Item input() {
        return eventItem();
    }

    /** What the bottle becomes. Borrowed for the event. */
    public Item result() {
        return eventResult();
    }

    public void setResult(Item item) {
        eventSetResult(item);
    }
}
