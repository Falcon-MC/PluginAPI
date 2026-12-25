package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

public final class PlayerChatEvent extends Event {
    PlayerChatEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public String message() {
        return eventMessage();
    }

    public void setMessage(String message) {
        eventSetMessage(message);
    }

    /**
     * The channel it is said in, empty for the public chat. A plugin that copies the chat elsewhere has to look, or it
     * gives away what was said to a few.
     */
    public String channel() {
        return eventChatChannel();
    }
}
