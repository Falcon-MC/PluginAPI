#pragma once

#include "falcon/Api.hpp"
#include "falcon/Block.hpp"
#include "falcon/BlockPos.hpp"
#include "falcon/Item.hpp"
#include "falcon/Vec3.hpp"

#include <cstdint>
#include <fstream>
#include <optional>
#include <string>
#include <vector>

namespace falcon {
    class Entity;

    enum class SignSide : uint32_t {
        Front = FALCON_SIGN_FRONT,
        Back = FALCON_SIGN_BACK
    };

    enum class BlockFace : uint32_t {
        Down = FALCON_FACE_DOWN,
        Up = FALCON_FACE_UP,
        North = FALCON_FACE_NORTH,
        South = FALCON_FACE_SOUTH,
        West = FALCON_FACE_WEST,
        East = FALCON_FACE_EAST
    };

    enum class Mirror : uint32_t {
        None = FALCON_MIRROR_NONE,
        X = FALCON_MIRROR_X,
        Z = FALCON_MIRROR_Z,
        XZ = FALCON_MIRROR_XZ
    };

    struct BlockHit {
        BlockPos block;
        BlockFace face = BlockFace::Up;
        /** Where the ray enters the block. */
        Vec3 position;
        double distance = 0.0;
    };

    struct EntityHit;

    enum class EntitySort : uint32_t {
        None = FALCON_ENTITY_SORT_NONE,
        Nearest = FALCON_ENTITY_SORT_NEAREST,
        Farthest = FALCON_ENTITY_SORT_FARTHEST
    };

    /**
     * What Level::queryEntities matches; empty strings leave a filter out. location is only read for radius (< 0
     * for no limit) and sort; limit 0 keeps every match.
     */
    struct EntityQuery {
        std::string type;
        std::string family;
        std::string tag;
        std::string name;
        Vec3 location;
        double radius = -1.0;
        EntitySort sort = EntitySort::None;
        uint32_t limit = 0;
        bool includeItems = false;
    };

    /** A block passes when it is one of the types or has one of the tags; exclude turns that around. */
    struct BlockFilter {
        std::vector<std::string> types;
        std::vector<std::string> tags;
        bool exclude = false;
    };

    enum class CloneMode : uint32_t {
        /** refuses overlapping regions */
        Copy = FALCON_CLONE_COPY,
        Force = FALCON_CLONE_FORCE,
        /** leaves air behind */
        Move = FALCON_CLONE_MOVE
    };

    enum class Dimension : uint32_t {
        Overworld = FALCON_DIMENSION_OVERWORLD,
        Nether = FALCON_DIMENSION_NETHER,
        TheEnd = FALCON_DIMENSION_THE_END
    };

    class Level {
    public:
        explicit Level(FalconLevel *handle) : mHandle(handle) {
        }

        bool valid() const {
            return mHandle != nullptr;
        }

        Dimension dimension() const {
            return static_cast<Dimension>(detail::api().levelDimension(mHandle));
        }

        std::string name() const {
            return detail::text(detail::api().levelName(mHandle));
        }

        Block getBlock(const BlockPos &position) const {
            return Block{position, blockName(position), blockStates(position)};
        }

        std::string blockName(const BlockPos &position) const {
            return detail::text(detail::api().levelGetBlock(mHandle, position.raw()));
        }

        std::string blockStates(const BlockPos &position) const {
            return detail::text(detail::api().levelGetBlockStates(mHandle, position.raw()));
        }

        bool setBlock(const BlockPos &position, const std::string &name, const std::string &statesJson = "") const {
            const char *states = detail::nullable(statesJson);
            return detail::api().levelSetBlock(mHandle, position.raw(), name.c_str(), states) != 0;
        }

        bool breakBlock(const BlockPos &position, bool dropItems = true) const {
            return detail::api().levelBreakBlock(mHandle, position.raw(), dropItems ? 1 : 0) != 0;
        }

        bool isChunkLoaded(int32_t chunkX, int32_t chunkZ) const {
            return detail::api().levelIsChunkLoaded(mHandle, chunkX, chunkZ) != 0;
        }

        int32_t highestBlockY(int32_t x, int32_t z) const {
            return detail::api().levelHighestBlockY(mHandle, x, z);
        }

