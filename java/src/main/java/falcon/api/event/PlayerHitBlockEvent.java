package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player punched a block. */
public final class PlayerHitBlockEvent extends Event {
    PlayerHitBlockEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    public int face() {
        return eventBlockFace();
    }

    public String blockName() {
        return eventBlockName();
    }
}
