package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/**
 * A player is about to take an anvil result. The level cost can be changed before it is charged.
 */
public final class AnvilUseEvent extends Event {
    AnvilUseEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public BlockPos anvil() {
        return eventBlockPosition();
    }

    public double levels() {
        return eventAmount();
    }

    /** Sets the level cost to a non-negative whole number. */
    public void setLevels(double value) {
        eventSetAmount(value);
    }
}
