package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Entity;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** An entity catches fire from a block. */
public final class EntityCombustByBlockEvent extends Event {
    EntityCombustByBlockEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Entity entity() {
        return eventEntity();
    }

    /** How long it burns. */
    public double seconds() {
        return eventAmount();
    }

    /** 0 or less cancels it. */
    public void setSeconds(double value) {
        eventSetAmount(value);
    }

    public Level level() {
        return eventLevel();
    }

    /** The burning block. */
    public BlockPos position() {
        return eventBlockPosition();
    }
}
