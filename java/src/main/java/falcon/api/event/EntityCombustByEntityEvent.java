package falcon.api.event;

import falcon.api.Entity;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** An entity catches fire from an entity. */
public final class EntityCombustByEntityEvent extends Event {
    EntityCombustByEntityEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Entity entity() {
        return eventEntity();
    }

    /** How long it burns. */
    public double seconds() {
        return eventAmount();
    }

    /** 0 or less cancels it. */
    public void setSeconds(double value) {
        eventSetAmount(value);
    }

    /** The entity that set it on fire. */
    public Optional<Entity> source() {
        return eventAttacker();
    }
}
