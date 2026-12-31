package falcon.api.world;

import falcon.api.internal.FalconAbi;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

/** A world generator, given to Server.registerGenerator. */
public final class WorldGenerator {
    /** statesJson is empty for the default states. */
    public record PaletteBlock(String name, String statesJson) {
    }

    private final String mName;
    private final List<PaletteBlock> mBlocks = new ArrayList<>();
    private final List<String> mBiomes = new ArrayList<>();
    private ChunkHandler mOnGenerate;

    public WorldGenerator(String name) {
        mName = name;
    }

    public String name() {
        return mName;
    }

    /** Adds a block to the ones the handler may place, and returns what to place it with. */
    public int block(String name) {
        return block(name, "");
    }

    public int block(String name, String statesJson) {
        if (mBlocks.size() >= FalconAbi.GENERATOR_MAX_BLOCKS) {
            throw new IllegalStateException("A generator has too many blocks");
        }
        mBlocks.add(new PaletteBlock(name, statesJson));
        return mBlocks.size();
    }

    /** The first one added is the biome of every column setBiome leaves alone. */
    public int biome(String name) {
        if (mBiomes.size() >= FalconAbi.GENERATOR_MAX_BIOMES) {
            throw new IllegalStateException("A generator has too many biomes");
        }
        mBiomes.add(name);
        return mBiomes.size() - 1;
    }

    public List<PaletteBlock> blocks() {
        return Collections.unmodifiableList(mBlocks);
    }

    public List<String> biomes() {
        return Collections.unmodifiableList(mBiomes);
    }

    public ChunkHandler onGenerate() {
        return mOnGenerate;
    }

    public WorldGenerator onGenerate(ChunkHandler onGenerate) {
        mOnGenerate = onGenerate;
        return this;
    }
}