        /** Lowest buildable Y, inclusive. */
        int32_t minHeight() const {
            return detail::api().levelMinHeight(mHandle);
        }

        /** Highest buildable Y, inclusive. */
        int32_t maxHeight() const {
            return detail::api().levelMaxHeight(mHandle);
        }

        /** Highest non-air or solid block in layer 0, empty if the chunk is unloaded or has no match. */
        std::optional<int32_t> topBlockY(int32_t x, int32_t z, bool solidOnly = false) const {
            int32_t y = 0;
            if (detail::api().levelTopBlockY(mHandle, x, z, solidOnly ? 1 : 0, &y) == 0)
                return std::nullopt;
            return y;
        }

        int64_t time() const {
            return detail::api().levelTime(mHandle);
        }

        void setTime(int64_t time) const {
            detail::api().levelSetTime(mHandle, time);
        }

        bool isRaining() const {
            return detail::api().levelIsRaining(mHandle) != 0;
        }

        void setRaining(bool raining) const {
            detail::api().levelSetRaining(mHandle, raining ? 1 : 0);
        }

        bool isThundering() const {
            return detail::api().levelIsThundering(mHandle) != 0;
        }

        void setThundering(bool thundering) const {
            detail::api().levelSetThundering(mHandle, thundering ? 1 : 0);
        }

        Vec3 spawnPosition() const {
            return Vec3::from(detail::api().levelSpawnPosition(mHandle));
        }

        /** Moves the world spawn; false for a position outside the world. */
        bool setSpawnPosition(const BlockPos &position) const {
            return detail::api().levelSetSpawnPosition(mHandle, position.raw()) != 0;
        }

        std::optional<Entity> spawnEntity(const std::string &identifier, const Vec3 &position) const;

        /**
         * Drops a copy of the item. Without a motion it gets the random push of a dropped item; the pickup delay is
         * in ticks. Empty for an empty stack or a cancelled spawn.
         */
        std::optional<Entity> spawnItem(const Vec3 &position, const Item &item, int32_t pickupDelay = 10) const;

        std::optional<Entity> spawnItem(const Vec3 &position, const Item &item, const Vec3 &motion,
                                        int32_t pickupDelay = 10) const;

        /** The normal block (layer 0) or its overlay such as water (layer 1); empty for an unloaded chunk. */
        std::optional<Block> blockAtLayer(const BlockPos &position, uint32_t layer) const {
            const char *states = nullptr;
            const char *name = detail::api().levelGetBlockLayer(mHandle, position.raw(), layer, &states);
            if (name == nullptr)
                return std::nullopt;
            return Block{position, name, detail::text(states)};
        }

        bool setBlockAtLayer(const BlockPos &position, uint32_t layer, const std::string &name,
                             const std::string &statesJson = "") const {
            return detail::api().levelSetBlockLayer(mHandle, position.raw(), layer, name.c_str(),
                                                    detail::nullable(statesJson)) != 0;
        }

        /** Loads or generates the chunk now, on the main thread; it can take a while for a new chunk. */
        bool loadChunk(int32_t chunkX, int32_t chunkZ) const {
            return detail::api().levelLoadChunk(mHandle, chunkX, chunkZ) != 0;
        }

        void dropItem(const Vec3 &position, const Item &item) const {
            detail::api().levelDropItem(mHandle, position.raw(), item.handle());
        }

        void strikeLightning(const Vec3 &position) const {
            detail::api().levelStrikeLightning(mHandle, position.raw());
        }

        void createExplosion(const Vec3 &position, float power, bool breakBlocks = true) const {
            detail::api().levelCreateExplosion(mHandle, position.raw(), power, breakBlocks ? 1 : 0);
        }

        /** Plays a sound for every player in this level; the client fades it with distance. */
        void playSound(const std::string &sound, const Vec3 &position, float volume = 1.0f, float pitch = 1.0f) const {
            detail::api().levelPlaySound(mHandle, sound.c_str(), position.raw(), volume, pitch);
        }

        void spawnParticle(const std::string &particle, const Vec3 &position) const {
            detail::api().levelSpawnParticle(mHandle, particle.c_str(), position.raw());
        }

        /** The slot count of the chest, barrel, furnace, hopper or other container block there; 0 for none. */
        uint32_t containerSize(const BlockPos &position) const {
            return detail::api().levelContainerSize(mHandle, position.raw());
        }

