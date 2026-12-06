package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Entity;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** An entity tramples farmland back into dirt. */
public final class EntityTrampleFarmlandEvent extends Event {
    EntityTrampleFarmlandEvent(PluginContext context, MemorySegment handle) {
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
}
