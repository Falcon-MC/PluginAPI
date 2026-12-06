package falcon.api.event;

import falcon.api.Entity;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player hit an entity, whether or not it took damage. */
public final class PlayerHitEntityEvent extends Event {
    PlayerHitEntityEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public Entity target() {
        return new Entity(mContext, api().eventTarget(mHandle));
    }
}