        /** A copy of the item in a container slot; nothing for an empty slot or no container. */
        std::optional<Item> containerItem(const BlockPos &position, uint32_t slot) const {
            std::optional<Item> found = Item::adopt(detail::api().levelContainerItem(mHandle, position.raw(), slot));
            if (found.has_value() && found->isEmpty())
                return std::nullopt;
            return found;
        }

        bool setContainerItem(const BlockPos &position, uint32_t slot, const Item &item) const {
            return detail::api().levelSetContainerItem(mHandle, position.raw(), slot, item.handle()) != 0;
        }

        bool clearContainerItem(const BlockPos &position, uint32_t slot) const {
            return detail::api().levelSetContainerItem(mHandle, position.raw(), slot, nullptr) != 0;
        }

        /** The text of a sign or hanging sign, raw or JSON as the game saved it; nothing when no sign is there. */
        std::optional<std::string> signText(const BlockPos &position, SignSide side = SignSide::Front) const {
            const char *text = detail::api().levelSignText(mHandle, position.raw(), static_cast<FalconSignSide>(side));
            if (text == nullptr)
                return std::nullopt;
            return std::string(text);
        }

        bool setSignText(const BlockPos &position, const std::string &text, SignSide side = SignSide::Front) const {
            return detail::api().levelSetSignText(mHandle, position.raw(), static_cast<FalconSignSide>(side),
                                                  text.c_str()) != 0;
        }

        std::vector<std::string> gameRules() const {
            std::vector<std::string> names;
            const uint32_t count = detail::api().levelGameRuleCount(mHandle);
            for (uint32_t index = 0; index < count; ++index)
                names.push_back(detail::text(detail::api().levelGameRuleName(mHandle, index)));
            return names;
        }

        /** "true" or "false" for a switch, the number otherwise; the rules belong to the level's world. */
        std::optional<std::string> gameRule(const std::string &name) const {
            const char *value = detail::api().levelGameRule(mHandle, name.c_str());
            if (value == nullptr)
                return std::nullopt;
            return std::string(value);
        }

        bool setGameRule(const std::string &name, const std::string &value) const {
            return detail::api().levelSetGameRule(mHandle, name.c_str(), value.c_str()) != 0;
        }

        /** The biome identifier at a position, such as minecraft:plains. */
        std::string biome(const BlockPos &position) const {
            return detail::text(detail::api().levelBiome(mHandle, position.raw()));
        }

        /** The first block on the ray; an unloaded chunk stops it without a hit. */
        std::optional<BlockHit> raycastBlock(const Vec3 &origin, const Vec3 &direction, double maxDistance,
                                             bool includeLiquids = false, bool includePassable = false) const {
            FalconBlockHit hit{};
            if (detail::api().levelRaycastBlock(mHandle, origin.raw(), direction.raw(), maxDistance,
                                                includeLiquids ? 1 : 0, includePassable ? 1 : 0, &hit) == 0)
                return std::nullopt;
            return BlockHit{BlockPos::from(hit.block), static_cast<BlockFace>(hit.face), Vec3::from(hit.position),
                            hit.distance};
        }

        /** The nearest entity on the ray, before any block; except is left out, usually the one looking. */
        std::optional<EntityHit> raycastEntity(const Vec3 &origin, const Vec3 &direction, double maxDistance) const;

        std::optional<EntityHit> raycastEntity(const Vec3 &origin, const Vec3 &direction, double maxDistance,
                                               const Entity &except) const;

        /** Every entity and player whose box touches the box between two corners. */
        std::vector<Entity> entitiesInBox(const Vec3 &from, const Vec3 &to) const;

        /** The boxes of the blocks between two corners that entities collide with. */
        std::vector<FalconBox> collisionBoxes(const Vec3 &from, const Vec3 &to) const;

        /** Imports a Bedrock .mcstructure under an unused name in this world. */
        bool importStructure(const std::string &identifier, const std::vector<uint8_t> &data,
                             bool saveToWorld = false) const {
            return !data.empty() && data.size() <= 64u * 1024 * 1024
                   && detail::offers(&FalconServerApi::levelImportStructure)
                   && detail::api().levelImportStructure(mHandle, identifier.c_str(), data.data(),
                                                         static_cast<uint32_t>(data.size()), saveToWorld ? 1 : 0) != 0;
        }

