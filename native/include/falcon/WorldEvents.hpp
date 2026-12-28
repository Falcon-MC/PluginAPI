#pragma once

#include "falcon/BlockPos.hpp"
#include "falcon/Entity.hpp"
#include "falcon/Events.hpp"
#include "falcon/Level.hpp"
#include "falcon/Player.hpp"
#include "falcon/Vec3.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace falcon {
    class ProjectileHitEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PROJECTILE_HIT;

        using Event::Event;

        Entity projectile() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        std::optional<Entity> shooter() const {
            FalconEntity *source = detail::api().eventAttacker(mHandle);
            if (source == nullptr)
                return std::nullopt;
            return Entity(source);
        }

        std::optional<Entity> target() const {
            FalconEntity *hit = detail::api().eventTarget(mHandle);
            if (hit == nullptr)
                return std::nullopt;
            return Entity(hit);
        }

        bool hitBlock() const {
            return !detail::text(detail::api().eventBlockName(mHandle)).empty();
        }

        BlockPos blockPosition() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }

        Vec3 position() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }
    };

    class ExplosionEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_EXPLOSION;

        using Event::Event;

        std::optional<Entity> source() const {
            FalconEntity *entity = detail::api().eventEntity(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        Vec3 position() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }

        double power() const {
            return detail::api().eventAmount(mHandle);
        }

        void setPower(double power) const {
            detail::api().eventSetAmount(mHandle, power);
        }

        std::vector<BlockPos> blocks() const {
            const uint32_t count = detail::api().eventBlockCount(mHandle);
            std::vector<BlockPos> result;
            result.reserve(count);
            for (uint32_t index = 0; index < count; ++index) {
                result.push_back(BlockPos::from(detail::api().eventBlockAt(mHandle, index)));
            }
            return result;
        }

        void setBlocks(const std::vector<BlockPos> &blocks) const {
            std::vector<FalconBlockPos> raw;
            raw.reserve(blocks.size());
            for (const BlockPos &block : blocks) {
                raw.push_back(block.raw());
            }
            detail::api().eventSetBlocks(mHandle, raw.data(), (uint32_t) raw.size());
        }
    };

    class FireSpreadEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_FIRE_SPREAD;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        Vec3 source() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }
    };

    class BlockBurnEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_BURN;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }

        Vec3 source() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }
    };

    class ProjectileLaunchEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PROJECTILE_LAUNCH;

        using Event::Event;

        Entity projectile() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        std::optional<Entity> shooter() const {
            FalconEntity *source = detail::api().eventAttacker(mHandle);
            if (source == nullptr)
                return std::nullopt;
            return Entity(source);
        }
    };

    class BlockChangeEvent : public Event {
    public:
        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }

        std::string previousBlockName() const {
            return detail::text(detail::api().eventPreviousBlockName(mHandle));
        }
    };

    class BlockGrowEvent : public BlockChangeEvent {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_GROW;

        using BlockChangeEvent::BlockChangeEvent;
    };

    class BlockSpreadEvent : public BlockChangeEvent {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_SPREAD;

        using BlockChangeEvent::BlockChangeEvent;

        Vec3 source() const {
            return Vec3::from(detail::api().eventFrom(mHandle));
        }
    };

    class BlockFormEvent : public BlockChangeEvent {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_FORM;

        using BlockChangeEvent::BlockChangeEvent;
    };

    class BlockFadeEvent : public BlockChangeEvent {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_FADE;

        using BlockChangeEvent::BlockChangeEvent;
    };

    class LeavesDecayEvent : public BlockChangeEvent {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_LEAVES_DECAY;

        using BlockChangeEvent::BlockChangeEvent;
    };

    class LiquidFlowEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_LIQUID_FLOW;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        Vec3 source() const {
            return Vec3::from(detail::api().eventFrom(mHandle));
        }

        std::string liquid() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }
    };

    class PistonEvent : public Event {
    public:
        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        uint32_t face() const {
            return detail::api().eventBlockFace(mHandle);
        }

        std::vector<BlockPos> blocks() const {
            const uint32_t count = detail::api().eventBlockCount(mHandle);
            std::vector<BlockPos> result;
            result.reserve(count);
            for (uint32_t index = 0; index < count; ++index) {
                result.push_back(BlockPos::from(detail::api().eventBlockAt(mHandle, index)));
            }
            return result;
        }
    };

    class PistonExtendEvent : public PistonEvent {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PISTON_EXTEND;

        using PistonEvent::PistonEvent;
    };

    class PistonRetractEvent : public PistonEvent {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PISTON_RETRACT;

        using PistonEvent::PistonEvent;
    };

    class RedstoneChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_REDSTONE_CHANGE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        int32_t power() const {
            return (int32_t) detail::api().eventAmount(mHandle);
        }

        void setPower(int32_t power) const {
            detail::api().eventSetAmount(mHandle, (double) power);
        }

        int32_t previousPower() const {
            return (int32_t) detail::api().eventPreviousAmount(mHandle);
        }
    };

    class WeatherChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_WEATHER_CHANGE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        bool isRaining() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    class ThunderChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_THUNDER_CHANGE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        bool isThundering() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    class ChunkLoadEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_CHUNK_LOAD;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        int32_t chunkX() const {
            return detail::api().eventChunkX(mHandle);
        }

        int32_t chunkZ() const {
            return detail::api().eventChunkZ(mHandle);
        }

        bool isNewChunk() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    class ChunkUnloadEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_CHUNK_UNLOAD;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        int32_t chunkX() const {
            return detail::api().eventChunkX(mHandle);
        }

        int32_t chunkZ() const {
            return detail::api().eventChunkZ(mHandle);
        }
    };

    class WorldLoadEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_WORLD_LOAD;

        using Event::Event;

        std::string world() const {
            return detail::text(detail::api().eventWorldName(mHandle));
        }
    };

    class WorldUnloadEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_WORLD_UNLOAD;

        using Event::Event;

        std::string world() const {
            return detail::text(detail::api().eventWorldName(mHandle));
        }
    };

    /** A hopper moves one item into the container it faces (pushing) or out of the one above; cancellable. */
    class HopperTransferEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_HOPPER_TRANSFER;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos hopper() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        bool pushing() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    /** A dispenser or dropper fires an item; cancellable. */
    class BlockDispenseEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_DISPENSE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos block() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }
    };

    /** A brewing stand finishes brewing; cancellable. */
    class BrewEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BREW;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos block() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        Item ingredient() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }
    };

    /** A player is about to take an anvil result. The level cost can be changed before it is charged. */
    class AnvilUseEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ANVIL_USE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        BlockPos anvil() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        double levels() const {
            return detail::api().eventAmount(mHandle);
        }

        /** Sets the level cost to a non-negative whole number. */
        void setLevels(double value) const {
            detail::api().eventSetAmount(mHandle, value);
        }
    };

    /** An item entity is about to appear in the world; cancellable. */
    class ItemSpawnEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ITEM_SPAWN;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        Vec3 position() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }
    };

    /** A nether portal lights up; cancellable. The blocks are the portal blocks. */
    class PortalCreateEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PORTAL_CREATE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        std::vector<BlockPos> blocks() const {
            std::vector<BlockPos> result;
            const uint32_t count = detail::api().eventBlockCount(mHandle);
            for (uint32_t index = 0; index < count; index++)
                result.push_back(BlockPos::from(detail::api().eventBlockAt(mHandle, index)));
            return result;
        }
    };

    /** A world is being saved; not cancellable. */
    class WorldSaveEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_WORLD_SAVE;

        using Event::Event;

        std::string world() const {
            return detail::text(detail::api().eventWorldName(mHandle));
        }
    };

    /** A block turns into another one on its own, such as a crop that dies or coral that dries out. */
    class BlockDeathEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_DEATH;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** The block it becomes. */
        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }

        /** The block it is now. */
        std::string previousBlockName() const {
            return detail::text(detail::api().eventPreviousBlockName(mHandle));
        }

        /** The block it becomes as JSON, {"name": ..., "states": {...}}. */
        std::string newBlock() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        /** Replaces the block it becomes; JSON the server cannot read cancels the change. */
        void setNewBlock(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** A block is about to explode, such as a bed or a respawn anchor used in the wrong dimension. */
    class BlockPreExplodeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_PRE_EXPLODE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        /** The player who set it off. */
        std::optional<Player> player() const {
            FalconPlayer *player = detail::api().eventPlayer(mHandle);
            if (player == nullptr)
                return std::nullopt;
            return Player(player);
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** The radius of the explosion. */
        double radius() const {
            return detail::api().eventAmount(mHandle);
        }

        /** A negative or invalid radius cancels the explosion. */
        void setRadius(double value) const {
            detail::api().eventSetAmount(mHandle, value);
        }

        /** Changes the explosion: JSON {"breaks": bool, "fire": chance from 0 to 1}, either key optional. */
        void setOptions(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** A block teleports itself, such as a dragon egg that is hit. */
    class BlockTeleportEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_TELEPORT;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** Where it goes. */
        BlockPos destination() const {
            return BlockPos::floor(Vec3::from(detail::api().eventTo(mHandle)));
        }

        /** Moves the destination; a place outside the world, in an unloaded chunk or not air cancels the teleport. */
        void setDestination(const BlockPos &position) const {
            detail::api().eventSetTo(mHandle, position.center().raw());
        }
    };

    /** A block receives an update from a neighbour. */
    class BlockUpdateEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_UPDATE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }
    };

    /** A brewing stand burns a fuel item. */
    class BrewingFuelUseEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BREWING_FUEL_USE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** The fuel stack in the stand, borrowed for the event. */
        Item fuel() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        /** The brews this fuel gives. */
        int32_t fuelTime() const {
            return static_cast<int32_t>(detail::api().eventAmount(mHandle));
        }

        /** 0 or less cancels the use; capped at 32767. */
        void setFuelTime(int32_t value) const {
            detail::api().eventSetAmount(mHandle, static_cast<double>(value));
        }
    };

    /** A campfire finishes cooking an item. */
    class CampfireCookEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_CAMPFIRE_COOK;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** The campfire slot, 0 to 3. */
        int32_t slot() const {
            return detail::api().eventSourceSlot(mHandle);
        }

        /** A copy of the raw item. */
        Item input() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        /** What comes out. Borrowed for the event. */
        Item result() const {
            return Item::borrow(detail::api().eventResult(mHandle));
        }

        void setResult(const Item &item) const {
            detail::api().eventSetResult(mHandle, item.handle());
        }
    };

    /** Two chests join into a large chest. */
    class ChestPairEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_CHEST_PAIR;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        /** The chest that pairs. */
        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** The chest it pairs with. */
        BlockPos partner() const {
            return BlockPos::floor(Vec3::from(detail::api().eventTo(mHandle)));
        }
    };

    /** Farmland becomes wetter or drier. */
    class FarmlandHydrationChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_FARMLAND_HYDRATION_CHANGE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** The new moisture, 0 to 7. */
        int32_t moisture() const {
            return static_cast<int32_t>(detail::api().eventAmount(mHandle));
        }

        void setMoisture(int32_t value) const {
            detail::api().eventSetAmount(mHandle, static_cast<double>(value));
        }

        int32_t previousMoisture() const {
            return static_cast<int32_t>(detail::api().eventPreviousAmount(mHandle));
        }
    };

    /** A pressure plate changes its signal. */
    class PressurePlateUpdateEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PRESSURE_PLATE_UPDATE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** The new signal strength. */
        int32_t strength() const {
            return static_cast<int32_t>(detail::api().eventAmount(mHandle));
        }

        int32_t previousStrength() const {
            return static_cast<int32_t>(detail::api().eventPreviousAmount(mHandle));
        }

        /** JSON {"block": the plate after the update, "entities": [runtime ids on it]}. */
        std::string update() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        /** Replaces the plate state with the "block" key; an unreadable block drops the update. */
        void setUpdate(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** A sapling or a mushroom grows into a tree, or bone meal grows a structure. */
    class StructureGrowEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_STRUCTURE_GROW;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        /** The player who used bone meal. */
        std::optional<Player> player() const {
            FalconPlayer *player = detail::api().eventPlayer(mHandle);
            if (player == nullptr)
                return std::nullopt;
            return Player(player);
        }

        BlockPos origin() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** The blocks it places as JSON, [[x, y, z, block], ...]. */
        std::string blocks() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        /** Replaces the blocks it places; JSON the server cannot read cancels the growth. */
        void setBlocks(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** A chunk is populated with its features after generation. Not cancellable. */
    class ChunkPopulateEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_CHUNK_POPULATE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        int32_t chunkX() const {
            return detail::api().eventChunkX(mHandle);
        }

        int32_t chunkZ() const {
            return detail::api().eventChunkZ(mHandle);
        }

        /** True for a chunk generated now. */
        bool isNewChunk() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    /** The world spawn moved; Level::spawnPosition gives the new one. Not cancellable. */
    class SpawnChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_SPAWN_CHANGE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos previousSpawn() const {
            return BlockPos::floor(Vec3::from(detail::api().eventFrom(mHandle)));
        }
    };

    /** The difficulty changed. Not cancellable. */
    class WorldDifficultyChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_WORLD_DIFFICULTY_CHANGE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        /** One of the FALCON_DIFFICULTY_* values. */
        int32_t difficulty() const {
            return static_cast<int32_t>(detail::api().eventAmount(mHandle));
        }

        int32_t previousDifficulty() const {
            return static_cast<int32_t>(detail::api().eventPreviousAmount(mHandle));
        }
    };

    /** A new world was created; its WORLD_LOAD follows. Not cancellable. */
    class WorldInitEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_WORLD_INIT;

        using Event::Event;

        std::string world() const {
            return detail::text(detail::api().eventWorldName(mHandle));
        }

        /** Its overworld. */
        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }
    };

    /** A brewing stand finishes one bottle. */
    class BrewItemEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BREW_ITEM;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** The bottle slot. */
        int32_t slot() const {
            return detail::api().eventSourceSlot(mHandle);
        }

        /** A copy of the bottle before brewing. */
        Item input() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        /** What the bottle becomes. Borrowed for the event. */
        Item result() const {
            return Item::borrow(detail::api().eventResult(mHandle));
        }

        void setResult(const Item &item) const {
            detail::api().eventSetResult(mHandle, item.handle());
        }
    };

    /** A newer Falcon release was found. Not cancellable. */
    class UpdateNotifyEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_UPDATE_NOTIFY;

        using Event::Event;

        /** The release name. */
        std::string release() const {
            return detail::text(detail::api().eventData(mHandle));
        }
    };

    /** The world sends a sound to the players near it. */
    class WorldSoundEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_WORLD_SOUND;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        Vec3 position() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }

        /** The id of the packet that carries it. */
        uint32_t packetId() const {
            return detail::api().eventPacketId(mHandle);
        }

        /** A copy of its payload, read only. */
        std::vector<uint8_t> packet() const {
            uint32_t length = 0;
            const uint8_t *data = detail::api().eventPacketData(mHandle, &length);
            if (data == nullptr)
                return {};
            return std::vector<uint8_t>(data, data + length);
        }

        /** The runtime ids of the players who get it, as a JSON array. */
        std::string recipients() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        /** Narrows or changes who gets it; ids of players elsewhere are skipped. */
        void setRecipients(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** The world sends a particle to the players near it. */
    class WorldParticleEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_WORLD_PARTICLE;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        Vec3 position() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }

        /** The id of the packet that carries it. */
        uint32_t packetId() const {
            return detail::api().eventPacketId(mHandle);
        }

        /** A copy of its payload, read only. */
        std::vector<uint8_t> packet() const {
            uint32_t length = 0;
            const uint8_t *data = detail::api().eventPacketData(mHandle, &length);
            if (data == nullptr)
                return {};
            return std::vector<uint8_t>(data, data + length);
        }

        /** The runtime ids of the players who get it, as a JSON array. */
        std::string recipients() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        /** Narrows or changes who gets it; ids of players elsewhere are skipped. */
        void setRecipients(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };
    /** A button was pushed. */
    class ButtonPushEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BUTTON_PUSH;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** What pushed it; empty for a projectile or a command. */
        std::optional<Entity> source() const {
            FalconEntity *entity = detail::api().eventEntity(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }

        /** Set when a player did it. */
        std::optional<Player> player() const {
            FalconPlayer *player = detail::api().eventPlayer(mHandle);
            if (player == nullptr)
                return std::nullopt;
            return Player(player);
        }
    };

    /** A player flipped a lever. */
    class LeverActionEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_LEVER_ACTION;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        bool powered() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    /** A tripwire was tripped or released. */
    class TripWireTripEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_TRIPWIRE_TRIP;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        bool powered() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    /** A projectile hit a target block. */
    class TargetBlockHitEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_TARGET_BLOCK_HIT;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** Where it hit. */
        Vec3 hit() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }

        /** The redstone power it now gives. */
        int32_t power() const {
            return (int32_t) detail::api().eventAmount(mHandle);
        }

        int32_t previousPower() const {
            return (int32_t) detail::api().eventPreviousAmount(mHandle);
        }

        Entity projectile() const {
            return Entity(detail::api().eventEntity(mHandle));
        }
    };
}
