package falcon.api.event;

import falcon.api.Level;
import falcon.api.Vec3;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;

/** The world sends a particle to the players near it. */
public final class WorldParticleEvent extends Event {
    WorldParticleEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Level level() {
        return eventLevel();
    }

    public Vec3 position() {
        return eventPosition();
    }

    /** The id of the packet that carries it. */
    public int packetId() {
        return api().eventPacketId(mHandle);
    }

    /** A copy of its payload, read only. */
    public byte[] packet() {
        return eventPacketData();
    }

    /** The runtime ids of the players who get it, as a JSON array. */
    public String recipients() {
        return eventData();
    }

    /** Narrows or changes who gets it; ids of players elsewhere are skipped. */
    public void setRecipients(String json) {
        eventSetData(json);
    }
}
