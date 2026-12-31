#pragma once

#include "falcon/Entity.hpp"
#include "falcon/Level.hpp"
#include "falcon/Player.hpp"
#include "falcon/Translatable.hpp"
#include "falcon/WorldGenerator.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace falcon {
    enum class Difficulty : uint32_t {
        Peaceful = FALCON_DIFFICULTY_PEACEFUL,
        Easy = FALCON_DIFFICULTY_EASY,
        Normal = FALCON_DIFFICULTY_NORMAL,
        Hard = FALCON_DIFFICULTY_HARD
    };

    class Server {
    public:
        static Difficulty difficulty() {
            return static_cast<Difficulty>(detail::api().serverDifficulty());
        }

        /** Saved in the server properties and sent to every player, like /difficulty. */
        static bool setDifficulty(Difficulty difficulty) {
            return detail::api().serverSetDifficulty(static_cast<FalconDifficulty>(difficulty)) != 0;
        }

        /** Bans a name, like /ban, and kicks the player when online; the reason is shown to them. */
        static bool ban(const std::string &name, const std::string &reason = "") {
            const char *source = detail::api().pluginName(detail::plugin());
            return detail::api().serverBan(name.c_str(), reason.c_str(), source) != 0;
        }

        static bool pardon(const std::string &name) {
            return detail::api().serverPardon(name.c_str()) != 0;
        }

        static bool isBanned(const std::string &name) {
            return detail::api().serverIsBanned(name.c_str()) != 0;
        }

        static std::vector<std::string> bannedNames() {
            return list(detail::api().serverBanCount(), detail::api().serverBannedName);
        }

        /** Zero seconds keeps the player muted until unmute. */
        static bool mute(const std::string &name, uint32_t seconds = 0, const std::string &reason = "") {
            const char *source = detail::api().pluginName(detail::plugin());
            return detail::api().serverMute(name.c_str(), seconds, reason.c_str(), source) != 0;
        }

        static bool unmute(const std::string &name) {
            return detail::api().serverUnmute(name.c_str()) != 0;
        }

        static bool isMuted(const std::string &name) {
            return detail::api().serverIsMuted(name.c_str()) != 0;
        }

        static std::vector<std::string> mutedNames() {
            return list(detail::api().serverMuteCount(), detail::api().serverMutedName);
        }

        /** Bans an address, like /ban-ip, and kicks every player connected from it. */
        static bool banIp(const std::string &address, const std::string &reason = "") {
            return detail::api().serverBanIp(address.c_str(), reason.c_str(),
                                             detail::api().pluginName(detail::plugin())) != 0;
        }

        static bool pardonIp(const std::string &address) {
            return detail::api().serverPardonIp(address.c_str()) != 0;
        }

        static bool isIpBanned(const std::string &address) {
            return detail::api().serverIsIpBanned(address.c_str()) != 0;
        }

        static std::vector<std::string> bannedIps() {
            return list(detail::api().serverIpBanCount(), detail::api().serverBannedIp);
        }

        static bool allowListAdd(const std::string &name) {
            return detail::api().serverAllowListAdd(name.c_str()) != 0;
        }

        /** Removes a name and kicks the players the allow list no longer lets in. */
        static bool allowListRemove(const std::string &name) {
            return detail::api().serverAllowListRemove(name.c_str()) != 0;
        }

        static std::vector<std::string> allowList() {
            return list(detail::api().serverAllowListCount(), detail::api().serverAllowListName);
        }

        static bool allowListEnabled() {
            return detail::api().serverAllowListEnabled() != 0;
        }

        static void setAllowListEnabled(bool enabled) {
            detail::api().serverSetAllowListEnabled(enabled ? 1 : 0);
        }

        static std::string motd() {
            return detail::text(detail::api().serverMotd());
        }

        /** The server name of the server list entry, until the server restarts; server.properties is not changed. */
        static void setMotd(const std::string &motd) {
            detail::api().serverSetMotd(motd.c_str());
        }

        /** The player limit, shown in the server list too. */
        static uint32_t maxPlayers() {
            return detail::api().serverMaxPlayers();
        }

        static bool setMaxPlayers(uint32_t maxPlayers) {
            return detail::api().serverSetMaxPlayers(maxPlayers) != 0;
        }

        /** Ticks per second over the last ticks, at most 20. */
        static double tps() {
            return detail::api().serverTps();
        }

        static double millisecondsPerTick() {
            return detail::api().serverMillisecondsPerTick();
        }

        /** Stops the server after the current tick, like /stop. */
        static void shutdown() {
            detail::api().serverShutdown();
        }

        static std::vector<std::string> plugins() {
            return list(detail::api().serverPluginCount(), detail::api().serverPluginName);
        }

        static std::optional<std::string> pluginVersion(const std::string &name) {
            const char *version = detail::api().serverPluginVersion(name.c_str());
            if (version == nullptr)
                return std::nullopt;
            return std::string(version);
        }

        static bool isPluginEnabled(const std::string &name) {
            return detail::api().serverPluginEnabled(name.c_str()) != 0;
        }

        static std::string version() {
            return detail::api().serverVersion();
        }

        static std::vector<Player> onlinePlayers() {
            std::vector<Player> players;
            const uint32_t count = detail::api().onlinePlayerCount();
            for (uint32_t index = 0; index < count; index++)
                players.emplace_back(detail::api().onlinePlayer(index));
            return players;
        }

        /** The id clients know a block state by, for packets a plugin builds; 0 for an unknown block. */
        static uint32_t blockNetworkId(const std::string &name, const std::string &statesJson = "{}") {
            return detail::api().serverBlockNetworkId(name.c_str(), statesJson.c_str());
        }

        /** What the game knows of an item type, empty for an unknown identifier. */
        static std::optional<FalconItemInfo> itemInfo(const std::string &identifier) {
            FalconItemInfo info{};
            if (detail::api().serverItemInfo(identifier.c_str(), &info) == 0)
                return std::nullopt;
            return info;
        }

        /** What the game knows of a block type, empty for an unknown identifier. */
        static std::optional<FalconBlockInfo> blockInfo(const std::string &identifier) {
            FalconBlockInfo info{};
            if (detail::api().serverBlockInfo(identifier.c_str(), &info) == 0)
                return std::nullopt;
            return info;
        }

        /** The entity or player with that runtime id, empty once it is gone. */
        static std::optional<Entity> entity(uint64_t runtimeId) {
            FalconEntity *handle = detail::api().serverEntity(runtimeId);
            if (handle == nullptr)
                return std::nullopt;
            return Entity(handle);
        }

        static std::optional<Player> findPlayer(const std::string &name) {
            FalconPlayer *handle = detail::api().findPlayer(name.c_str());
            if (handle == nullptr)
                return std::nullopt;
            return Player(handle);
        }

        /**
         * Brings in a player played by the server, as the game's simulated players: it joins like anyone, shows in
         * the player list and stays until removed. Empty when the name or the place is refused.
         */
        static std::optional<Player> spawnSimulatedPlayer(const std::string &name, const Level &level,
                                                          const Vec3 &position, float yaw = 0.0f,
                                                          GameMode gameMode = GameMode::Survival) {
            FalconPlayer *handle = detail::api().serverSpawnSimulatedPlayer(
                    name.c_str(), level.handle(), position.raw(), yaw, static_cast<FalconGameMode>(gameMode));
            if (handle == nullptr)
                return std::nullopt;
            return Player(handle);
        }

        static void broadcast(const std::string &message) {
            detail::api().broadcastMessage(message.c_str());
        }

        /** To everybody, each in their language. */
        static bool broadcastTranslated(const Translatable &message) {
            const std::vector<FalconMessagePart> parts = message.parts();
            return detail::offers(&FalconServerApi::broadcastTranslated)
                   && detail::api().broadcastTranslated(parts.data(), (uint32_t) parts.size()) != 0;
        }

        static std::optional<Level> level(Dimension dimension) {
            FalconLevel *handle = detail::api().serverLevel(static_cast<FalconDimension>(dimension));
            if (handle == nullptr)
                return std::nullopt;
            return Level(handle);
        }

        /** A dimension of a loaded world, or nothing when no world has that name. */
        static std::optional<Level> level(const std::string &world, Dimension dimension) {
            FalconLevel *handle = detail::api().worldLevel(world.c_str(), static_cast<FalconDimension>(dimension));
            if (handle == nullptr)
                return std::nullopt;
            return Level(handle);
        }

        static std::vector<std::string> worlds() {
            std::vector<std::string> names;
            const uint32_t count = detail::api().serverWorldCount();
            for (uint32_t index = 0; index < count; index++)
                names.push_back(detail::text(detail::api().serverWorldName(index)));
            return names;
        }

        static std::string defaultWorld() {
            return detail::text(detail::api().serverDefaultWorldName());
        }

        /** Loads a world from disk, creating it when `create` is set. An empty seed picks a random one. */
        static bool loadWorld(const std::string &name, bool create = false, const std::string &seed = std::string()) {
            return detail::api().serverLoadWorld(name.c_str(), create ? 1 : 0,
                                                 seed.empty() ? nullptr : seed.c_str()) != 0;
        }

        /**
         * Until the plugin is disabled. False for a taken name or an unknown block, state or biome: the log says
         * which. In onEnable, so that the worlds of worlds-autoload made with it can load.
         */
        static bool registerGenerator(WorldGenerator generator) {
            if (!detail::offers(&FalconServerApi::registerGenerator) || !generator.generate)
                return false;

            auto *stored = detail::keep(std::make_unique<WorldGenerator>(std::move(generator)));
            std::vector<FalconGeneratorBlock> blocks;
            for (const auto &[name, states]: stored->blocks)
                blocks.push_back({name.c_str(), detail::nullable(states)});
            std::vector<const char *> biomes;
            for (const std::string &biome: stored->biomes)
                biomes.push_back(biome.c_str());

            FalconGeneratorDescriptor descriptor{};
            descriptor.name = stored->name.c_str();
            descriptor.blocks = blocks.data();
            descriptor.blockCount = (uint32_t) blocks.size();
            descriptor.biomes = biomes.data();
            descriptor.biomeCount = (uint32_t) biomes.size();
            descriptor.handler = &generateChunk;
            descriptor.userData = stored;
            return detail::api().registerGenerator(detail::plugin(), &descriptor) != 0;
        }

        /**
         * Creates and loads a world made by a generator: a registered one, "flat" or "void". loadWorld finds the
         * generator again by itself. False when a world of that name exists.
         */
        static bool createWorld(const std::string &name, const std::string &generator,
                                const std::string &seed = std::string()) {
            return detail::offers(&FalconServerApi::serverCreateWorld)
                   && detail::api().serverCreateWorld(name.c_str(), detail::nullable(seed), generator.c_str()) != 0;
        }

        /** Saves and closes a world; fails for the default world and for worlds that still hold players. */
        static bool unloadWorld(const std::string &name) {
            return detail::api().serverUnloadWorld(name.c_str()) != 0;
        }

        /** Memory and world structures go; pack ones stay. */
        static bool deleteStructure(const std::string &identifier) {
            return detail::api().structureDelete(identifier.c_str()) != 0;
        }

        /** Every memory, world and pack structure. */
        static std::vector<std::string> structures() {
            return list(detail::api().structureCount(), detail::api().structureId);
        }

        /** Rolls a loot table such as loot_tables/chests/simple_dungeon; the tool may be null for the bare hand. */
        static std::vector<Item> lootFromTable(const std::string &table, const Item *tool = nullptr) {
            std::vector<FalconItem *> handles(detail::MAX_LOOT);
            const uint32_t count = detail::api().lootFromTable(
                    table.c_str(), tool == nullptr ? nullptr : tool->handle(), handles.data(), detail::MAX_LOOT);
            return detail::adoptAll(handles, count);
        }

        /** What an entity type drops when killed. */
        static std::vector<Item> lootFromEntityType(const std::string &type, const Item *tool = nullptr) {
            std::vector<FalconItem *> handles(detail::MAX_LOOT);
            const uint32_t count = detail::api().lootFromEntityType(
                    type.c_str(), tool == nullptr ? nullptr : tool->handle(), handles.data(), detail::MAX_LOOT);
            return detail::adoptAll(handles, count);
        }

    private:
        static int generateChunk(const FalconChunkRequest *request, uint16_t *blocks, uint8_t *biomes,
                                 void *userData) {
            int made = 0;
            detail::guarded("A world generator threw an exception", [&] {
                GeneratedChunk chunk(*request, blocks, biomes);
                static_cast<const WorldGenerator *>(userData)->generate(chunk);
                made = 1;
            });
            return made;
        }

        static std::vector<std::string> list(uint32_t count, const char *(*at)(uint32_t)) {
            std::vector<std::string> values;
            for (uint32_t index = 0; index < count; ++index)
                values.push_back(detail::text(at(index)));
            return values;
        }
    };
}
