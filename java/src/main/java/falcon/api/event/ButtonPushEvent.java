package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Entity;
import falcon.api.Level;
import falcon.api.Player;
import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** A button was pushed; the source is empty for a projectile or a command. */
public final class ButtonPushEvent extends Event {
    ButtonPushEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    public Optional<Entity> source() {
        return optionalEntity(api().eventEntity(mHandle));
    }

    public Optional<Player> player() {
        MemorySegment player = api().eventPlayer(mHandle);
        if (Interop.isNull(player)) {
            return Optional.empty();
        }
        return Optional.of(new Player(mContext, player));
    }
}
