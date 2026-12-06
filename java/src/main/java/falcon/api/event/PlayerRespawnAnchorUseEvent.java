package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Level;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player uses a charged respawn anchor. */
public final class PlayerRespawnAnchorUseEvent extends Event {
    PlayerRespawnAnchorUseEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** True when it sets the spawn, false when it explodes. */
    public boolean setsSpawn() {
        return eventAmount() != 0.0;
    }

    public void setSetsSpawn(boolean value) {
        eventSetAmount(value ? 1.0 : 0.0);
    }
}
