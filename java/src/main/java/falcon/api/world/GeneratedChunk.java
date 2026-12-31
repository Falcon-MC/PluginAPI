package falcon.api.world;

import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;

/**
 * The chunk a generator fills, all air to start with. Coordinates are those of the world, and a place outside the chunk
 * throws. It is only valid while the handler runs.
 */
public final class GeneratedChunk {
    private final long mSeed;
    private final int mChunkX;
    private final int mChunkZ;
    private final int mMinY;
    private final int mHeight;
    private final MemorySegment mBlocks;
    private final MemorySegment mBiomes;

    /** Made by the server. */
    public GeneratedChunk(long seed, int chunkX, int chunkZ, int minY, int height, MemorySegment blocks,
                          MemorySegment biomes) {
        mSeed = seed;
        mChunkX = chunkX;
        mChunkZ = chunkZ;
        mMinY = minY;
        mHeight = height;
        mBlocks = blocks;
        mBiomes = biomes;
    }

    /** The seed of the world. */
    public long seed() {
        return mSeed;
    }

    public int chunkX() {
        return mChunkX;
    }

    public int chunkZ() {
        return mChunkZ;
    }

    /** The lowest block x of the chunk; it goes to minX() + 15. */
    public int minX() {
        return mChunkX * 16;
    }

    public int minZ() {
        return mChunkZ * 16;
    }

    public int minY() {
        return mMinY;
    }

    public int maxY() {
        return mMinY + mHeight - 1;
    }

    /** block: what {@link WorldGenerator#block} returned, 0 for air. */
    public void setBlock(int x, int y, int z, int block) {
        fill(x, y, y, z, block);
    }

    /** The blocks of a column from one height to another, both included. */
    public void fill(int x, int fromY, int toY, int z, int block) {
        if (block < 0 || block > 0xffff) {
            throw new IllegalArgumentException("No generator block " + block);
        }
        if (fromY > toY) {
            return;
        }
        checkHeight(fromY);
        checkHeight(toY);
        long column = (long) column(x, z) * mHeight - mMinY;
        for (int y = fromY; y <= toY; y++) {
            mBlocks.setAtIndex(ValueLayout.JAVA_SHORT, column + y, (short) block);
        }
    }

    public int block(int x, int y, int z) {
        checkHeight(y);
        return Short.toUnsignedInt(mBlocks.getAtIndex(ValueLayout.JAVA_SHORT,
                (long) column(x, z) * mHeight + (y - mMinY)));
    }

    /** biome: what {@link WorldGenerator#biome} returned. */
    public void setBiome(int x, int z, int biome) {
        if (biome < 0 || biome > 0xff) {
            throw new IllegalArgumentException("No generator biome " + biome);
        }
        mBiomes.set(ValueLayout.JAVA_BYTE, column(x, z), (byte) biome);
    }

    private void checkHeight(int y) {
        if (y < mMinY || y > maxY()) {
            throw new IndexOutOfBoundsException("y " + y + " is outside the world");
        }
    }

    private int column(int x, int z) {
        int localX = x - minX();
        int localZ = z - minZ();
        if (localX < 0 || localX > 15 || localZ < 0 || localZ > 15) {
            throw new IndexOutOfBoundsException(x + ", " + z + " is outside the chunk");
        }
        return localX * 16 + localZ;
    }
}
