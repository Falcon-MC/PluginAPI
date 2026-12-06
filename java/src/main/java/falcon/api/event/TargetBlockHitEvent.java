package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Entity;
import falcon.api.Level;
import falcon.api.Vec3;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A projectile hit a target block. */
public final class TargetBlockHitEvent extends Event {
    TargetBlockHitEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    public Vec3 hit() {
        return eventPosition();
    }

    public int power() {
        return (int) eventAmount();
    }

    public int previousPower() {
        return (int) eventPreviousAmount();
    }

    public Entity projectile() {
        return eventEntity();
    }
}
