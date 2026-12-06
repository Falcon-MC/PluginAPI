#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace falcon {
    /** A resource pack archive: the zip bytes, manifest.json included, and its key when encrypted. */
    struct ResourcePack {
        std::vector<uint8_t> data;
        std::string contentKey;
    };

    /** A pack the server offers a joining player. */
    struct OfferedResourcePack {
        std::string id;
        std::string name;
        std::string version;
        std::string contentKey;
        std::string sha256;
        uint64_t size = 0;
    };

    /** An entry of a replacement offer: the id of a pack already offered with no archive, or a new archive. */
    struct ResourcePackOfferEntry {
        std::string id;
        ResourcePack archive;
    };
}
