package falcon.api.event;

import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A chunk is populated with its features after generation. Not cancellable. */
public final class ChunkPopulateEvent extends Event {
    ChunkPopulateEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public int chunkX() {
        return eventChunkX();
    }

    public int chunkZ() {
        return eventChunkZ();
    }

    /** True for a chunk generated now. */
    public boolean isNewChunk() {
        return eventState();
    }
}
