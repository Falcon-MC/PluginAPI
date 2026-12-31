#pragma once

#include "falcon/Api.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace falcon {
    /** The chunk a generator fills, all air to start with. Coordinates are those of the world. */
    class GeneratedChunk {
    public:
        GeneratedChunk(const FalconChunkRequest &request, uint16_t *blocks, uint8_t *biomes)
                : mRequest(request), mBlocks(blocks), mBiomes(biomes) {}

        int64_t seed() const {
            return mRequest.seed;
        }

        int32_t chunkX() const {
            return mRequest.chunkX;
        }

        int32_t chunkZ() const {
            return mRequest.chunkZ;
        }

        /** The lowest block x of the chunk; it goes to minX() + 15. */
        int32_t minX() const {
            return mRequest.chunkX * 16;
        }

        int32_t minZ() const {
            return mRequest.chunkZ * 16;
        }

        int32_t minY() const {
            return mRequest.minY;
        }

        int32_t maxY() const {
            return mRequest.minY + (int32_t) mRequest.height - 1;
        }

        /** block: what WorldGenerator::block returned, 0 for air. Throws outside the chunk. */
        void setBlock(int32_t x, int32_t y, int32_t z, uint16_t block) {
            fill(x, y, y, z, block);
        }

        /** The blocks of a column from one height to another, both included. */
        void fill(int32_t x, int32_t fromY, int32_t toY, int32_t z, uint16_t block) {
            if (fromY > toY)
                return;
            if (fromY < minY() || toY > maxY())
                throw std::out_of_range("a generator wrote below or above the world");
            uint16_t *column = mBlocks + columnIndex(x, z) * mRequest.height;
            for (int32_t y = fromY; y <= toY; y++)
                column[y - mRequest.minY] = block;
        }

        uint16_t block(int32_t x, int32_t y, int32_t z) const {
            if (y < minY() || y > maxY())
                throw std::out_of_range("a generator read below or above the world");
            return mBlocks[columnIndex(x, z) * mRequest.height + (size_t) (y - mRequest.minY)];
        }

        /** biome: what WorldGenerator::biome returned. */
        void setBiome(int32_t x, int32_t z, uint8_t biome) {
            mBiomes[columnIndex(x, z)] = biome;
        }

    private:
        size_t columnIndex(int32_t x, int32_t z) const {
            const int64_t localX = (int64_t) x - minX();
            const int64_t localZ = (int64_t) z - minZ();
            if (localX < 0 || localX > 15 || localZ < 0 || localZ > 15)
                throw std::out_of_range("a generator left its chunk");
            return (size_t) (localX * 16 + localZ);
        }

        const FalconChunkRequest &mRequest;
        uint16_t *mBlocks;
        uint8_t *mBiomes;
    };

    /**
     * A world generator, given to Server::registerGenerator. generate runs on several of the server's threads at once
     * and may only depend on the chunk it gets: no player, entity or level there, and nothing it changes may be shared
     * without a lock.
     */
    struct WorldGenerator {
        explicit WorldGenerator(std::string generatorName) : name(std::move(generatorName)) {}

        /** Adds a block to the ones generate may place, and returns what to place it with. */
        uint16_t block(const std::string &blockName, const std::string &statesJson = std::string()) {
            if (blocks.size() >= FALCON_GENERATOR_MAX_BLOCKS)
                throw std::length_error("a generator has too many blocks");
            blocks.emplace_back(blockName, statesJson);
            return (uint16_t) blocks.size();
        }

        /** The first one added is the biome of every column setBiome leaves alone. */
        uint8_t biome(const std::string &biomeName) {
            if (biomes.size() >= FALCON_GENERATOR_MAX_BIOMES)
                throw std::length_error("a generator has too many biomes");
            biomes.push_back(biomeName);
            return (uint8_t) (biomes.size() - 1);
        }

        std::string name;
        std::vector<std::pair<std::string, std::string>> blocks;
        std::vector<std::string> biomes;
        std::function<void(GeneratedChunk &chunk)> generate;
    };
}
