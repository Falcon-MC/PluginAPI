package falcon.api.event;

import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A new world was created; its WORLD_LOAD follows. Not cancellable. */
public final class WorldInitEvent extends Event {
    WorldInitEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public String world() {
        return eventWorldName();
    }

    /** Its overworld. */
    public Level level() {
        return eventLevel();
    }
}
