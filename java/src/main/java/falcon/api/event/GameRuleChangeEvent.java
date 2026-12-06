package falcon.api.event;

import falcon.api.Level;
import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A game rule is about to change in a world; cancellable. The value is the new one, as text. */
public final class GameRuleChangeEvent extends Event {
    GameRuleChangeEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public String rule() {
        return eventCause();
    }

    public String value() {
        return Interop.string(api().eventData(mHandle));
    }

    public String worldName() {
        return eventWorldName();
    }

    public Level level() {
        return eventLevel();
    }
}
