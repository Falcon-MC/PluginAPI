#pragma once

#include "falcon/Api.hpp"
#include "falcon/BlockPos.hpp"
#include "falcon/Item.hpp"
#include "falcon/PlayerInventory.hpp"
#include "falcon/Translatable.hpp"
#include "falcon/Vec3.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace falcon {
    class Entity;
    class Level;
    enum class Dimension : uint32_t;

    enum class CameraEase : uint32_t {
        Linear = FALCON_CAMERA_EASE_LINEAR,
        Spring = FALCON_CAMERA_EASE_SPRING,
        InSine = FALCON_CAMERA_EASE_IN_SINE,
        OutSine = FALCON_CAMERA_EASE_OUT_SINE,
        InOutSine = FALCON_CAMERA_EASE_IN_OUT_SINE,
        InQuad = FALCON_CAMERA_EASE_IN_QUAD,
        OutQuad = FALCON_CAMERA_EASE_OUT_QUAD,
        InOutQuad = FALCON_CAMERA_EASE_IN_OUT_QUAD,
        InCubic = FALCON_CAMERA_EASE_IN_CUBIC,
        OutCubic = FALCON_CAMERA_EASE_OUT_CUBIC,
        InOutCubic = FALCON_CAMERA_EASE_IN_OUT_CUBIC,
        InQuart = FALCON_CAMERA_EASE_IN_QUART,
        OutQuart = FALCON_CAMERA_EASE_OUT_QUART,
        InOutQuart = FALCON_CAMERA_EASE_IN_OUT_QUART,
        InQuint = FALCON_CAMERA_EASE_IN_QUINT,
        OutQuint = FALCON_CAMERA_EASE_OUT_QUINT,
        InOutQuint = FALCON_CAMERA_EASE_IN_OUT_QUINT,
        InExpo = FALCON_CAMERA_EASE_IN_EXPO,
        OutExpo = FALCON_CAMERA_EASE_OUT_EXPO,
        InOutExpo = FALCON_CAMERA_EASE_IN_OUT_EXPO,
        InCirc = FALCON_CAMERA_EASE_IN_CIRC,
        OutCirc = FALCON_CAMERA_EASE_OUT_CIRC,
        InOutCirc = FALCON_CAMERA_EASE_IN_OUT_CIRC,
        InBack = FALCON_CAMERA_EASE_IN_BACK,
        OutBack = FALCON_CAMERA_EASE_OUT_BACK,
        InOutBack = FALCON_CAMERA_EASE_IN_OUT_BACK,
        InElastic = FALCON_CAMERA_EASE_IN_ELASTIC,
        OutElastic = FALCON_CAMERA_EASE_OUT_ELASTIC,
        InOutElastic = FALCON_CAMERA_EASE_IN_OUT_ELASTIC,
        InBounce = FALCON_CAMERA_EASE_IN_BOUNCE,
        OutBounce = FALCON_CAMERA_EASE_OUT_BOUNCE,
        InOutBounce = FALCON_CAMERA_EASE_IN_OUT_BOUNCE
    };

    enum class TextKind : uint32_t {
        Popup = FALCON_TEXT_POPUP,
        Tip = FALCON_TEXT_TIP
    };

    enum class HudElement : uint32_t {
        PaperDoll = FALCON_HUD_PAPER_DOLL,
        Armor = FALCON_HUD_ARMOR,
        ToolTips = FALCON_HUD_TOOL_TIPS,
        TouchControls = FALCON_HUD_TOUCH_CONTROLS,
        Crosshair = FALCON_HUD_CROSSHAIR,
        Hotbar = FALCON_HUD_HOTBAR,
        Health = FALCON_HUD_HEALTH,
        ProgressBar = FALCON_HUD_PROGRESS_BAR,
        Hunger = FALCON_HUD_HUNGER,
        AirBubbles = FALCON_HUD_AIR_BUBBLES,
        HorseHealth = FALCON_HUD_HORSE_HEALTH,
        StatusEffects = FALCON_HUD_STATUS_EFFECTS,
        ItemText = FALCON_HUD_ITEM_TEXT
    };

    enum class CameraShake : uint32_t {
        Positional = FALCON_CAMERA_SHAKE_POSITIONAL,
        Rotational = FALCON_CAMERA_SHAKE_ROTATIONAL
    };

    enum class InputPermission : uint32_t {
        Camera = FALCON_INPUT_CAMERA,
        Movement = FALCON_INPUT_MOVEMENT,
        LateralMovement = FALCON_INPUT_LATERAL_MOVEMENT,
        Sneak = FALCON_INPUT_SNEAK,
        Jump = FALCON_INPUT_JUMP,
        Mount = FALCON_INPUT_MOUNT,
        Dismount = FALCON_INPUT_DISMOUNT,
        MoveForward = FALCON_INPUT_MOVE_FORWARD,
        MoveBackward = FALCON_INPUT_MOVE_BACKWARD,
        MoveLeft = FALCON_INPUT_MOVE_LEFT,
        MoveRight = FALCON_INPUT_MOVE_RIGHT
    };

    enum class InputMode : uint32_t {
        Unknown = FALCON_INPUT_MODE_UNKNOWN,
        KeyboardAndMouse = FALCON_INPUT_MODE_KEYBOARD_AND_MOUSE,
        Touch = FALCON_INPUT_MODE_TOUCH,
        Gamepad = FALCON_INPUT_MODE_GAMEPAD,
        MotionController = FALCON_INPUT_MODE_MOTION_CONTROLLER
    };

    enum class InputButton : uint32_t {
        Jump = FALCON_BUTTON_JUMP,
        Sneak = FALCON_BUTTON_SNEAK
    };

    enum class ChatStyle : uint32_t {
        NamePrefix = FALCON_CHAT_NAME_PREFIX,
        NameSuffix = FALCON_CHAT_NAME_SUFFIX,
        MessagePrefix = FALCON_CHAT_MESSAGE_PREFIX
    };

    struct SkinImage {
        uint32_t width = 0;
        uint32_t height = 0;
        /** RGBA, four bytes a pixel, rows from the top. */
        std::vector<uint8_t> rgba;
    };

    enum class GameMode : uint32_t {
        Survival = FALCON_GAME_MODE_SURVIVAL,
        Creative = FALCON_GAME_MODE_CREATIVE,
        Adventure = FALCON_GAME_MODE_ADVENTURE,
        Spectator = FALCON_GAME_MODE_SPECTATOR
    };

    class Player {
    public:
        static constexpr uint32_t SCOREBOARD_MAX_LINES = FALCON_SCOREBOARD_MAX_LINES;
        static constexpr uint32_t SCOREBOARD_MAX_TEXT_BYTES = FALCON_SCOREBOARD_MAX_TEXT_BYTES;

        explicit Player(FalconPlayer *handle) : mHandle(handle) {
        }

        bool valid() const {
            return mHandle != nullptr;
        }

        std::string name() const {
            return detail::text(detail::api().playerName(mHandle));
        }

        bool isOperator() const {
            return detail::api().playerIsOperator(mHandle) != 0;
        }

        void setOperator(bool value) const {
            detail::api().playerSetOperator(mHandle, value ? 1 : 0);
        }

        void sendMessage(const std::string &message) const {
            detail::api().playerSendMessage(mHandle, message.c_str());
        }

        /** In the player's language. */
        bool sendTranslated(const Translatable &message) const {
            const std::vector<FalconMessagePart> parts = message.parts();
            return detail::offers(&FalconServerApi::playerSendTranslated)
                   && detail::api().playerSendTranslated(mHandle, parts.data(), (uint32_t) parts.size()) != 0;
        }

        /**
         * What the player types goes to that channel from now on, an empty name for the public chat again. False for a
         * channel that does not reach the player. Once it is closed to them, their next message is not sent: they are
         * told, and their chat is public again.
         */
        bool setChatChannel(const std::string &channel) const {
            return detail::offers(&FalconServerApi::playerSetChatChannel)
                   && detail::api().playerSetChatChannel(mHandle, channel.c_str()) != 0;
        }

        /** Empty for the public chat. */
        std::string chatChannel() const {
            if (!detail::offers(&FalconServerApi::playerChatChannel))
                return std::string();
            return detail::text(detail::api().playerChatChannel(mHandle));
        }

        void kick(const std::string &reason) const {
            detail::api().playerKick(mHandle, reason.c_str());
        }

        /** Whether the server plays this player, as one from Server::spawnSimulatedPlayer. */
        bool isSimulated() const {
            return detail::api().playerIsSimulated(mHandle) != 0;
        }

        /** Makes a simulated player leave as a player who disconnects; false for any other player. */
        bool removeSimulated() const {
            return detail::api().playerRemoveSimulated(mHandle) != 0;
        }

        Entity entity() const;

        GameMode gameMode() const {
            return static_cast<GameMode>(detail::api().playerGameMode(mHandle));
        }

        void setGameMode(GameMode gameMode) const {
            detail::api().playerSetGameMode(mHandle, static_cast<FalconGameMode>(gameMode));
        }

        /** Whether this player can toggle flight using the client. */
        bool allowFlight() const {
            return detail::api().playerAllowFlight(mHandle) != 0;
        }

        void setAllowFlight(bool allowed) const {
            detail::api().playerSetAllowFlight(mHandle, allowed ? 1 : 0);
        }

        bool isFlying() const {
            return detail::api().playerIsFlying(mHandle) != 0;
        }

        void setFlying(bool flying) const {
            detail::api().playerSetFlying(mHandle, flying ? 1 : 0);
        }

        /** The flying speed, 0.05 by default; the Speed effect does not change it. 0 when the server lacks it. */
        float flySpeed() const {
            const auto &api = detail::api();
            if (api.size < offsetof(FalconServerApi, playerFlySpeed) + sizeof(api.playerFlySpeed)
                || api.playerFlySpeed == nullptr)
                return 0.0f;
            return api.playerFlySpeed(mHandle);
        }

        /** False when the server lacks it or the speed is not a finite positive number. */
        bool setFlySpeed(float speed) const {
            const auto &api = detail::api();
            if (api.size < offsetof(FalconServerApi, playerSetFlySpeed) + sizeof(api.playerSetFlySpeed)
                || api.playerSetFlySpeed == nullptr)
                return false;
            return api.playerSetFlySpeed(mHandle, speed) != 0;
        }

        float scale() const {
            return detail::api().playerScale(mHandle);
        }

        bool setScale(float scale) const {
            return detail::api().playerSetScale(mHandle, scale) != 0;
        }

        /** Changes this player's visibility for one viewer across subsequent updates. */
        void setVisibleTo(const Player &viewer, bool visible) const {
            detail::api().playerSetVisibleTo(mHandle, viewer.mHandle, visible ? 1 : 0);
        }

        void spawnTo(const Player &viewer) const {
            detail::api().playerSpawnTo(mHandle, viewer.mHandle);
        }

        void despawnFrom(const Player &viewer, bool sendPacket = true) const {
            detail::api().playerDespawnFrom(mHandle, viewer.mHandle, sendPacket ? 1 : 0);
        }

        bool isSpawnedTo(const Player &viewer) const {
            return detail::api().playerIsSpawnedTo(mHandle, viewer.mHandle) != 0;
        }

        std::string xuid() const {
            return detail::text(detail::api().playerXuid(mHandle));
        }

        std::string uuid() const {
            return detail::text(detail::api().playerUuid(mHandle));
        }

        std::string address() const {
            return detail::text(detail::api().playerAddress(mHandle));
        }

        /**
         * The network protocol of the player's game version, which can be older than the server's when it accepts
         * several versions.
         */
        int32_t protocolVersion() const {
            return detail::api().playerProtocolVersion(mHandle);
        }

        /**
         * The player's unique actor id: the one packets name the player by, such as UpdateAbilities, and the one
         * their saved data keeps from one session to the next. Not the runtime id of Entity::runtimeId.
         */
        int64_t uniqueId() const {
            return detail::api().playerUniqueId(mHandle);
        }

        /** Whether the client holds that chunk of the player's level, so an entity in it can be shown. */
        bool hasChunk(int32_t chunkX, int32_t chunkZ) const {
            return detail::api().playerHasChunk(mHandle, chunkX, chunkZ) != 0;
        }

        /**
         * Shows a form built from its JSON definition and returns its id, which the matching
         * PlayerFormResponseEvent carries. Returns 0 when the form could not be sent.
         */
        uint32_t sendForm(const std::string &formJson) const {
            return detail::api().playerSendForm(mHandle, formJson.c_str());
        }

        /**
         * Sends the player to another server. Returns false when the address is empty or the port invalid.
         */
        bool transfer(const std::string &address, uint32_t port = 19132) const {
            return detail::api().playerTransfer(mHandle, address.c_str(), port) != 0;
        }

        void sendTitle(const std::string &title, const std::string &subtitle = "") const {
            detail::api().playerSendTitle(mHandle, title.c_str(), subtitle.c_str());
        }

        /**
         * Shows or replaces the private sidebar in top-to-bottom order. The title must be nonempty.
         * The title and each line must be UTF-8 without NUL and fit in SCOREBOARD_MAX_TEXT_BYTES.
         */
        bool sendScoreboard(const std::string &title, const std::vector<std::string> &lines) const {
            if (lines.size() > SCOREBOARD_MAX_LINES || title.empty() || !validScoreboardText(title))
                return false;
            std::vector<const char *> values;
            values.reserve(lines.size());
            for (const std::string &line: lines) {
                if (!validScoreboardText(line))
                    return false;
                values.push_back(line.c_str());
            }
            return detail::api().playerSendScoreboard(mHandle, title.c_str(), values.data(),
                                                       static_cast<uint32_t>(values.size())) != 0;
        }

        /** Whether this plugin currently owns the player's private sidebar. */
        bool hasScoreboard() const {
            return detail::api().playerHasScoreboard(mHandle) != 0;
        }

        /** Updates an existing line of this plugin's sidebar, counting from zero at the top. */
        bool setScoreboardLine(uint32_t index, const std::string &text) const {
            if (index >= SCOREBOARD_MAX_LINES || !validScoreboardText(text))
                return false;
            return detail::api().playerSetScoreboardLine(mHandle, index, text.c_str()) != 0;
        }

        /** Restores the current server sidebar if this plugin still owns the player's sidebar. */
        bool removeScoreboard() const {
            return detail::api().playerRemoveScoreboard(mHandle) != 0;
        }

        /**
         * Shows a boss bar and returns its id. The newest bar of a player is displayed, the others wait behind it, and
         * a raid bar replaces them all while it is up. Percent goes from 0 to 1. Colors: 0 pink, 1 blue, 2 red,
         * 3 green, 4 yellow, 5 purple, 6 rebecca purple, 7 white.
         */
        uint32_t addBossBar(const std::string &title, float percent = 1.0f, uint32_t color = 5) const {
            return detail::api().playerAddBossBar(mHandle, title.c_str(), percent, color);
        }

        bool updateBossBar(uint32_t bar, const std::string &title, float percent, uint32_t color = 5) const {
            return detail::api().playerUpdateBossBar(mHandle, bar, title.c_str(), percent, color) != 0;
        }

        bool removeBossBar(uint32_t bar) const {
            return detail::api().playerRemoveBossBar(mHandle, bar) != 0;
        }

        /** Gives a filled image map of this player's world; dropped at the feet when the inventory is full. */
        bool giveMap(int64_t mapId) const {
            return detail::api().playerGiveMap(mHandle, mapId) != 0;
        }

        void sendActionBar(const std::string &message) const {
            detail::api().playerSendActionBar(mHandle, message.c_str());
        }

        /** The spawn point a bed, an anchor or /spawnpoint set; false when the player has none. */
        bool spawnPoint(BlockPos &position, Dimension &dimension) const {
            FalconBlockPos raw{};
            FalconDimension rawDimension = 0;
            if (detail::api().playerSpawnPoint(mHandle, &raw, &rawDimension) == 0)
                return false;
            position = BlockPos::from(raw);
            dimension = static_cast<Dimension>(rawDimension);
            return true;
        }

        bool setSpawnPoint(const Level &level, const BlockPos &position) const;

        void clearSpawnPoint() const {
            detail::api().playerClearSpawnPoint(mHandle);
        }

        /** The language code of the client, such as en_US. */
        std::string language() const {
            return detail::text(detail::api().playerLanguage(mHandle));
        }

        /** The platform number the client sent at login, in the game's own numbering. */
        int32_t deviceOs() const {
            return detail::api().playerDeviceOs(mHandle);
        }

        std::string skinId() const {
            return detail::text(detail::api().playerSkinId(mHandle));
        }

        SkinImage skinImage() const {
            SkinImage image;
            uint32_t length = 0;
            const uint8_t *data = detail::api().playerSkinImage(mHandle, &image.width, &image.height, &length);
            if (data != nullptr)
                image.rgba.assign(data, data + length);
            return image;
        }

        /**
         * Gives the player a classic skin and shows it to everyone. The image is RGBA, four bytes a pixel, at most
         * 128 by 128. Returns false when the image does not have the size it announces.
         */
        bool setSkin(const std::string &skinId, const SkinImage &image) const {
            return detail::api().playerSetSkin(mHandle, skinId.c_str(), image.rgba.data(),
                                               static_cast<uint32_t>(image.rgba.size()), image.width,
                                               image.height) != 0;
        }

        /** Switches the camera to a preset such as minecraft:free, easing over easeTime seconds when above 0. */
        bool setCamera(const std::string &preset, float easeTime = 0.0f, CameraEase ease = CameraEase::Linear) const {
            return detail::api().playerSetCamera(mHandle, preset.c_str(), nullptr, nullptr, easeTime,
                                                 static_cast<FalconCameraEase>(ease)) != 0;
        }

        /** A preset placed at a position and rotation (x pitch, y yaw, in degrees). */
        bool setCamera(const std::string &preset, const Vec3 &position, const Vec3 &rotation, float easeTime = 0.0f,
                       CameraEase ease = CameraEase::Linear) const {
            const FalconVec3 at = position.raw();
            const FalconVec3 turned = rotation.raw();
            return detail::api().playerSetCamera(mHandle, preset.c_str(), &at, &turned, easeTime,
                                                 static_cast<FalconCameraEase>(ease)) != 0;
        }

        /** Fades the screen to a 0xRRGGBB color and back, times in seconds. */
        bool fadeCamera(float fadeIn, float hold, float fadeOut, uint32_t color = 0x000000) const {
            return detail::api().playerFadeCamera(mHandle, fadeIn, hold, fadeOut, color) != 0;
        }

        void clearCamera() const {
            detail::api().playerClearCamera(mHandle);
        }

        /** Ticks left on the cooldown of the item's category, 0 when it is ready. */
        int32_t itemCooldown(const Item &item) const {
            return detail::api().playerItemCooldown(mHandle, item.handle());
        }

        bool startItemCooldown(const Item &item, int32_t ticks) const {
            return detail::api().playerStartItemCooldown(mHandle, item.handle(), ticks) != 0;
        }

        /**
         * Opens a container screen holding the plugin's own items, drawn from a block or an entity the client knows;
         * onClose runs once when it closes. Returns the window, 0 while another window is open.
         */
        uint32_t openWindow(uint32_t containerType, const BlockPos &position, uint32_t size,
                            std::function<void()> onClose = nullptr, int64_t actorUniqueId = -1) const {
            auto *stored = new std::function<void()>(std::move(onClose));
            FalconWindowDescriptor descriptor{containerType, position.raw(), actorUniqueId, size, &closeWindowHandler,
                                              stored};
            const uint32_t window = detail::api().playerOpenWindow(detail::plugin(), mHandle, &descriptor);
            if (window == 0)
                delete stored;
            return window;
        }

        std::optional<Item> windowItem(uint32_t window, uint32_t slot) const {
            return Item::adopt(detail::api().playerWindowItem(mHandle, window, slot));
        }

        bool setWindowItem(uint32_t window, uint32_t slot, const Item &item) const {
            return detail::api().playerSetWindowItem(mHandle, window, slot, item.handle()) != 0;
        }

        void closeWindow(uint32_t window) const {
            detail::api().playerCloseWindow(mHandle, window);
        }

        /** Says one line in the public chat as this player, as if they typed it; the chat events fire. */
        bool chat(const std::string &message) const {
            return detail::api().playerChat(mHandle, message.c_str()) != 0;
        }

        /** Sends this player the commands it may run again, as when it joined: after its permissions changed. */
        bool sendCommands() const {
            return detail::api().playerSendCommands(mHandle) != 0;
        }

        /** Closes every form this player has open, after the forms already sent. */
        bool closeForms() const {
            return detail::api().playerCloseForms(mHandle) != 0;
        }

        /** Changes the name shown above this player for everyone, without changing the login name. */
        bool setNameTag(const std::string &nameTag) const {
            return detail::api().playerSetNameTag(mHandle, nameTag.c_str()) != 0;
        }

        /** Average round trip in milliseconds; -1 until known. */
        int32_t ping() const {
            return detail::api().playerPing(mHandle);
        }

        /** Runs a command line, without the slash, as this player, with the player's permissions. */
        bool executeCommand(const std::string &commandLine) const {
            return detail::api().playerExecuteCommand(mHandle, commandLine.c_str()) != 0;
        }

        /** Plays a sound only this player hears, from a position in its level. */
        void playSound(const std::string &sound, const Vec3 &position, float volume = 1.0f, float pitch = 1.0f) const {
            detail::api().playerPlaySound(mHandle, sound.c_str(), position.raw(), volume, pitch);
        }

        /** An empty name stops every sound. */
        void stopSound(const std::string &sound = "") const {
            detail::api().playerStopSound(mHandle, detail::nullable(sound));
        }

        /** Shows a particle effect only this player sees, in its level. */
        void spawnParticle(const std::string &particle, const Vec3 &position) const {
            detail::api().playerSpawnParticle(mHandle, particle.c_str(), position.raw());
        }

        float food() const {
            return detail::api().playerFood(mHandle);
        }

        /** Effective chunk streaming radius in chunks. */
        int32_t viewDistance() const {
            return detail::api().playerViewDistance(mHandle);
        }

        float saturation() const {
            return detail::api().playerSaturation(mHandle);
        }

        float exhaustion() const {
            return detail::api().playerExhaustion(mHandle);
        }

        void setFood(float food) const {
            detail::api().playerSetFood(mHandle, food);
        }

        int32_t xpLevel() const {
            return detail::api().playerXpLevel(mHandle);
        }

        void setXpLevel(int32_t level) const {
            detail::api().playerSetXpLevel(mHandle, level);
        }

        PlayerInventory inventory() const {
            return PlayerInventory(mHandle);
        }

        bool hasPermission(const std::string &node) const {
            return detail::api().playerHasPermission(mHandle, node.c_str()) != 0;
        }

        void setPermission(const std::string &node, bool value = true) const {
            detail::api().playerSetPermission(detail::plugin(), mHandle, node.c_str(), value ? 1 : 0);
        }

        void unsetPermission(const std::string &node) const {
            detail::api().playerUnsetPermission(detail::plugin(), mHandle, node.c_str());
        }

        /** An explicit decision for the node: -1 denies, 0 none, 1 grants; defaults and operator status left out. */
        int32_t permissionOverride(const std::string &node) const {
            return detail::api().playerPermissionOverride(mHandle, node.c_str());
        }

        bool sendPacket(uint32_t packetId, const uint8_t *data, std::size_t length) const {
            return detail::api().playerSendPacket(mHandle, packetId, data, static_cast<uint32_t>(length)) != 0;
        }

        bool sendPacket(uint32_t packetId, const std::vector<uint8_t> &data) const {
            return sendPacket(packetId, data.data(), data.size());
        }

        bool sendPacket(uint32_t packetId, std::string_view data) const {
            return sendPacket(packetId, reinterpret_cast<const uint8_t *>(data.data()), data.size());
        }

        /**
         * Shows a block to this player alone, the world keeps its own. The player's movement collides with it, nobody
         * else's does. It lasts until resetBlock or until the server sends the real block again: the block changes,
         * the player clicks or breaks it, its chunk leaves the view. False for an unknown block, a position outside
         * the world, a chunk the player was not sent or a server that lacks it.
         */
        bool sendBlock(const BlockPos &position, const std::string &name, const std::string &statesJson = "") const {
            return sendBlockAtLayer(position, 0, name, statesJson);
        }

        /** Layer 0 is the block, 1 the water in it. */
        bool sendBlockAtLayer(const BlockPos &position, uint32_t layer, const std::string &name,
                              const std::string &statesJson = "") const {
            const auto &api = detail::api();
            if (api.size < offsetof(FalconServerApi, playerSendBlock) + sizeof(api.playerSendBlock)
                || api.playerSendBlock == nullptr)
                return false;
            return api.playerSendBlock(mHandle, position.raw(), layer, name.c_str(), detail::nullable(statesJson)) != 0;
        }

        /** Shows the world's block again, both layers. */
        bool resetBlock(const BlockPos &position) const {
            const auto &api = detail::api();
            if (api.size < offsetof(FalconServerApi, playerResetBlock) + sizeof(api.playerResetBlock)
                || api.playerResetBlock == nullptr)
                return false;
            return api.playerResetBlock(mHandle, position.raw()) != 0;
        }

        /** Times in ticks; an empty title clears it, an empty subtitle sends none. */
        bool sendTitle(const std::string &title, const std::string &subtitle, int32_t fadeIn, int32_t stay,
                       int32_t fadeOut) const {
            return detail::api().playerSendTitleTimed(mHandle, title.c_str(), detail::nullable(subtitle), fadeIn, stay,
                                                      fadeOut) != 0;
        }

        bool sendText(TextKind kind, const std::string &message) const {
            return detail::api().playerSendText(mHandle, static_cast<FalconTextKind>(kind), message.c_str()) != 0;
        }

        bool sendToast(const std::string &title, const std::string &message) const {
            return detail::api().playerSendToast(mHandle, title.c_str(), message.c_str()) != 0;
        }

        /** Hides or gives back the listed HUD elements; an empty list means all of them. */
        bool setHudVisible(bool visible, const std::vector<HudElement> &elements = {}) const {
            std::vector<FalconHudElement> raw;
            for (const HudElement element: elements)
                raw.push_back(static_cast<FalconHudElement>(element));
            return detail::api().playerSetHudVisible(mHandle, visible ? 1 : 0, raw.empty() ? nullptr : raw.data(),
                                                     static_cast<uint32_t>(raw.size())) != 0;
        }

        bool isHudElementHidden(HudElement element) const {
            return detail::api().playerIsHudElementHidden(mHandle, static_cast<FalconHudElement>(element)) != 0;
        }

        /** Pushes a fog on the player's fog stack (16 at most); the entry's index, -1 when refused. */
        int32_t pushFog(const std::string &fogId, const std::string &tag = std::string()) const {
            return detail::api().playerPushFog(mHandle, fogId.c_str(), detail::nullable(tag));
        }

        /** Pops the topmost fog with the tag, any fog for an empty tag; the fog popped. */
        std::optional<std::string> popFog(const std::string &tag = std::string()) const {
            const char *fog = detail::api().playerPopFog(mHandle, detail::nullable(tag));
            if (fog == nullptr)
                return std::nullopt;
            return std::string(fog);
        }

        /** Removes every fog with the tag, the whole stack for an empty tag. */
        bool removeFog(const std::string &tag = std::string()) const {
            return detail::api().playerRemoveFog(mHandle, detail::nullable(tag)) != 0;
        }

        /** A preset camera at an optional position looking at a point. */
        bool setCameraFacing(const std::string &preset, const Vec3 &facing, const std::optional<Vec3> &position = {},
                             float easeTime = 0.0f, CameraEase ease = CameraEase::Linear) const {
            const FalconVec3 target = facing.raw();
            const FalconVec3 at = position ? position->raw() : FalconVec3{};
            return detail::api().playerSetCameraFacing(mHandle, preset.c_str(), position ? &at : nullptr, &target,
                                                       nullptr, easeTime, static_cast<FalconCameraEase>(ease)) != 0;
        }

        /** A preset camera at an optional position looking at an entity. */
        bool setCameraFacing(const std::string &preset, const Entity &facing, const std::optional<Vec3> &position = {},
                             float easeTime = 0.0f, CameraEase ease = CameraEase::Linear) const;

        /** 30 to 110 degrees; 0 gives the player's own field of view back. */
        bool setCameraFov(float fov, float easeTime = 0.0f, CameraEase ease = CameraEase::Linear) const {
            return detail::api().playerSetCameraFov(mHandle, fov, easeTime, static_cast<FalconCameraEase>(ease)) != 0;
        }

        /** Intensity in (0, 4], seconds above 0. */
        bool shakeCamera(float intensity, float seconds, CameraShake type = CameraShake::Positional) const {
            return detail::api().playerShakeCamera(mHandle, intensity, seconds,
                                                   static_cast<FalconCameraShake>(type)) != 0;
        }

        bool stopCameraShake() const {
            return detail::api().playerStopCameraShake(mHandle) != 0;
        }

        bool attachCamera(const Entity &entity) const;

        bool detachCamera() const {
            return detail::api().playerAttachCamera(mHandle, nullptr) != 0;
        }

        bool setInputPermission(InputPermission category, bool enabled) const {
            return detail::api().playerSetInputPermission(mHandle, static_cast<FalconInputPermission>(category),
                                                          enabled ? 1 : 0) != 0;
        }

        bool inputPermission(InputPermission category) const {
            return detail::api().playerInputPermission(mHandle, static_cast<FalconInputPermission>(category)) == 1;
        }

        /** Plays a music track, or queues it after the current one; fade in seconds. */
        bool playMusic(const std::string &track, float volume = 1.0f, float fade = 0.0f, bool loop = false,
                       bool queue = false) const {
            return detail::api().playerPlayMusic(mHandle, track.c_str(), volume, fade, loop ? 1 : 0,
                                                 queue ? 1 : 0) != 0;
        }

        bool stopMusic(float fade = 0.0f) const {
            return detail::api().playerStopMusic(mHandle, fade) != 0;
        }

        InputMode inputMode() const {
            return static_cast<InputMode>(detail::api().playerInputMode(mHandle));
        }

        bool buttonPressed(InputButton button) const {
            return detail::api().playerButtonPressed(mHandle, static_cast<FalconInputButton>(button)) != 0;
        }

        /** The movement input as x then y, each in [-1, 1]. */
        std::pair<float, float> movementVector() const {
            float x = 0.0f;
            float y = 0.0f;
            detail::api().playerMovementVector(mHandle, &x, &y);
            return {x, y};
        }

        /** All the experience the player holds now. */
        int32_t totalXp() const {
            return detail::api().playerExperience(mHandle, FALCON_XP_TOTAL);
        }

        /** What the current level holds so far. */
        int32_t xpAtLevel() const {
            return detail::api().playerExperience(mHandle, FALCON_XP_AT_LEVEL);
        }

        /** What the current level needs in all to reach the next. */
        int32_t xpForNextLevel() const {
            return detail::api().playerExperience(mHandle, FALCON_XP_FOR_NEXT_LEVEL);
        }

        /** The new total. */
        int32_t addXp(int32_t amount) const {
            return detail::api().playerAddExperience(mHandle, amount);
        }

        /** The new level. */
        int32_t addLevels(int32_t levels) const {
            return detail::api().playerAddLevels(mHandle, levels);
        }

        std::string chatStyle(ChatStyle field) const {
            return detail::text(detail::api().playerChatStyle(mHandle, static_cast<FalconChatStyle>(field)));
        }

        bool setChatStyle(ChatStyle field, const std::string &value) const {
            return detail::api().playerSetChatStyle(mHandle, static_cast<FalconChatStyle>(field), value.c_str()) != 0;
        }

        FalconPlayer *handle() const {
            return mHandle;
        }

    private:
        static bool validScoreboardText(std::string_view text) {
            if (text.size() > SCOREBOARD_MAX_TEXT_BYTES)
                return false;
            for (std::size_t i = 0; i < text.size();) {
                const auto lead = static_cast<unsigned char>(text[i++]);
                if (lead == 0)
                    return false;
                if (lead < 0x80)
                    continue;
                if (lead < 0xc2 || lead > 0xf4)
                    return false;
                const std::size_t remaining = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
                if (text.size() - i < remaining)
                    return false;
                // Exclude overlong sequences, UTF-16 surrogates and code points above U+10FFFF.
                const auto second = static_cast<unsigned char>(text[i]);
                if ((lead == 0xe0 && second < 0xa0) || (lead == 0xed && second >= 0xa0) ||
                    (lead == 0xf0 && second < 0x90) || (lead == 0xf4 && second >= 0x90))
                    return false;
                for (std::size_t end = i + remaining; i < end; ++i) {
                    if ((static_cast<unsigned char>(text[i]) & 0xc0) != 0x80)
                        return false;
                }
            }
            return true;
        }

        static void closeWindowHandler(FalconPlayer *, uint32_t, void *userData) {
            std::unique_ptr<std::function<void()>> onClose(static_cast<std::function<void()> *>(userData));
            if (*onClose)
                detail::guarded("A window close handler threw an exception", [&] { (*onClose)(); });
        }

        FalconPlayer *mHandle;
    };
}

#include "falcon/Entity.hpp"
#include "falcon/Level.hpp"

namespace falcon {
    inline Entity Player::entity() const {
        return Entity(detail::api().playerEntity(mHandle));
    }

    inline bool Player::setSpawnPoint(const Level &level, const BlockPos &position) const {
        return detail::api().playerSetSpawnPoint(mHandle, level.handle(), position.raw()) != 0;
    }

    inline bool Player::setCameraFacing(const std::string &preset, const Entity &facing,
                                        const std::optional<Vec3> &position, float easeTime, CameraEase ease) const {
        const FalconVec3 at = position ? position->raw() : FalconVec3{};
        return detail::api().playerSetCameraFacing(mHandle, preset.c_str(), position ? &at : nullptr, nullptr,
                                                   facing.handle(), easeTime, static_cast<FalconCameraEase>(ease)) != 0;
    }

    inline bool Player::attachCamera(const Entity &entity) const {
        return detail::api().playerAttachCamera(mHandle, entity.handle()) != 0;
    }
}
