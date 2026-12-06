package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** Farmland becomes wetter or drier. */
public final class FarmlandHydrationChangeEvent extends Event {
    FarmlandHydrationChangeEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** The new moisture, 0 to 7. */
    public int moisture() {
        return (int) eventAmount();
    }

    public void setMoisture(int value) {
        eventSetAmount(value);
    }

    public int previousMoisture() {
        return (int) eventPreviousAmount();
    }
}
