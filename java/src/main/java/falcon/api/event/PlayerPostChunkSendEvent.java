package falcon.api.event;

import falcon.api.Level;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A chunk was sent to a player. Not cancellable. */
public final class PlayerPostChunkSendEvent extends Event {
    PlayerPostChunkSendEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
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
}
