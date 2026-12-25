package falcon.api.event;

import falcon.api.BlockPos;
import falcon.api.Effect;
import falcon.api.Entity;
import falcon.api.Item;
import falcon.api.Level;
import falcon.api.Player;
import falcon.api.Vec3;
import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.NativeApi;
import falcon.api.internal.PluginContext;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

public abstract class Event {
    final PluginContext mContext;
    final MemorySegment mHandle;

    Event(PluginContext context, MemorySegment handle) {
        mContext = context;
        mHandle = handle;
    }

    /** One of the FALCON_EVENT_* values, as FalconAbi.EVENT_*. */
    public int type() {
        return api().eventType(mHandle);
    }

    public boolean isCancellable() {
        return api().eventIsCancellable(mHandle) != 0;
    }

    public boolean isCancelled() {
        return api().eventIsCancelled(mHandle) != 0;
    }

    public void setCancelled(boolean cancelled) {
        api().eventSetCancelled(mHandle, cancelled ? 1 : 0);
    }

    public void cancel() {
        setCancelled(true);
    }

    public MemorySegment handle() {
        return mHandle;
    }

    static NativeApi api() {
        return Interop.api();
    }

    Player eventPlayer() {
        return new Player(mContext, api().eventPlayer(mHandle));
    }

    Entity eventEntity() {
        return new Entity(mContext, api().eventEntity(mHandle));
    }

    Optional<Player> optionalPlayer() {
        MemorySegment player = api().eventPlayer(mHandle);
        return Interop.isNull(player) ? Optional.empty() : Optional.of(new Player(mContext, player));
    }

    String eventName() {
        return Interop.string(api().eventName(mHandle));
    }

    String eventData() {
        return Interop.string(api().eventData(mHandle));
    }

    void eventSetData(String data) {
        try (Arena arena = Arena.ofConfined()) {
            api().eventSetData(mHandle, Interop.text(arena, data));
        }
    }

    byte[] eventPacketData() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment length = arena.allocate(ValueLayout.JAVA_INT);
            MemorySegment data = api().eventPacketData(mHandle, length);
            int size = length.get(ValueLayout.JAVA_INT, 0);
            if (Interop.isNull(data) || size <= 0) {
                return new byte[0];
            }
            return data.reinterpret(Integer.toUnsignedLong(size)).toArray(ValueLayout.JAVA_BYTE);
        }
    }

    void eventSetPacketData(byte[] data) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment bytes = data.length == 0 ? MemorySegment.NULL
                    : arena.allocateFrom(ValueLayout.JAVA_BYTE, data);
            api().eventSetPacketData(mHandle, bytes, data.length);
        }
    }

    Optional<Entity> optionalEntity(MemorySegment entity) {
        if (Interop.isNull(entity)) {
            return Optional.empty();
        }
        return Optional.of(new Entity(mContext, entity));
    }

    Level eventLevel() {
        return new Level(mContext, api().eventLevel(mHandle));
    }

    Item eventItem() {
        return Item.borrow(api().eventItem(mHandle));
    }

    BlockPos eventBlockPosition() {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.blockPos(api().eventBlockPosition(arena, mHandle));
        }
    }

    String eventBlockName() {
        return Interop.string(api().eventBlockName(mHandle));
    }

    String eventMessage() {
        return Interop.string(api().eventMessage(mHandle));
    }

    String eventChatChannel() {
        return Interop.string(api().eventChatChannel(mHandle));
    }

    void eventSetMessage(String message) {
        try (Arena arena = Arena.ofConfined()) {
            api().eventSetMessage(mHandle, Interop.text(arena, message));
        }
    }

    boolean eventMessageIsDefault() {
        return api().eventMessageIsDefault(mHandle) != 0;
    }

    String eventCause() {
        return Interop.string(api().eventCause(mHandle));
    }

    Vec3 eventFrom() {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.vec3(api().eventFrom(arena, mHandle));
        }
    }

    Vec3 eventTo() {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.vec3(api().eventTo(arena, mHandle));
        }
    }

    void eventSetTo(Vec3 position) {
        try (Arena arena = Arena.ofConfined()) {
            api().eventSetTo(mHandle, Interop.vec3(arena, position));
        }
    }

    Vec3 eventPosition() {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.vec3(api().eventPosition(arena, mHandle));
        }
    }

    boolean eventState() {
        return api().eventState(mHandle) != 0;
    }

    double eventAmount() {
        return api().eventAmount(mHandle);
    }

    void eventSetAmount(double amount) {
        api().eventSetAmount(mHandle, amount);
    }

    double eventPreviousAmount() {
        return api().eventPreviousAmount(mHandle);
    }

    String eventPreviousBlockName() {
        return Interop.string(api().eventPreviousBlockName(mHandle));
    }

    int eventChunkX() {
        return api().eventChunkX(mHandle);
    }

    int eventChunkZ() {
        return api().eventChunkZ(mHandle);
    }

    int eventSourceSlot() {
        return api().eventSourceSlot(mHandle);
    }

    int eventDestinationSlot() {
        return api().eventDestinationSlot(mHandle);
    }

    int eventBlockFace() {
        return api().eventBlockFace(mHandle);
    }

    List<BlockPos> eventBlocks() {
        int count = api().eventBlockCount(mHandle);
        List<BlockPos> result = new ArrayList<>(Math.max(count, 0));
        try (Arena arena = Arena.ofConfined()) {
            for (int index = 0; index < count; index++) {
                result.add(Interop.blockPos(api().eventBlockAt(arena, mHandle, index)));
            }
        }
        return result;
    }

    Optional<Entity> eventAttacker() {
        return optionalEntity(api().eventAttacker(mHandle));
    }

    Optional<Entity> eventTarget() {
        return optionalEntity(api().eventTarget(mHandle));
    }

    List<Item> eventDrops() {
        int count = api().eventDropCount(mHandle);
        List<Item> drops = new ArrayList<>(count);
        for (int index = 0; index < count; index++) {
            drops.add(Item.borrow(api().eventDropAt(mHandle, index)));
        }
        return drops;
    }

    void eventSetDrops(List<Item> drops) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment items = drops.isEmpty() ? MemorySegment.NULL
                    : arena.allocate(ValueLayout.ADDRESS, drops.size());
            for (int index = 0; index < drops.size(); index++) {
                Item item = drops.get(index);
                items.setAtIndex(ValueLayout.ADDRESS, index, item == null ? MemorySegment.NULL : item.handle());
            }
            api().eventSetDrops(mHandle, items, drops.size());
        }
    }

    Effect eventEffect() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment out = arena.allocate(FalconAbi.Effect.LAYOUT);
            api().eventEffect(mHandle, out);
            return Effect.read(out);
        }
    }

    String eventWorldName() {
        return Interop.string(api().eventWorldName(mHandle));
    }

    Item eventResult() {
        return Item.borrow(api().eventResult(mHandle));
    }

    void eventSetResult(Item item) {
        api().eventSetResult(mHandle, item.handle());
    }
}
