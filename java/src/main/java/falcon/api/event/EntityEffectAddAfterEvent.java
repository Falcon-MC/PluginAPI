package falcon.api.event;

import falcon.api.Effect;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** An effect was given to a player; particles and ambient read false. */
public final class EntityEffectAddAfterEvent extends Event {
    EntityEffectAddAfterEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public Effect effect() {
        return eventEffect();
    }
}
