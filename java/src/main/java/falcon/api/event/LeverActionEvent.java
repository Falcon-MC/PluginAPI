package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Level;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player flipped a lever. */
public final class LeverActionEvent extends Event {
    LeverActionEvent(PluginContext context, MemorySegment handle) {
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

    public boolean powered() {
        return eventState();
    }
}
