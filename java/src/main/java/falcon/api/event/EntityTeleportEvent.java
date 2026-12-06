package falcon.api.event;

import falcon.api.Entity;
import falcon.api.Level;
import falcon.api.Vec3;
import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.Optional;

/**
 * An entity other than a player is moved by an end gateway, a pet following its owner or a plugin; cancellable.
 */
public final class EntityTeleportEvent extends Event {
    EntityTeleportEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Entity entity() {
        return eventEntity();
    }

    public Vec3 from() {
        return eventFrom();
    }

    public Vec3 to() {
        return eventTo();
    }

    public void setTo(Vec3 position) {
        eventSetTo(position);
    }

    public String cause() {
        return eventCause();
    }

    /** The destination level when the teleport changes level; empty within the same level. */
    public Optional<Level> level() {
        MemorySegment destination = api().eventLevel(mHandle);
        return Interop.isNull(destination) ? Optional.empty() : Optional.of(new Level(mContext, destination));
    }

    /** Sends the teleport to another level; false when this teleport has no destination level. */
    public boolean setLevel(Level level) {
        return api().eventSetTeleportLevel(mHandle, level.handle()) != 0;
    }
}
