#pragma once

#include "falcon/BlockPos.hpp"
#include "falcon/Drops.hpp"
#include "falcon/Events.hpp"
#include "falcon/Item.hpp"
#include "falcon/Level.hpp"
#include "falcon/Player.hpp"
#include "falcon/PlayerInventory.hpp"
#include "falcon/ResourcePacks.hpp"
#include "falcon/Vec3.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace falcon {
    /** Fires as a player dies, before what they carry and their experience drop. */
    class PlayerDeathEvent : public DropsEvent {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_DEATH;

        using DropsEvent::DropsEvent;

        bool keepInventory() const {
            return detail::api().eventKeepInventory(mHandle) != 0;
        }

        void setKeepInventory(bool keep) const {
            detail::api().eventSetKeepInventory(mHandle, keep ? 1 : 0);
        }

        bool keepExperience() const {
            return detail::api().eventKeepExperience(mHandle) != 0;
        }

        void setKeepExperience(bool keep) const {
            detail::api().eventSetKeepExperience(mHandle, keep ? 1 : 0);
        }

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        std::string message() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        void setMessage(const std::string &message) const {
            detail::api().eventSetMessage(mHandle, message.c_str());
        }
    };

    class PlayerRespawnEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_RESPAWN;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Vec3 position() const {
            return Vec3::from(detail::api().eventTo(mHandle));
        }

        void setPosition(const Vec3 &position) const {
            detail::api().eventSetTo(mHandle, position.raw());
        }
    };

    class PlayerMoveEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_MOVE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Vec3 from() const {
            return Vec3::from(detail::api().eventFrom(mHandle));
        }

        Vec3 to() const {
            return Vec3::from(detail::api().eventTo(mHandle));
        }

        void setTo(const Vec3 &position) const {
            detail::api().eventSetTo(mHandle, position.raw());
        }
    };

    class PlayerDropItemEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_DROP_ITEM;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }
    };

    class PlayerCommandEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_COMMAND;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        std::string command() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        void setCommand(const std::string &command) const {
            detail::api().eventSetMessage(mHandle, command.c_str());
        }
    };

    class PlayerGameModeChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_GAME_MODE_CHANGE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        GameMode gameMode() const {
            return static_cast<GameMode>(detail::api().eventGameMode(mHandle));
        }

        GameMode previousGameMode() const {
            return static_cast<GameMode>(detail::api().eventPreviousGameMode(mHandle));
        }
    };

    class PlayerChangeWorldEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_CHANGE_WORLD;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        std::string world() const {
            return detail::text(detail::api().eventWorldName(mHandle));
        }

        std::string previousWorld() const {
            return detail::text(detail::api().eventPreviousWorldName(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        Vec3 from() const {
            return Vec3::from(detail::api().eventFrom(mHandle));
        }

        Vec3 to() const {
            return Vec3::from(detail::api().eventTo(mHandle));
        }

        void setTo(const Vec3 &position) const {
            detail::api().eventSetTo(mHandle, position.raw());
        }
    };

    class PlayerChangeDimensionEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_CHANGE_DIMENSION;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Dimension dimension() const {
            return static_cast<Dimension>(detail::api().eventDimension(mHandle));
        }

        Dimension previousDimension() const {
            return static_cast<Dimension>(detail::api().eventPreviousDimension(mHandle));
        }

        Vec3 from() const {
            return Vec3::from(detail::api().eventFrom(mHandle));
        }

        Vec3 to() const {
            return Vec3::from(detail::api().eventTo(mHandle));
        }

        void setTo(const Vec3 &position) const {
            detail::api().eventSetTo(mHandle, position.raw());
        }
    };

    class PlayerPickupItemEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_PICKUP_ITEM;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }
    };

    class PlayerPreLoginEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_PRE_LOGIN;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The client port. */
        int32_t port() const {
            return static_cast<int32_t>(detail::api().eventAmount(mHandle));
        }

        std::string kickMessage() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        void setKickMessage(const std::string &message) const {
            detail::api().eventSetMessage(mHandle, message.c_str());
        }

        /**
         * The client data sent in the login request, as the JSON object the client signed.
         */
        std::string clientData() const {
            return detail::text(detail::api().eventClientData(mHandle));
        }

        /**
         * One top-level field of the client data, as text; empty when the client did not send it.
         */
        std::string clientDataField(const std::string &key) const {
            return detail::text(detail::api().eventClientDataField(mHandle, key.c_str()));
        }

        std::string serverAddress() const {
            return clientDataField("ServerAddress");
        }

        std::string gameVersion() const {
            return clientDataField("GameVersion");
        }

        std::string deviceModel() const {
            return clientDataField("DeviceModel");
        }

        std::string deviceOS() const {
            return clientDataField("DeviceOS");
        }

        std::string thirdPartyName() const {
            return clientDataField("ThirdPartyName");
        }
    };

    /**
     * Fired when a client opens a connection, before it sends any game packet. Cancelling it closes
     * the connection without a disconnect screen.
     */
    class ConnectionOpenEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_CONNECTION_OPEN;

        using Event::Event;

        std::string address() const {
            return detail::text(detail::api().eventAddress(mHandle));
        }

        /**
         * The transport the client connected with: "raknet" or "nethernet".
         */
        std::string transport() const {
            return detail::text(detail::api().eventTransport(mHandle));
        }

        /**
         * The GUID the client announced during the RakNet handshake, or 0 on other transports.
         */
        uint64_t clientGuid() const {
            return detail::api().eventClientGuid(mHandle);
        }

        /**
         * The datagram size negotiated during the RakNet handshake, or 0 on other transports.
         */
        uint32_t mtuSize() const {
            return detail::api().eventMtuSize(mHandle);
        }
    };

    /**
     * Fired when a player answers or closes a form sent with Player::sendForm.
     */
    class PlayerFormResponseEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_FORM_RESPONSE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        uint32_t formId() const {
            return detail::api().eventFormId(mHandle);
        }

        /**
         * The answer as JSON: the button index, a boolean or the array of custom form values.
         * Empty when the player closed the form.
         */
        std::string response() const {
            return detail::text(detail::api().eventFormResponse(mHandle));
        }

        bool closed() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    class PlayerToggleSneakEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_TOGGLE_SNEAK;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        bool isSneaking() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    class PlayerToggleSprintEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_TOGGLE_SPRINT;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        bool isSprinting() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    class PlayerToggleFlightEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_TOGGLE_FLIGHT;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        bool isFlying() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    class PlayerItemHeldEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_ITEM_HELD;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        int32_t previousSlot() const {
            return detail::api().eventSourceSlot(mHandle);
        }

        int32_t newSlot() const {
            return detail::api().eventDestinationSlot(mHandle);
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }
    };

    class PlayerItemConsumeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_ITEM_CONSUME;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }
    };

    class PlayerBedEnterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_BED_ENTER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        BlockPos bed() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }
    };

    class PlayerBedLeaveEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_BED_LEAVE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        BlockPos bed() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }
    };

    class PlayerJumpEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_JUMP;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }
    };

    class PlayerFoodChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_FOOD_CHANGE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        double food() const {
            return detail::api().eventAmount(mHandle);
        }

        void setFood(double food) const {
            detail::api().eventSetAmount(mHandle, food);
        }

        double previousFood() const {
            return detail::api().eventPreviousAmount(mHandle);
        }
    };

    class PlayerExperienceChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_EXPERIENCE_CHANGE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        int32_t amount() const {
            return (int32_t) detail::api().eventAmount(mHandle);
        }

        void setAmount(int32_t amount) const {
            detail::api().eventSetAmount(mHandle, (double) amount);
        }
    };

    /**
     * A player is moved by a command, an ender pearl, a chorus fruit, an end gateway or a plugin; cancellable, the
     * destination can change.
     */
    class PlayerTeleportEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_TELEPORT;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Vec3 from() const {
            return Vec3::from(detail::api().eventFrom(mHandle));
        }

        Vec3 to() const {
            return Vec3::from(detail::api().eventTo(mHandle));
        }

        void setTo(const Vec3 &position) const {
            detail::api().eventSetTo(mHandle, position.raw());
        }

        /** The destination level, if the teleport source supplies one. */
        std::optional<Level> level() const {
            FalconLevel *destination = detail::api().eventLevel(mHandle);
            if (destination == nullptr)
                return std::nullopt;
            return Level(destination);
        }

        /** Sends the teleport to another level; false when this teleport has no destination level. */
        bool setLevel(const Level &level) const {
            return detail::api().eventSetTeleportLevel(mHandle, level.handle()) != 0;
        }

        std::string cause() const {
            return detail::text(detail::api().eventCause(mHandle));
        }
    };

    /** A player uses the held item in the air; cancellable. The item is a copy. */
    class PlayerItemUseEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_ITEM_USE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }
    };

    /** A player fills a bucket from a liquid, a cauldron or powder snow; cancellable. */
    class PlayerBucketFillEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_BUCKET_FILL;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Item bucket() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        BlockPos block() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }
    };

    /** A player empties a bucket into the world or a cauldron; cancellable. The block is where the content goes. */
    class PlayerBucketEmptyEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_BUCKET_EMPTY;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Item bucket() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        BlockPos block() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }
    };

    /** A player reels in a hook that caught a fish or holds an entity; cancellable. */
    class PlayerFishEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_FISH;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Entity hook() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        std::optional<Entity> caught() const {
            FalconEntity *entity = detail::api().eventTarget(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }

        bool caughtFish() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    /** An armor slot of a player changed through the inventory or by equipping the held item; not cancellable. */
    class PlayerArmorChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_ARMOR_CHANGE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        ArmorSlot slot() const {
            return static_cast<ArmorSlot>(detail::api().eventDestinationSlot(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        Item previousItem() const {
            return Item::borrow(detail::api().eventResult(mHandle));
        }
    };

    /** A player plays an emote; cancellable, the others then do not see it. */
    class PlayerEmoteEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_EMOTE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        std::string emote() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }
    };

    /** A player picks a block with the middle button. */
    class PlayerBlockPickEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_BLOCK_PICK;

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

        /** The item the player gets. Borrowed for the event. */
        Item item() const {
            return Item::borrow(detail::api().eventResult(mHandle));
        }

        void setItem(const Item &item) const {
            detail::api().eventSetResult(mHandle, item.handle());
        }
    };

    /** A player changes skin. */
    class PlayerChangeSkinEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_CHANGE_SKIN;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** JSON [current, proposed]; each skin is [id, image, cape, geometry name, geometry], every field base64. */
        std::string skins() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        /** Accepts a proposed skin or the pair returned by skins(). An invalid proposal refuses the change. */
        void setSkins(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** A connection becomes a player, before it spawns. Not cancellable. */
    class PlayerCreationEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_CREATION;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The client port. */
        int32_t port() const {
            return static_cast<int32_t>(detail::api().eventAmount(mHandle));
        }
    };

    /**
     * A player's data is about to be read from them to be saved: what a plugin keeps apart, it puts on the player now
     * and it is part of this save. Not cancellable.
     */
    class PlayerDataPrepareEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_DATA_PREPARE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** Whether this is the last save of a player who left. */
        bool isLeaving() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    /** A player's data is about to be saved. Not cancellable. */
    class PlayerDataSaveEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_DATA_SAVE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The player name. */
        std::string name() const {
            return detail::text(detail::api().eventName(mHandle));
        }

        /** The saved compound as little-endian NBT. */
        std::vector<uint8_t> data() const {
            uint32_t length = 0;
            const uint8_t *data = detail::api().eventPacketData(mHandle, &length);
            if (data == nullptr)
                return {};
            return std::vector<uint8_t>(data, data + length);
        }

        /** Replaces what is saved; data that is not a compound is ignored. */
        void setData(const std::vector<uint8_t> &data) const {
            detail::api().eventSetPacketData(mHandle, data.data(), static_cast<uint32_t>(data.size()));
        }
    };

    /** A player logs in while a player with the same name or account is online. */
    class PlayerDuplicateLoginEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_DUPLICATE_LOGIN;

        using Event::Event;

        /** The player who logs in. */
        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The player already online. */
        std::optional<Entity> existing() const {
            FalconEntity *entity = detail::api().eventTarget(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }

        /** True for the same account, false for the same name only. */
        bool sameAccount() const {
            return detail::api().eventState(mHandle) != 0;
        }

        std::string kickReason() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        void setKickReason(const std::string &text) const {
            detail::api().eventSetMessage(mHandle, text.c_str());
        }

        /** The client port. */
        int32_t port() const {
            return static_cast<int32_t>(detail::api().eventAmount(mHandle));
        }
    };

    /** A player edits a book and quill. */
    class PlayerEditBookEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_EDIT_BOOK;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** A copy of the book before the edit. */
        Item book() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        /** The book after the edit. Borrowed for the event. */
        Item result() const {
            return Item::borrow(detail::api().eventResult(mHandle));
        }

        void setResult(const Item &item) const {
            detail::api().eventSetResult(mHandle, item.handle());
        }

        /** The edit: 0 replace page, 1 add page, 2 delete page, 3 swap pages, 4 sign. */
        int32_t action() const {
            return static_cast<int32_t>(detail::api().eventAmount(mHandle));
        }

        /** The page edited. */
        int32_t page() const {
            return detail::api().eventChunkX(mHandle);
        }

        /** The other page of a swap. */
        int32_t secondaryPage() const {
            return detail::api().eventChunkZ(mHandle);
        }
    };

    /** An enchanting table offers its three options. */
    class PlayerEnchantingOptionsEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_ENCHANTING_OPTIONS;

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

        /** A copy of the item on the table. */
        Item input() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        /** A copy of the lapis on the table. Borrowed for the event. */
        Item material() const {
            return Item::borrow(detail::api().eventResult(mHandle));
        }

        /** The options as JSON. */
        std::string options() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        /** Replaces the options; JSON the server cannot read keeps the original ones. */
        void setOptions(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** A player picks an entity with the middle button. */
    class PlayerEntityPickEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_ENTITY_PICK;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        /** The item the player gets. Borrowed for the event. */
        Item item() const {
            return Item::borrow(detail::api().eventResult(mHandle));
        }

        void setItem(const Item &item) const {
            detail::api().eventSetResult(mHandle, item.handle());
        }
    };

    /** A player swings at nothing. */
    class PlayerMissSwingEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_MISS_SWING;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }
    };

    /** A chunk was sent to a player. Not cancellable. */
    class PlayerPostChunkSendEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_POST_CHUNK_SEND;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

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

    /** The server is about to offer its resource packs to a joining player. Not cancellable. */
    class PlayerResourcePackOfferEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_RESOURCE_PACK_OFFER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** Whether the player must accept the packs. */
        bool required() const {
            return detail::api().eventState(mHandle) != 0;
        }

        /** The packs offered, in order. The archive bytes are copied only by packData. */
        std::vector<OfferedResourcePack> packs() const {
            std::vector<OfferedResourcePack> result;
            const uint32_t count = detail::api().eventResourcePackCount(mHandle);
            for (uint32_t index = 0; index < count; ++index) {
                FalconOfferedResourcePack pack{};
                if (detail::api().eventResourcePackAt(mHandle, index, &pack) == 0)
                    continue;
                result.push_back(OfferedResourcePack{detail::text(pack.id), detail::text(pack.name),
                                                     detail::text(pack.version), detail::text(pack.contentKey),
                                                     detail::text(pack.sha256), pack.size});
            }
            return result;
        }

        /** The zip bytes of the pack at index; empty for a bad index. */
        std::vector<uint8_t> packData(uint32_t index) const {
            FalconOfferedResourcePack pack{};
            if (detail::api().eventResourcePackAt(mHandle, index, &pack) == 0 || pack.data == nullptr)
                return {};
            const auto *bytes = reinterpret_cast<const uint8_t *>(pack.data);
            return std::vector<uint8_t>(bytes, bytes + pack.dataSize);
        }

        /**
         * Replaces the offer for this player only. An entry with an id and no archive keeps a pack already offered;
         * an entry with an archive adds or replaces one. False when an archive is invalid: the offer stays.
         */
        bool replaceOffer(const std::vector<ResourcePackOfferEntry> &packs, bool required) const {
            std::vector<FalconResourcePackOfferEntry> entries;
            entries.reserve(packs.size());
            for (const ResourcePackOfferEntry &pack: packs) {
                FalconResourcePackOfferEntry entry{};
                entry.id = detail::nullable(pack.id);
                entry.archive.data = reinterpret_cast<const char *>(pack.archive.data.data());
                entry.archive.size = static_cast<uint32_t>(pack.archive.data.size());
                entry.archive.contentKey = detail::nullable(pack.archive.contentKey);
                entries.push_back(entry);
            }
            return detail::api().eventReplaceResourcePackOffer(mHandle, entries.data(),
                                                               static_cast<uint32_t>(entries.size()),
                                                               required ? 1 : 0) != 0;
        }
    };

    /** A player uses a charged respawn anchor. */
    class PlayerRespawnAnchorUseEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_RESPAWN_ANCHOR_USE;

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

        /** True when it sets the spawn, false when it explodes. */
        bool setsSpawn() const {
            return detail::api().eventAmount(mHandle) != 0.0;
        }

        void setSetsSpawn(bool value) const {
            detail::api().eventSetAmount(mHandle, value ? 1.0 : 0.0);
        }
    };

    /** A player starts or stops gliding. */
    class PlayerToggleGlideEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_TOGGLE_GLIDE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The new state. */
        bool isGliding() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    /** A player starts or stops swimming. */
    class PlayerToggleSwimEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_TOGGLE_SWIM;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The new state. */
        bool isSwimming() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    /** A player's view distance changed. Not cancellable. */
    class PlayerViewDistanceChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_VIEW_DISTANCE_CHANGE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** In chunks. */
        int32_t distance() const {
            return static_cast<int32_t>(detail::api().eventAmount(mHandle));
        }

        /** -1 for the first request. */
        int32_t previousDistance() const {
            return static_cast<int32_t>(detail::api().eventPreviousAmount(mHandle));
        }
    };

    /** A client asks to log in, before any player exists. */
    class PlayerLoginAttemptEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_LOGIN_ATTEMPT;

        using Event::Event;

        std::string kickReason() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        void setKickReason(const std::string &text) const {
            detail::api().eventSetMessage(mHandle, text.c_str());
        }

        bool requiresAuthentication() const {
            return detail::api().eventState(mHandle) != 0 || detail::api().eventAmount(mHandle) != 0.0;
        }

        /** Requires Xbox authentication for this login; a plugin can require it, never waive it. */
        void requireAuthentication() const {
            detail::api().eventSetAmount(mHandle, 1.0);
        }

        /** The client port. */
        int32_t port() const {
            return static_cast<int32_t>(detail::api().eventPreviousAmount(mHandle));
        }

        /** The client data the login carried, read only. */
        std::vector<uint8_t> clientData() const {
            uint32_t length = 0;
            const uint8_t *data = detail::api().eventPacketData(mHandle, &length);
            if (data == nullptr)
                return {};
            return std::vector<uint8_t>(data, data + length);
        }

        /** JSON [name, identity, xuid, language, address, skin id, skin image], every field base64. */
        std::string identity() const {
            return detail::text(detail::api().eventData(mHandle));
        }
    };
    /** A player is about to be kicked; cancellable, the reason can change. */
    class PlayerKickEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_KICK;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        std::string reason() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        void setReason(const std::string &reason) const {
            detail::api().eventSetMessage(mHandle, reason.c_str());
        }

        /** True for the idle timer, false for a command, a plugin or a script. */
        bool idle() const {
            return detail::text(detail::api().eventCause(mHandle)) == "idle";
        }
    };

    /** A player is about to attack an entity, before any damage; cancellable. */
    class PlayerItemAttackEntityEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_ITEM_ATTACK_ENTITY;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Entity target() const {
            return Entity(detail::api().eventTarget(mHandle));
        }

        /** A snapshot of the held item. */
        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }
    };

    /** A player started breaking a block. */
    class PlayerStartBreakingBlockEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_START_BREAKING_BLOCK;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        uint32_t face() const {
            return detail::api().eventBlockFace(mHandle);
        }
    };

    /** A player stopped breaking a block before it broke. */
    class PlayerCancelBreakingBlockEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_CANCEL_BREAKING_BLOCK;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        uint32_t face() const {
            return detail::api().eventBlockFace(mHandle);
        }

        /** From 0 to 1. */
        double progress() const {
            return detail::api().eventAmount(mHandle);
        }
    };

    /** A player punched a block. */
    class PlayerHitBlockEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_HIT_BLOCK;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        uint32_t face() const {
            return detail::api().eventBlockFace(mHandle);
        }

        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }
    };

    /** Exhaustion is about to be added to a player; cancellable, the amount can change. */
    class PlayerExhaustEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_EXHAUST;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        double amount() const {
            return detail::api().eventAmount(mHandle);
        }

        void setAmount(double amount) const {
            detail::api().eventSetAmount(mHandle, amount);
        }
    };
}
