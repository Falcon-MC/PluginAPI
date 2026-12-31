package falcon.api.middleware;

import falcon.api.Player;
import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.Optional;

/** What waits, and the player it belongs to. */
public final class MiddlewareContext {
    private final PluginContext mContext;
    private final long mPlayerId;
    private final MiddlewareStep mStep;
    private final int mPacketId;
    private final byte[] mData;

    MiddlewareContext(PluginContext context, long playerId, MiddlewareStep step, int packetId, byte[] data) {
        mContext = context;
        mPlayerId = playerId;
        mStep = step;
        mPacketId = packetId;
        mData = data;
    }

    public MiddlewareStep step() {
        return mStep;
    }

    /** 0 at LOGIN and SPAWN. */
    public int packetId() {
        return mPacketId;
    }

    /** The bytes after the header, empty at LOGIN and SPAWN. */
    public byte[] data() {
        return mData.clone();
    }

    /** The runtime id, the same until the player leaves. */
    public long playerId() {
        return mPlayerId;
    }

    /** Empty once the player left; server thread only. */
    public Optional<Player> player() {
        MemorySegment entity = Interop.api().serverEntity(mPlayerId);
        MemorySegment player = Interop.isNull(entity) ? entity : Interop.api().entityPlayer(entity);
        return Interop.isNull(player) ? Optional.empty() : Optional.of(new Player(mContext, player));
    }
}
