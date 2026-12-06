package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Item;
import falcon.api.Level;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player picks a block with the middle button. */
public final class PlayerBlockPickEvent extends Event {
    PlayerBlockPickEvent(PluginContext context, MemorySegment handle) {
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

    /** The item the player gets. Borrowed for the event. */
    public Item item() {
        return eventResult();
    }

    public void setItem(Item item) {
        eventSetResult(item);
    }
}
