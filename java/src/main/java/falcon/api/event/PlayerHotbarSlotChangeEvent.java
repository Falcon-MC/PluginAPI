package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player selected another hotbar slot. */
public final class PlayerHotbarSlotChangeEvent extends Event {
    PlayerHotbarSlotChangeEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public int slot() {
        return (int) eventAmount();
    }

    public int previousSlot() {
        return (int) eventPreviousAmount();
    }

    public String itemId() {
        return eventBlockName();
    }
}
