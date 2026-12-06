package falcon.api.event;

import falcon.api.Player;
import falcon.api.ResourcePack;
import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.ArrayList;
import java.util.List;

/** The server is about to offer its resource packs to a joining player. Not cancellable. */
public final class PlayerResourcePackOfferEvent extends Event {
    PlayerResourcePackOfferEvent(PluginContext context, MemorySegment handle) {
        super(context, handle);
    }

    public Player player() {
        return eventPlayer();
    }

    /** Whether the player must accept the packs. */
    public boolean required() {
        return eventState();
    }

    /** A pack in the offer; the archive bytes are read by {@link #packData(int)}. */
    public record OfferedPack(String id, String name, String version, String contentKey, String sha256, long size) {
    }

    /** An entry of a replacement offer: the id of a pack already offered, or a new archive. */
    public record OfferEntry(String id, ResourcePack archive) {
        public static OfferEntry keep(String id) {
            return new OfferEntry(id, null);
        }

        public static OfferEntry archive(ResourcePack archive) {
            return new OfferEntry(null, archive);
        }
    }

    public List<OfferedPack> packs() {
        int count = api().eventResourcePackCount(mHandle);
        List<OfferedPack> packs = new ArrayList<>(Math.max(count, 0));
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment pack = arena.allocate(FalconAbi.OfferedResourcePack.LAYOUT);
            for (int index = 0; index < count; index++) {
                if (api().eventResourcePackAt(mHandle, index, pack) == 0) {
                    continue;
                }
                packs.add(new OfferedPack(text(pack, FalconAbi.OfferedResourcePack.ID),
                        text(pack, FalconAbi.OfferedResourcePack.NAME),
                        text(pack, FalconAbi.OfferedResourcePack.VERSION),
                        text(pack, FalconAbi.OfferedResourcePack.CONTENT_KEY),
                        text(pack, FalconAbi.OfferedResourcePack.SHA256),
                        pack.get(ValueLayout.JAVA_LONG, FalconAbi.OfferedResourcePack.SIZE)));
            }
        }
        return packs;
    }

    /** The zip bytes of the pack at index; empty for a bad index. */
    public byte[] packData(int index) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment pack = arena.allocate(FalconAbi.OfferedResourcePack.LAYOUT);
            if (api().eventResourcePackAt(mHandle, index, pack) == 0) {
                return new byte[0];
            }
            MemorySegment data = pack.get(ValueLayout.ADDRESS, FalconAbi.OfferedResourcePack.DATA);
            long size = pack.get(ValueLayout.JAVA_LONG, FalconAbi.OfferedResourcePack.DATA_SIZE);
            if (Interop.isNull(data) || size <= 0) {
                return new byte[0];
            }
            return data.reinterpret(size).toArray(ValueLayout.JAVA_BYTE);
        }
    }

    /** Replaces the offer for this player only; false when an archive is invalid, the offer then stays. */
    public boolean replaceOffer(List<OfferEntry> packs, boolean required) {
        if (packs.size() > 128) {
            return false;
        }
        try (Arena arena = Arena.ofConfined()) {
            long entrySize = FalconAbi.ResourcePackOfferEntry.LAYOUT.byteSize();
            MemorySegment entries = packs.isEmpty() ? MemorySegment.NULL
                    : arena.allocate(FalconAbi.ResourcePackOfferEntry.LAYOUT, packs.size());
            for (int index = 0; index < packs.size(); index++) {
                OfferEntry pack = packs.get(index);
                MemorySegment entry = entries.asSlice(index * entrySize, FalconAbi.ResourcePackOfferEntry.LAYOUT);
                entry.set(ValueLayout.ADDRESS, FalconAbi.ResourcePackOfferEntry.ID,
                        Interop.nullableText(arena, pack.id()));
                MemorySegment archive = entry.asSlice(FalconAbi.ResourcePackOfferEntry.ARCHIVE,
                        FalconAbi.ResourcePackDescriptor.LAYOUT);
                if (pack.archive() != null && pack.archive().data().length > 0) {
                    archive.set(ValueLayout.ADDRESS, FalconAbi.ResourcePackDescriptor.DATA,
                            arena.allocateFrom(ValueLayout.JAVA_BYTE, pack.archive().data()));
                    archive.set(ValueLayout.JAVA_INT, FalconAbi.ResourcePackDescriptor.SIZE,
                            pack.archive().data().length);
                    archive.set(ValueLayout.ADDRESS, FalconAbi.ResourcePackDescriptor.CONTENT_KEY,
                            Interop.nullableText(arena, pack.archive().contentKey()));
                }
            }
            return api().eventReplaceResourcePackOffer(mHandle, entries, packs.size(), required ? 1 : 0) != 0;
        }
    }

    private static String text(MemorySegment pack, long offset) {
        return Interop.string(pack.get(ValueLayout.ADDRESS, offset));
    }
}
