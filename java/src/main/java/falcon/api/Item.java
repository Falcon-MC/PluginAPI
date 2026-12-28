package falcon.api;

import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.NativeApi;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.ref.Cleaner;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;
import java.util.OptionalInt;

/**
 * An item stack. An owned item (created, copied or read from an inventory) is freed by {@link #close()}, or else
 * on the server thread some time after it is no longer reachable. A borrowed item (from an event or a custom item
 * handler) belongs to the server and must not be kept after the handler returns.
 */
public final class Item implements AutoCloseable {
    private static final Cleaner CLEANER = Cleaner.create();

    private MemorySegment mHandle;
    private final boolean mOwned;
    private final Owner mOwner;
    private final Cleaner.Cleanable mCleanable;

    private Item(MemorySegment handle, boolean owned) {
        mHandle = handle;
        mOwned = owned;
        mOwner = owned ? new Owner(handle) : null;
        mCleanable = owned ? CLEANER.register(this, mOwner) : null;
    }

    // runs on the cleaner thread: the stack is queued and freed on the server thread
    private static final class Owner implements Runnable {
        private volatile MemorySegment mHandle;

        Owner(MemorySegment handle) {
            mHandle = handle;
        }

        @Override
        public void run() {
            MemorySegment handle = mHandle;
            mHandle = null;
            if (handle != null) {
                Interop.releaseLater(handle);
            }
        }
    }

    public static Optional<Item> create(String identifier) {
        return create(identifier, 1);
    }

    public static Optional<Item> create(String identifier, int count) {
        try (Arena arena = Arena.ofConfined()) {
            return adopt(api().itemCreate(Interop.text(arena, identifier), count));
        }
    }

    public static Optional<Item> adopt(MemorySegment handle) {
        if (Interop.isNull(handle)) {
            return Optional.empty();
        }
        return Optional.of(new Item(handle, true));
    }

    // an empty stack is freed at once: nobody would close it
    static Optional<Item> adoptFilled(MemorySegment handle) {
        Optional<Item> item = adopt(handle);
        if (item.isPresent() && item.get().isEmpty()) {
            item.get().close();
            return Optional.empty();
        }
        return item;
    }

    public static Item borrow(MemorySegment handle) {
        return new Item(handle == null ? MemorySegment.NULL : handle, false);
    }

