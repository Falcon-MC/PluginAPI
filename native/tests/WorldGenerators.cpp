#include "falcon/Server.hpp"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
    FalconGeneratorDescriptor registered{};
    std::vector<std::string> palette;
    std::string logged;
    std::string created;

    void require(bool condition, const char *message) {
        if (!condition)
            throw std::runtime_error(message);
    }

    int registerGenerator(FalconPlugin *, const FalconGeneratorDescriptor *descriptor) {
        registered = *descriptor;
        palette.clear();
        for (uint32_t index = 0; index < descriptor->blockCount; index++) {
            const FalconGeneratorBlock &block = descriptor->blocks[index];
            palette.push_back(std::string(block.name) + (block.statesJson == nullptr ? "" : block.statesJson));
        }
        return 1;
    }
}

int main() {
    FalconServerApi api{};
    api.size = sizeof(api);
    api.log = [](FalconPlugin *, FalconLogLevel, const char *message) { logged = message; };
    api.registerGenerator = &registerGenerator;
    api.serverCreateWorld = [](const char *name, const char *seed, const char *generator) {
        created = std::string(name) + "/" + (seed == nullptr ? "random" : seed) + "/" + generator;
        return 1;
    };
    falcon::detail::gApi = &api;
    falcon::detail::gPlugin = reinterpret_cast<FalconPlugin *>(&api);

    falcon::WorldGenerator generator("test:terrain");
    require(!falcon::Server::registerGenerator(generator), "a generator without a handler was registered");
    const uint16_t stone = generator.block("minecraft:stone");
    const uint16_t log = generator.block("minecraft:oak_log", "{\"pillar_axis\":\"x\"}");
    const uint8_t plains = generator.biome("minecraft:plains");
    const uint8_t desert = generator.biome("minecraft:desert");
    generator.generate = [=](falcon::GeneratedChunk &chunk) {
        if (chunk.seed() == 13)
            chunk.setBlock(chunk.minX() + 16, 0, chunk.minZ(), stone);
        if (chunk.seed() == 14)
            chunk.setBlock(chunk.minX(), chunk.maxY() + 1, chunk.minZ(), stone);
        chunk.fill(chunk.minX() + 2, chunk.minY(), chunk.minY() + 3, chunk.minZ() + 1, stone);
        chunk.setBlock(chunk.minX() + 15, chunk.maxY(), chunk.minZ() + 15, log);
        chunk.setBiome(chunk.minX() + 1, chunk.minZ(), desert);
    };
    require(falcon::Server::registerGenerator(generator), "the generator was refused");
    require(std::string(registered.name) == "test:terrain" && stone == 1 && log == 2 && plains == 0 && desert == 1
            && palette == std::vector<std::string>{"minecraft:stone", "minecraft:oak_log{\"pillar_axis\":\"x\"}"}
            && registered.biomeCount == 2, "the descriptor is wrong");

    FalconChunkRequest request{12, -2, 3, -64, 384};
    std::vector<uint16_t> blocks(256 * 384, 0);
    std::vector<uint8_t> biomes(256, 0);
    require(registered.handler(&request, blocks.data(), biomes.data(), registered.userData) == 1,
            "a good chunk was given up");
    const size_t column = (2 * 16 + 1) * 384;
    require(blocks[column] == stone && blocks[column + 3] == stone && blocks[column + 4] == 0
            && blocks.back() == log && biomes[16] == desert && biomes[1] == plains, "blocks or biomes went astray");

    for (const int64_t seed: {13, 14}) {
        request.seed = seed;
        logged.clear();
        require(registered.handler(&request, blocks.data(), biomes.data(), registered.userData) == 0
                && !logged.empty(), "a generator wrote outside its chunk");
    }

    require(falcon::Server::createWorld("sky", "test:terrain") && created == "sky/random/test:terrain"
            && falcon::Server::createWorld("sky", "flat", "7") && created == "sky/7/flat", "createWorld lost a value");

    // an older server gives a shorter table
    api.size = (uint32_t) offsetof(FalconServerApi, registerGenerator);
    require(!falcon::Server::registerGenerator(generator) && !falcon::Server::createWorld("sky", "flat"),
            "a server without generators was called");
}
