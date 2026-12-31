package falcon.api.world;

/**
 * Fills a chunk. It runs on several of the server's threads at once and may only depend on the chunk it gets: no
 * player, entity or level there, and nothing it changes may be shared without a lock.
 */
@FunctionalInterface
public interface ChunkHandler {
    void generate(GeneratedChunk chunk);
}
