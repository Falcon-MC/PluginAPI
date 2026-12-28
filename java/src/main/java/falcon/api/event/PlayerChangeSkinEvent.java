package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player changes skin. */
public final class PlayerChangeSkinEvent extends Event {
    PlayerChangeSkinEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    /** JSON [current, proposed]; each skin is [id, image, cape, geometry name, geometry], every field base64. */
    public String skins() {
        return eventData();
    }

    /** Accepts a proposed skin or the pair returned by skins(). An invalid proposal refuses the change. */
    public void setSkins(String json) {
        eventSetData(json);
    }
}
