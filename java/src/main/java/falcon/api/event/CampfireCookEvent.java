package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Item;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A campfire finishes cooking an item. */
public final class CampfireCookEvent extends Event {
    CampfireCookEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** The campfire slot, 0 to 3. */
    public int slot() {
        return eventSourceSlot();
    }

    /** A copy of the raw item. */
    public Item input() {
        return eventItem();
    }

    /** What comes out. Borrowed for the event. */
    public Item result() {
        return eventResult();
    }

    public void setResult(Item item) {
        eventSetResult(item);
    }
}
