package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A chat line went out. */
public final class PlayerChatAfterEvent extends Event {
    PlayerChatAfterEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public String message() {
        return eventMessage();
    }

    public boolean isPrivate() {
        return eventState();
    }
}
