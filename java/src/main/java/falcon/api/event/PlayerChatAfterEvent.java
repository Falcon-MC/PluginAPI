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

    /** True for a private message (/tell) or one said in a channel. */
    public boolean isPrivate() {
        return eventState();
    }

    /** The channel it was said in, empty for the public chat and private messages. */
    public String channel() {
        return eventChatChannel();
    }
}
