package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Level;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** A sapling or a mushroom grows into a tree, or bone meal grows a structure. */
public final class StructureGrowEvent extends Event {
    StructureGrowEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    /** The player who used bone meal. */
    public Optional<Player> player() {
        return optionalPlayer();
    }

    public BlockPos origin() {
        return eventBlockPosition();
    }

    /** The blocks it places as JSON, [[x, y, z, block], ...]. */
    public String blocks() {
        return eventData();
    }

    /** Replaces the blocks it places; JSON the server cannot read cancels the growth. */
    public void setBlocks(String json) {
        eventSetData(json);
    }
}
