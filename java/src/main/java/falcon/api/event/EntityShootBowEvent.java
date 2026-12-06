package falcon.api.event;

import falcon.api.Entity;
import falcon.api.Item;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** A player shoots a bow or a crossbow. */
public final class EntityShootBowEvent extends Event {
    EntityShootBowEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public Entity entity() {
        return eventEntity();
    }

    /** The projectile about to fly. */
    public Optional<Entity> projectile() {
        return eventTarget();
    }

    /** A copy of the weapon. */
    public Item bow() {
        return eventItem();
    }

    public double force() {
        return eventAmount();
    }

    /** A negative force cancels it; capped at 128. */
    public void setForce(double value) {
        eventSetAmount(value);
    }

    /** The runtime id, in decimal, of an entity shot in place of the projectile. */
    public void setReplacement(String json) {
        eventSetData(json);
    }
}
