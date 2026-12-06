package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player took damage; cause is the death message key of the source. */
public final class EntityHurtAfterEvent extends Event {
    EntityHurtAfterEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public double damage() {
        return eventAmount();
    }

    public String cause() {
        return eventCause();
    }
}
