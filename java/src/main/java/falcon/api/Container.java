package falcon.api;

import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.NativeApi;
import falcon.api.internal.PluginContext;
import falcon.api.internal.Upcalls;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.invoke.MethodHandles;
import java.util.Optional;
import java.util.function.BiConsumer;

/**
 * Slots kept in memory and shown to any number of players at once: what one of them moves, the others see. It lives
 * until {@link #close()} or until the plugin is disabled. Server thread only. Made by {@link Server#createContainer}.
 */
public final class Container implements AutoCloseable {
    public static final int MAX_SIZE = FalconAbi.CONTAINER_MAX_SIZE;

    private static final MemorySegment CONTAINER_CLOSE = Upcalls.stub(MethodHandles.lookup(), "onContainerClose",
            FalconAbi.CONTAINER_CLOSE_HANDLER);
    private final PluginContext mContext;
    private MemorySegment mHandle;

    private Container(PluginContext context, MemorySegment handle) {
        mContext = context;
        mHandle = handle;
    }

    static Optional<Container> create(PluginContext context, int size) {
        MemorySegment handle = api().containerCreate(context.handle(), size);
        return Interop.isNull(handle) ? Optional.empty() : Optional.of(new Container(context, handle));
    }

    /** 0 once it is closed. */
    public int size() {
        return api().containerSize(mHandle);
    }

    /** A copy of the slot contents. */
    public Optional<Item> item(int slot) {
        return Item.adopt(api().containerItem(mHandle, slot));
    }

    /** Every player looking at it sees the change at the end of the tick; null clears the slot. */
    public boolean setItem(int slot, Item item) {
        return api().containerSetItem(mHandle, slot, item == null ? MemorySegment.NULL : item.handle()) != 0;
    }

    /** Whether the player's game version has the virtual container screen, 1.26.70 and up. */
    public static boolean supportedBy(Player player) {
        return api().playerSupportsContainers(player.handle()) != 0;
    }

    /**
     * Shows it in the game's own chest style screen, without a block or an entity behind it. The handler runs once,
     * only when the screen opened; it may be null.
     */
    public ContainerOpenResult open(Player player, String title, BiConsumer<Player, ContainerCloseReason> onClose) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment token = onClose == null ? MemorySegment.NULL
                    : Upcalls.register(new ContainerClose(mContext, onClose));
            int result = FalconAbi.CONTAINER_INVALID;
            try {
                result = api().playerOpenContainer(mContext.handle(), player.handle(), mHandle,
                        title == null ? MemorySegment.NULL : Interop.text(arena, title),
                        onClose == null ? MemorySegment.NULL : CONTAINER_CLOSE, token);
                return ContainerOpenResult.of(result);
            } finally {
                if (result != FalconAbi.CONTAINER_OPENED && onClose != null) {
                    Upcalls.release(token, ContainerClose.class);
                }
            }
        }
    }

    /**
     * Shows it in a screen drawn from a block or an entity the client knows, as {@link Player#openWindow} does.
     * Returns the window, 0 while another one is open.
     */
    public int openWindow(Player player, int containerType, BlockPos position, long actorUniqueId,
                          BiConsumer<Player, Integer> onClose) {
        return player.openWindow(containerType, position, actorUniqueId, 0, onClose,
                descriptor -> api().playerOpenContainerWindow(mContext.handle(), player.handle(), mHandle, descriptor));
    }

    /** Closes the player's screen on this container, opened either way. */
    public boolean close(Player player) {
        return api().playerCloseContainer(player.handle(), mHandle) != 0;
    }

    /**
     * Destroys it: the screens showing it close and their handlers still run. Nothing happens the second time; a closed
     * container has no size and no items, and opens nowhere.
     */
    @Override
    public void close() {
        MemorySegment handle = mHandle;
        if (Interop.isNull(handle)) {
            return;
        }
        // first: a close handler may come back here, and another container may take the address
        mHandle = MemorySegment.NULL;
        api().containerDestroy(mContext.handle(), handle);
    }

    private record ContainerClose(PluginContext context, BiConsumer<Player, ContainerCloseReason> handler) {
    }

    private static void onContainerClose(MemorySegment player, int reason, MemorySegment token) {
        ContainerClose close = Upcalls.release(token, ContainerClose.class);
        if (close != null) {
            close.context().guard("Container close handler threw", () -> close.handler()
                    .accept(new Player(close.context(), player), ContainerCloseReason.of(reason)));
        }
    }

    private static NativeApi api() {
        return Interop.api();
    }
}
