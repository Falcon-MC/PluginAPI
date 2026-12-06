package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player's data is about to be saved. Not cancellable. */
public final class PlayerDataSaveEvent extends Event {
    PlayerDataSaveEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    /** The player name. */
    public String name() {
        return eventName();
    }

    /** The saved compound as little-endian NBT. */
    public byte[] data() {
        return eventPacketData();
    }

    /** Replaces what is saved; data that is not a compound is ignored. */
    public void setData(byte[] data) {
        eventSetPacketData(data);
    }
}
