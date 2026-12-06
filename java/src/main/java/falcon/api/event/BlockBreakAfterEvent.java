package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Item;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A player broke a block; fires after every cancellable listener. */
public final class BlockBreakAfterEvent extends Event {
    BlockBreakAfterEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    public String blockName() {
        return eventBlockName();
    }

    public Item itemBefore() {
        return eventItem();
    }

    public Item itemAfter() {
        return eventResult();
    }
}
