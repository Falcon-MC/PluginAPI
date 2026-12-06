package falcon.api.event;

import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** The difficulty changed. Not cancellable. */
public final class WorldDifficultyChangeEvent extends Event {
    WorldDifficultyChangeEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    /** One of the FALCON_DIFFICULTY_* values. */
    public int difficulty() {
        return (int) eventAmount();
    }

    public int previousDifficulty() {
        return (int) eventPreviousAmount();
    }
}
