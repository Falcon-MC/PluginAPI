package falcon.api.event;

import falcon.api.Entity;
import falcon.api.Item;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player is about to attack an entity, before any damage; cancellable. */
public final class PlayerItemAttackEntityEvent extends Event {
    PlayerItemAttackEntityEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public Entity target() {
        return new Entity(mContext, api().eventTarget(mHandle));
    }

    public Item item() {
        return eventItem();
    }
}
