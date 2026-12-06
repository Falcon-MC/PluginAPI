package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Item;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A brewing stand burns a fuel item. */
public final class BrewingFuelUseEvent extends Event {
    BrewingFuelUseEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** The fuel stack in the stand, borrowed for the event. */
    public Item fuel() {
        return eventItem();
    }

    /** The brews this fuel gives. */
    public int fuelTime() {
        return (int) eventAmount();
    }

    /** 0 or less cancels the use; capped at 32767. */
    public void setFuelTime(int value) {
        eventSetAmount(value);
    }
}
