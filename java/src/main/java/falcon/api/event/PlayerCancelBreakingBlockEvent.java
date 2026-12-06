package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player stopped breaking a block before it broke; progress runs from 0 to 1. */
public final class PlayerCancelBreakingBlockEvent extends Event {
    PlayerCancelBreakingBlockEvent(PluginContext context, MemorySegment handle) {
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

    public double progress() {
        return eventAmount();
    }
}
