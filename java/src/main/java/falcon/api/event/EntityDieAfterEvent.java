package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player died; cause is the death message key of the source. */
public final class EntityDieAfterEvent extends Event {
    EntityDieAfterEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public String cause() {
        return eventCause();
    }
}
