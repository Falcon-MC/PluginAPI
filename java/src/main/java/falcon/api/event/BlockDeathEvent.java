package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A block turns into another one on its own, such as a crop that dies or coral that dries out. */
public final class BlockDeathEvent extends Event {
    BlockDeathEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** The block it becomes. */
    public String blockName() {
        return eventBlockName();
    }

    /** The block it is now. */
    public String previousBlockName() {
        return eventPreviousBlockName();
    }

    /** The block it becomes as JSON, {"name": ..., "states": {...}}. */
    public String newBlock() {
        return eventData();
    }

    /** Replaces the block it becomes; JSON the server cannot read cancels the change. */
    public void setNewBlock(String json) {
        eventSetData(json);
    }
}
