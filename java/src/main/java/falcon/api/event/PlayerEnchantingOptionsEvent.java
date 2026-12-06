package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Item;
import falcon.api.Level;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** An enchanting table offers its three options. */
public final class PlayerEnchantingOptionsEvent extends Event {
    PlayerEnchantingOptionsEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** A copy of the item on the table. */
    public Item input() {
        return eventItem();
    }

    /** A copy of the lapis on the table. Borrowed for the event. */
    public Item material() {
        return eventResult();
    }

    /** The options as JSON. */
    public String options() {
        return eventData();
    }

    /** Replaces the options; JSON the server cannot read keeps the original ones. */
    public void setOptions(String json) {
        eventSetData(json);
    }
}
