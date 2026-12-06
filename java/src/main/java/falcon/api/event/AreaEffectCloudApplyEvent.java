package falcon.api.event;

import falcon.api.Entity;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A lingering cloud applies its effects. */
public final class AreaEffectCloudApplyEvent extends Event {
    AreaEffectCloudApplyEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Entity cloud() {
        return eventEntity();
    }

    public Level level() {
        return eventLevel();
    }

    /**
     * JSON {"entities": [runtime ids], "effects": [[id, duration, amplifier, particles, ambient], ...], "age",
     * "maxAge", "radius", "radiusChangeOnUse", "radiusChangePerTick", "reapplicationDelay"}.
     */
    public String details() {
        return eventData();
    }

    /** Only "effects" is read back. */
    public void setDetails(String json) {
        eventSetData(json);
    }
}
