package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player is about to be kicked; cancellable, the reason can change. */
public final class PlayerKickEvent extends Event {
    PlayerKickEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public String reason() {
        return eventMessage();
    }

    public void setReason(String reason) {
        eventSetMessage(reason);
    }

    /** True for the idle timer, false for a command, a plugin or a script. */
    public boolean idle() {
        return "idle".equals(eventCause());
    }
}
