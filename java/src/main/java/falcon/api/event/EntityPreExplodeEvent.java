package falcon.api.event;

import falcon.api.Entity;
import falcon.api.Level;
import falcon.api.Vec3;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** An entity is about to explode, such as a creeper or a TNT. */
public final class EntityPreExplodeEvent extends Event {
    EntityPreExplodeEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Entity entity() {
        return eventEntity();
    }

    public Level level() {
        return eventLevel();
    }

    public Vec3 position() {
        return eventPosition();
    }

    public double radius() {
        return eventAmount();
    }

    /** 0 or less cancels the explosion; capped at 128. */
    public void setRadius(double value) {
        eventSetAmount(value);
    }

    public boolean breaksBlocks() {
        return eventState();
    }

    /** From 0 to 1. */
    public double fireChance() {
        return eventPreviousAmount();
    }

    /** Changes the explosion: JSON {"breakBlocks": bool, "fireChance": 0 to 1}, either key optional. */
    public void setOptions(String json) {
        eventSetData(json);
    }
}
