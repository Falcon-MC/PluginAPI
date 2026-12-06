package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Entity;
import falcon.api.Level;
import falcon.api.Player;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** Frost walker freezes the liquid around a player. */
public final class EntityFrostWalkerEvent extends Event {
    EntityFrostWalkerEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    public Entity entity() {
        return eventEntity();
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos center() {
        return eventBlockPosition();
    }

    public int radius() {
        return (int) eventAmount();
    }

    /** A negative radius cancels it; capped at 64. */
    public void setRadius(int value) {
        eventSetAmount(value);
    }

    /** JSON {"liquid": the block it freezes, "target": the block it becomes}. */
    public String blocks() {
        return eventData();
    }

    /** Changes both blocks; JSON the server cannot read cancels it. */
    public void setBlocks(String json) {
        eventSetData(json);
    }
}