    /**
     * The item's tag as little-endian NBT, the game's save format; empty for an item without one.
     */
    public byte[] nbt() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment length = arena.allocate(ValueLayout.JAVA_INT);
            MemorySegment data = api().itemNbt(mHandle, length);
            int size = length.get(ValueLayout.JAVA_INT, 0);
            if (Interop.isNull(data) || size <= 0) {
                return new byte[0];
            }
            return data.reinterpret(size).toArray(ValueLayout.JAVA_BYTE);
        }
    }

    /**
     * Replaces the item's tag; empty data removes it. Returns false when the data is not a little-endian NBT
     * compound.
     */
    public boolean setNbt(byte[] data) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment bytes = data.length == 0 ? MemorySegment.NULL : arena.allocateFrom(ValueLayout.JAVA_BYTE,
                    data);
            return api().itemSetNbt(mHandle, bytes, data.length) != 0;
        }
    }

    public Optional<Item> copy() {
        if (Interop.isNull(mHandle)) {
            return Optional.empty();
        }
        return adopt(api().itemCopy(mHandle));
    }

    @Override
    public void close() {
        if (!mOwned || Interop.isNull(mHandle)) {
            return;
        }
        mOwner.mHandle = null;
        mCleanable.clean();
        api().itemDestroy(mHandle);
        mHandle = MemorySegment.NULL;
    }

    public boolean valid() {
        return !Interop.isNull(mHandle);
    }

    public boolean owned() {
        return mOwned;
    }

    public boolean isEmpty() {
        return Interop.isNull(mHandle) || api().itemIsEmpty(mHandle) != 0;
    }

    public String identifier() {
        return Interop.string(api().itemIdentifier(mHandle));
    }

    public int count() {
        return api().itemCount(mHandle);
    }

    public int maxStackSize() {
        return api().itemMaxStackSize(mHandle);
    }

    public int maxDurability() {
        return api().itemMaxDurability(mHandle);
    }

    public void setCount(int count) {
        api().itemSetCount(mHandle, count);
    }

    public int damage() {
        return api().itemDamage(mHandle);
    }

    public void setDamage(int damage) {
        api().itemSetDamage(mHandle, damage);
    }

    /** The custom name; "" when the item has none, see {@link #hasCustomName()}. */
    public String customName() {
        return Interop.string(api().itemCustomName(mHandle));
    }

    public boolean hasCustomName() {
        return !Interop.isNull(api().itemCustomName(mHandle));
    }

    public void setCustomName(String name) {
        try (Arena arena = Arena.ofConfined()) {
            api().itemSetCustomName(mHandle, Interop.text(arena, name));
        }
    }

    public List<String> lore() {
        int count = api().itemLoreCount(mHandle);
        List<String> lines = new ArrayList<>(count);
        for (int index = 0; index < count; index++) {
            lines.add(Interop.string(api().itemLore(mHandle, index)));
        }
        return lines;
    }

    public void setLore(List<String> lines) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment values = MemorySegment.NULL;
            if (!lines.isEmpty()) {
                values = arena.allocate(ValueLayout.ADDRESS, lines.size());
                for (int index = 0; index < lines.size(); index++) {
                    values.setAtIndex(ValueLayout.ADDRESS, index, Interop.text(arena, lines.get(index)));
                }
            }
            api().itemSetLore(mHandle, values, lines.size());
        }
    }

    public int enchantmentLevel(int enchantment) {
        return api().itemEnchantmentLevel(mHandle, enchantment);
    }

    public void setEnchantmentLevel(int enchantment, int level) {
        api().itemSetEnchantmentLevel(mHandle, enchantment, level);
    }

    public ItemNetworkIds networkIds() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment blockId = arena.allocate(ValueLayout.JAVA_INT);
            int itemId = api().itemNetworkId(handle(), blockId);
            return new ItemNetworkIds(itemId, blockId.get(ValueLayout.JAVA_INT, 0));
        }
    }

    public boolean unbreakable() {
        return api().itemFlag(mHandle, FalconAbi.ITEM_UNBREAKABLE) != 0;
    }

    public boolean setUnbreakable(boolean unbreakable) {
        return api().itemSetFlag(mHandle, FalconAbi.ITEM_UNBREAKABLE, unbreakable ? 1 : 0) != 0;
    }

    public boolean keepOnDeath() {
        return api().itemFlag(mHandle, FalconAbi.ITEM_KEEP_ON_DEATH) != 0;
    }

    public boolean setKeepOnDeath(boolean keep) {
        return api().itemSetFlag(mHandle, FalconAbi.ITEM_KEEP_ON_DEATH, keep ? 1 : 0) != 0;
    }

    public ItemLock lockMode() {
        return ItemLock.of(api().itemLockMode(mHandle));
    }

    public boolean setLockMode(ItemLock mode) {
        return api().itemSetLockMode(mHandle, mode.value()) != 0;
    }

    public List<String> blockList(ItemBlockList list) {
        List<String> blocks = new ArrayList<>();
        int count = api().itemBlockListCount(mHandle, list.value());
        for (int index = 0; index < count; index++) {
            blocks.add(Interop.string(api().itemBlockListAt(mHandle, list.value(), index)));
        }
        return blocks;
    }

    /** Replaces the list; false and no change when a block is unknown. */
    public boolean setBlockList(ItemBlockList list, List<String> blocks) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment names = arena.allocate(ValueLayout.ADDRESS, Math.max(blocks.size(), 1));
            for (int index = 0; index < blocks.size(); index++) {
                names.setAtIndex(ValueLayout.ADDRESS, index, Interop.text(arena, blocks.get(index)));
            }
            return api().itemSetBlockList(mHandle, list.value(), names, blocks.size()) != 0;
        }
    }

    /** 0xRRGGBB of dyed leather armour and the like. */
    public OptionalInt dyeColor() {
        long color = api().itemDyeColor(mHandle);
        return color < 0 ? OptionalInt.empty() : OptionalInt.of((int) color);
    }

    /** -1 clears the colour. */
    public boolean setDyeColor(int color) {
        return api().itemSetDyeColor(mHandle, color < 0 ? -1L : (long) color) != 0;
    }

    /** Whether an enchanting table or an anvil would accept the enchantment at that level. */
    public boolean canEnchant(int enchantment, int level) {
        return api().itemCanEnchant(mHandle, enchantment, level) != 0;
    }

    public MemorySegment handle() {
        return mHandle;
    }

    private static NativeApi api() {
        return Interop.api();
    }
}
