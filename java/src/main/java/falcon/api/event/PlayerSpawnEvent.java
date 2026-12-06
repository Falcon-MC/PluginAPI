package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player appeared in the world; initialSpawn is false for a respawn. */
public final class PlayerSpawnEvent extends Event {
    PlayerSpawnEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public boolean initialSpawn() {
        return eventState();
    }
}
