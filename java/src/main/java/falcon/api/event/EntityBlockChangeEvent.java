package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Entity;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** An entity changes a block, such as an enderman taking one or a falling block landing. */
public final class EntityBlockChangeEvent extends Event {
    EntityBlockChangeEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Entity entity() {
        return eventEntity();
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** The block it leaves there. */
    public String blockName() {
        return eventBlockName();
    }

    /** The block it leaves as JSON, {"name": ..., "states": {...}}. */
    public String newBlock() {
        return eventData();
    }

    /** Replaces the block it leaves; JSON the server cannot read cancels the change. */
    public void setNewBlock(String json) {
        eventSetData(json);
    }
}
