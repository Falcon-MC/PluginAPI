package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A block teleports itself, such as a dragon egg that is hit. */
public final class BlockTeleportEvent extends Event {
    BlockTeleportEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** Where it goes. */
    public BlockPos destination() {
        return BlockPos.floor(eventTo());
    }

    /** Moves the destination; a place outside the world, in an unloaded chunk or not air cancels the teleport. */
    public void setDestination(BlockPos position) {
        eventSetTo(position.center());
    }
}