        bool loadStructureFile(const std::string &identifier, const std::string &path, bool saveToWorld = false) const {
            std::ifstream input(path, std::ios::binary | std::ios::ate);
            const std::streamoff size = input.tellg();
            if (size <= 0 || size > 64 * 1024 * 1024)
                return false;
            std::vector<uint8_t> data(static_cast<size_t>(size));
            return input.seekg(0).read(reinterpret_cast<char *>(data.data()), size)
                   && importStructure(identifier, data, saveToWorld);
        }

        bool deleteStructure(const std::string &identifier) const {
            return detail::offers(&FalconServerApi::levelDeleteStructure)
                   && detail::api().levelDeleteStructure(mHandle, identifier.c_str()) != 0;
        }

        /**
         * Places a structure saved by the structure manager, a pack or a structure block, by identifier, with its
         * lowest corner at position. Rotation is in quarter turns clockwise; integrity keeps that share of blocks.
         */
        bool placeStructure(const std::string &structure, const BlockPos &position, uint32_t rotation = 0,
                            Mirror mirror = Mirror::None, bool includeEntities = true, float integrity = 1.0f) const {
            return detail::api().levelPlaceStructure(mHandle, structure.c_str(), position.raw(), rotation,
                                                     static_cast<FalconMirror>(mirror), includeEntities ? 1 : 0,
                                                     integrity) != 0;
        }

        /** The entities and players the query matches. */
        std::vector<Entity> queryEntities(const EntityQuery &query) const;

        /**
         * Sets every block between two corners whose chunks are all loaded; filter picks the blocks replaced, empty
         * for all. The blocks set, -1 when nothing could be.
         */
        int64_t fillBlocks(const BlockPos &from, const BlockPos &to, const std::string &name,
                           const std::string &statesJson = std::string(), const BlockFilter &filter = {}) const;

        /** Copies the region to the one whose lower corner is destination, block entities included. */
        bool cloneBlocks(const BlockPos &from, const BlockPos &to, const BlockPos &destination,
                         CloneMode mode = CloneMode::Copy, const BlockFilter &filter = {}) const;

        /** The positions between two corners the filter lets through, in loaded chunks. */
        std::vector<BlockPos> blocks(const BlockPos &from, const BlockPos &to, const BlockFilter &filter = {}) const;

        /** 0 to 15 as the block shows it, -1 outside the world or in an unloaded chunk. */
        int32_t lightLevel(const BlockPos &position) const {
            return detail::api().levelLightLevel(mHandle, position.raw(), 0);
        }

        int32_t skyLightLevel(const BlockPos &position) const {
            return detail::api().levelLightLevel(mHandle, position.raw(), 1);
        }

        /**
         * Saves the region (at most 64 blocks in x and z) as a structure placeStructure can place, in memory or in
         * the world. False when the identifier is taken.
         */
        bool saveStructure(const std::string &identifier, const BlockPos &from, const BlockPos &to,
                           bool includeEntities = true, bool saveToWorld = false) const {
            return detail::api().structureSave(identifier.c_str(), mHandle, from.raw(), to.raw(),
                                               includeEntities ? 1 : 0, saveToWorld ? 1 : 0) != 0;
        }

        /** What the block drops broken with the tool (null for a bare hand); empty if the tool cannot harvest it. */
        std::vector<Item> blockLoot(const BlockPos &position, const Item *tool = nullptr) const;

        /** Keeps the chunks between two corners loaded and ticking, with the limits of /tickingarea. */
        bool addTickingArea(const std::string &name, const BlockPos &from, const BlockPos &to,
                            bool preload = false) const {
            return detail::api().levelAddTickingArea(mHandle, name.c_str(), from.raw(), to.raw(), preload ? 1 : 0) != 0;
        }

        bool removeTickingArea(const std::string &name) const {
            return detail::api().levelRemoveTickingArea(mHandle, name.c_str()) != 0;
        }

        std::vector<std::string> tickingAreas() const {
            std::vector<std::string> names;
            const uint32_t count = detail::api().levelTickingAreaCount(mHandle);
            for (uint32_t index = 0; index < count; ++index)
                names.push_back(detail::text(detail::api().levelTickingAreaName(mHandle, index)));
            return names;
        }

