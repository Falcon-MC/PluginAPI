package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Level;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** A pressure plate changes its signal. */
public final class PressurePlateUpdateEvent extends Event {
    PressurePlateUpdateEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public BlockPos position() {
        return eventBlockPosition();
    }

    /** The new signal strength. */
    public int strength() {
        return (int) eventAmount();
    }

    public int previousStrength() {
        return (int) eventPreviousAmount();
    }

    /** JSON {"block": the plate after the update, "entities": [runtime ids on it]}. */
    public String update() {
        return eventData();
    }

    /** Replaces the plate state with the "block" key; an unreadable block drops the update. */
    public void setUpdate(String json) {
        eventSetData(json);
    }
}
