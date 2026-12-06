package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player finished using an item that takes time; the duration is in ticks. */
public final class PlayerItemCompleteUseEvent extends Event {
    PlayerItemCompleteUseEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public String itemId() {
        return eventBlockName();
    }

    public int useDuration() {
        return (int) eventAmount();
    }
}
