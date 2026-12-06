package falcon.api.event;

import falcon.api.Entity;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** A player logs in while a player with the same name or account is online. */
public final class PlayerDuplicateLoginEvent extends Event {
    PlayerDuplicateLoginEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    /** The player who logs in. */
    public Player player() {
        return eventPlayer();
    }

    /** The player already online. */
    public Optional<Entity> existing() {
        return eventTarget();
    }

    /** True for the same account, false for the same name only. */
    public boolean sameAccount() {
        return eventState();
    }

    public String kickReason() {
        return eventMessage();
    }

    public void setKickReason(String text) {
        eventSetMessage(text);
    }

    /** The client port. */
    public int port() {
        return (int) eventAmount();
    }
}
