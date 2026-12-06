package falcon.api.event;

import falcon.api.Player;
import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** A player left; the player is empty once gone. */
public final class PlayerLeaveAfterEvent extends Event {
    PlayerLeaveAfterEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Optional<Player> player() {
        MemorySegment player = api().eventPlayer(mHandle);
        if (Interop.isNull(player)) {
            return Optional.empty();
        }
        return Optional.of(new Player(mContext, player));
    }

    public String name() {
        return eventCause();
    }
}
