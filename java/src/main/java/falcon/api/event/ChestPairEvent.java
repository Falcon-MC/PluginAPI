package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** Two chests join into a large chest. */
public final class ChestPairEvent extends Event {
    ChestPairEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    /** The chest that pairs. */
    public BlockPos position() {
        return eventBlockPosition();
    }

    /** The chest it pairs with. */
    public BlockPos partner() {
        return BlockPos.floor(eventTo());
    }
}
