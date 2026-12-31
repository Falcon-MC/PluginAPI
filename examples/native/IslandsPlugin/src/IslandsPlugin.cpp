#include <falcon/Falcon.hpp>

#include <cmath>
#include <cstdint>
#include <utility>

namespace {
    constexpr const char *GENERATOR = "islands:islands";
    constexpr const char *WORLD = "islands";
    constexpr int32_t SPACING = 64;
    constexpr int32_t SURFACE = 80;

    // the same answer for the same cell, whichever chunk asks: an island can lie across several
    uint32_t hash(int64_t seed, int32_t cellX, int32_t cellZ) {
        uint64_t value = (uint64_t) seed ^ ((uint64_t) (uint32_t) cellX << 32 | (uint32_t) cellZ);
        value = (value ^ (value >> 33)) * 0xff51afd7ed558ccdull;
        value = (value ^ (value >> 33)) * 0xc4ceb9fe1a85ec53ull;
        return (uint32_t) (value ^ (value >> 33));
    }

    // how thick the island of the cell is at x, z; 0 beside it
    int32_t thickness(int64_t seed, int32_t x, int32_t z) {
        const int32_t cellX = (int32_t) std::floor((double) x / SPACING);
        const int32_t cellZ = (int32_t) std::floor((double) z / SPACING);
        const double radius = 10.0 + hash(seed, cellX, cellZ) % 16;
        const double distance = std::hypot(x - (cellX * SPACING + SPACING / 2), z - (cellZ * SPACING + SPACING / 2));
        return distance >= radius ? 0 : 1 + (int32_t) ((radius - distance) * 0.8);
    }
}

class IslandsPlugin : public falcon::Plugin {
public:
    bool onEnable() override {
        falcon::WorldGenerator generator(GENERATOR);
        const uint16_t grass = generator.block("minecraft:grass_block");
        const uint16_t dirt = generator.block("minecraft:dirt");
        const uint16_t stone = generator.block("minecraft:stone");
        generator.biome("minecraft:plains");

        // runs on the server's chunk threads: it only reads what it captured by value
        generator.generate = [=](falcon::GeneratedChunk &chunk) {
            for (int32_t x = chunk.minX(); x < chunk.minX() + 16; x++) {
                for (int32_t z = chunk.minZ(); z < chunk.minZ() + 16; z++) {
                    const int32_t depth = thickness(chunk.seed(), x, z);
                    if (depth == 0)
                        continue;
                    chunk.fill(x, SURFACE - depth, SURFACE, z, stone);
                    chunk.fill(x, SURFACE - 3, SURFACE - 1, z, dirt);
                    chunk.setBlock(x, SURFACE, z, grass);
                }
            }
        };
        if (!falcon::Server::registerGenerator(std::move(generator)))
            return false;

        // made once; afterwards the world knows its generator
        if (!falcon::Server::loadWorld(WORLD) && !falcon::Server::createWorld(WORLD, GENERATOR))
            logger().warning("The world islands is not available");
        return true;
    }
};

FALCON_PLUGIN(IslandsPlugin)