        std::vector<Entity> entities() const;

        FalconLevel *handle() const {
            return mHandle;
        }

    private:
        FalconLevel *mHandle;
    };
}

#include "falcon/Entity.hpp"

namespace falcon {
    struct EntityHit {
        Entity entity;
        double distance = 0.0;
    };

    inline std::optional<EntityHit> Level::raycastEntity(const Vec3 &origin, const Vec3 &direction,
                                                         double maxDistance) const {
        double distance = 0.0;
        FalconEntity *hit = detail::api().levelRaycastEntity(mHandle, origin.raw(), direction.raw(), maxDistance,
                                                             nullptr, &distance);
        if (hit == nullptr)
            return std::nullopt;
        return EntityHit{Entity(hit), distance};
    }

    inline std::optional<EntityHit> Level::raycastEntity(const Vec3 &origin, const Vec3 &direction, double maxDistance,
                                                         const Entity &except) const {
        double distance = 0.0;
        FalconEntity *hit = detail::api().levelRaycastEntity(mHandle, origin.raw(), direction.raw(), maxDistance,
                                                             except.handle(), &distance);
        if (hit == nullptr)
            return std::nullopt;
        return EntityHit{Entity(hit), distance};
    }

    inline std::vector<Entity> Level::entitiesInBox(const Vec3 &from, const Vec3 &to) const {
        std::vector<FalconEntity *> handles(64);
        uint32_t count = detail::api().levelEntitiesInBox(mHandle, from.raw(), to.raw(), handles.data(),
                                                          static_cast<uint32_t>(handles.size()));
        if (count > handles.size()) {
            handles.resize(count);
            count = detail::api().levelEntitiesInBox(mHandle, from.raw(), to.raw(), handles.data(), count);
        }

        std::vector<Entity> result;
        for (uint32_t index = 0; index < count && index < handles.size(); ++index)
            result.emplace_back(handles[index]);
        return result;
    }

    namespace detail {
        // the C filter points into the names, so it lives no longer than this
        struct BlockFilterView {
            explicit BlockFilterView(const BlockFilter &filter) {
                for (const std::string &type: filter.types)
                    mTypes.push_back(type.c_str());
                for (const std::string &tag: filter.tags)
                    mTags.push_back(tag.c_str());
                mFilter = FalconBlockFilter{static_cast<uint32_t>(sizeof(FalconBlockFilter)), mTypes.data(),
                                            static_cast<uint32_t>(mTypes.size()), mTags.data(),
                                            static_cast<uint32_t>(mTags.size()), filter.exclude ? 1 : 0};
            }

            BlockFilterView(const BlockFilterView &) = delete;
            BlockFilterView &operator=(const BlockFilterView &) = delete;

            std::vector<const char *> mTypes;
            std::vector<const char *> mTags;
            FalconBlockFilter mFilter{};
        };

        inline std::vector<Item> adoptAll(const std::vector<FalconItem *> &handles, uint32_t count) {
            std::vector<Item> items;
            for (uint32_t index = 0; index < count && index < handles.size(); ++index) {
                if (std::optional<Item> item = Item::adopt(handles[index]))
                    items.push_back(std::move(*item));
            }
            return items;
        }

        // a roll is random: the buffer must hold it the first time
        constexpr uint32_t MAX_LOOT = 256;
    }

    inline std::vector<Entity> Level::queryEntities(const EntityQuery &query) const {
        const FalconEntityQuery raw{static_cast<uint32_t>(sizeof(FalconEntityQuery)), query.type.c_str(),
                                    query.family.c_str(), query.tag.c_str(), query.name.c_str(), query.location.raw(),
                                    query.radius, static_cast<FalconEntitySort>(query.sort), query.limit,
                                    query.includeItems ? 1 : 0};
        std::vector<FalconEntity *> handles(64);
        uint32_t count = detail::api().levelQueryEntities(mHandle, &raw, handles.data(),
                                                          static_cast<uint32_t>(handles.size()));
        if (count > handles.size()) {
            handles.resize(count);
            count = detail::api().levelQueryEntities(mHandle, &raw, handles.data(), count);
        }

        std::vector<Entity> result;
        for (uint32_t index = 0; index < count && index < handles.size(); ++index)
            result.emplace_back(handles[index]);
        return result;
    }

