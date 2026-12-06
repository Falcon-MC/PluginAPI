package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Level;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** A block is about to explode, such as a bed or a respawn anchor used in the wrong dimension. */
public final class BlockPreExplodeEvent extends Event {
    BlockPreExplodeEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    /** The player who set it off. */
    public Optional<Player> player() {
        return optionalPlayer();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** The radius of the explosion. */
    public double radius() {
        return eventAmount();
    }

    /** A negative or invalid radius cancels the explosion. */
    public void setRadius(double value) {
        eventSetAmount(value);
    }

    /** Changes the explosion: JSON {"breaks": bool, "fire": chance from 0 to 1}, either key optional. */
    public void setOptions(String json) {
        eventSetData(json);
    }
}
