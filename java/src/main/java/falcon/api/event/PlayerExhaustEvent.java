package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** Exhaustion is about to be added to a player; cancellable, the amount can change. */
public final class PlayerExhaustEvent extends Event {
    PlayerExhaustEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public double amount() {
        return eventAmount();
    }

    public void setAmount(double amount) {
        eventSetAmount(amount);
    }
}