    inline int64_t Level::fillBlocks(const BlockPos &from, const BlockPos &to, const std::string &name,
                                     const std::string &statesJson, const BlockFilter &filter) const {
        const detail::BlockFilterView view(filter);
        return detail::api().levelFillBlocks(mHandle, from.raw(), to.raw(), name.c_str(), detail::nullable(statesJson),
                                             &view.mFilter);
    }

    inline bool Level::cloneBlocks(const BlockPos &from, const BlockPos &to, const BlockPos &destination,
                                   CloneMode mode, const BlockFilter &filter) const {
        const detail::BlockFilterView view(filter);
        return detail::api().levelCloneBlocks(mHandle, from.raw(), to.raw(), destination.raw(),
                                              static_cast<FalconCloneMode>(mode), &view.mFilter) != 0;
    }

    inline std::vector<BlockPos> Level::blocks(const BlockPos &from, const BlockPos &to,
                                               const BlockFilter &filter) const {
        const detail::BlockFilterView view(filter);
        std::vector<FalconBlockPos> positions(256);
        uint32_t count = detail::api().levelGetBlocks(mHandle, from.raw(), to.raw(), &view.mFilter, positions.data(),
                                                      static_cast<uint32_t>(positions.size()));
        if (count > positions.size()) {
            positions.resize(count);
            count = detail::api().levelGetBlocks(mHandle, from.raw(), to.raw(), &view.mFilter, positions.data(), count);
        }

        std::vector<BlockPos> result;
        for (uint32_t index = 0; index < count && index < positions.size(); ++index)
            result.push_back(BlockPos::from(positions[index]));
        return result;
    }

    inline std::vector<Item> Level::blockLoot(const BlockPos &position, const Item *tool) const {
        std::vector<FalconItem *> handles(detail::MAX_LOOT);
        const uint32_t count = detail::api().lootFromBlock(mHandle, position.raw(),
                                                           tool == nullptr ? nullptr : tool->handle(), handles.data(),
                                                           detail::MAX_LOOT);
        return detail::adoptAll(handles, count);
    }

    inline std::vector<FalconBox> Level::collisionBoxes(const Vec3 &from, const Vec3 &to) const {
        std::vector<FalconBox> boxes(64);
        uint32_t count = detail::api().levelCollisionBoxes(mHandle, from.raw(), to.raw(), boxes.data(),
                                                           static_cast<uint32_t>(boxes.size()));
        if (count > boxes.size()) {
            boxes.resize(count);
            count = detail::api().levelCollisionBoxes(mHandle, from.raw(), to.raw(), boxes.data(), count);
        }
        boxes.resize(count < boxes.size() ? count : boxes.size());
        return boxes;
    }

    inline std::optional<Entity> Level::spawnEntity(const std::string &identifier, const Vec3 &position) const {
        FalconEntity *entity = detail::api().levelSpawnEntity(mHandle, identifier.c_str(), position.raw());
        if (entity == nullptr)
            return std::nullopt;
        return Entity(entity);
    }

    inline std::optional<Entity> Level::spawnItem(const Vec3 &position, const Item &item, int32_t pickupDelay) const {
        FalconEntity *entity = detail::api().levelSpawnItem(mHandle, position.raw(), item.handle(), nullptr,
                                                            pickupDelay);
        if (entity == nullptr)
            return std::nullopt;
        return Entity(entity);
    }

    inline std::optional<Entity> Level::spawnItem(const Vec3 &position, const Item &item, const Vec3 &motion,
                                                  int32_t pickupDelay) const {
        const FalconVec3 push = motion.raw();
        FalconEntity *entity = detail::api().levelSpawnItem(mHandle, position.raw(), item.handle(), &push, pickupDelay);
        if (entity == nullptr)
            return std::nullopt;
        return Entity(entity);
    }

    inline std::vector<Entity> Level::entities() const {
        std::vector<Entity> result;
        const uint32_t count = detail::api().levelEntityCount(mHandle);
        result.reserve(count);
        for (uint32_t index = 0; index < count; index++)
            result.emplace_back(detail::api().levelEntity(mHandle, index));
        return result;
    }
}
