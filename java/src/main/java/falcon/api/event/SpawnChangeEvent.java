package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** The world spawn moved; Level::spawnPosition gives the new one. Not cancellable. */
public final class SpawnChangeEvent extends Event {
    SpawnChangeEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos previousSpawn() {
        return BlockPos.floor(eventFrom());
    }
}
