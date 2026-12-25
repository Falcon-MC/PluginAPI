#pragma once

#include "falcon/BlockPos.hpp"
#include "falcon/Effects.hpp"
#include "falcon/Events.hpp"
#include "falcon/Item.hpp"
#include "falcon/Player.hpp"

#include <cstdint>
#include <optional>
#include <string>

// what happened, after every cancellable listener: these events cannot be cancelled and nothing written is applied
namespace falcon {
    /** A player broke a block. */
    class BlockBreakAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_BREAK_AFTER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** What stood there. */
        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }

        /** The held item before the break, a snapshot. */
        Item itemBefore() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        /** The held item after the tool took its wear, a snapshot. */
        Item itemAfter() const {
            return Item::borrow(detail::api().eventResult(mHandle));
        }
    };

    /** A player placed a block. */
    class BlockPlaceAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_BLOCK_PLACE_AFTER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }
    };

    /** A chat line went out. */
    class PlayerChatAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_CHAT_AFTER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        std::string message() const {
            return detail::text(detail::api().eventMessage(mHandle));
        }

        /** True for a private message (/tell) or one said in a channel. */
        bool isPrivate() const {
            return detail::api().eventState(mHandle) != 0;
        }

        /** The channel it was said in, empty for the public chat and private messages. */
        std::string channel() const {
            return detail::offers(&FalconServerApi::eventChatChannel)
                           ? detail::text(detail::api().eventChatChannel(mHandle))
                           : std::string();
        }
    };

    /** A player appeared in the world. */
    class PlayerSpawnEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_SPAWN;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** True for the first spawn after joining, false for a respawn. */
        bool initialSpawn() const {
            return detail::api().eventState(mHandle) != 0;
        }
    };

    /** A player finished joining, after the join message. */
    class PlayerJoinAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_JOIN_AFTER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }
    };

    /** A player left. */
    class PlayerLeaveAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_LEAVE_AFTER;

        using Event::Event;

        /** Empty once the player is gone. */
        std::optional<Player> player() const {
            FalconPlayer *player = detail::api().eventPlayer(mHandle);
            if (player == nullptr)
                return std::nullopt;
            return Player(player);
        }

        std::string name() const {
            return detail::text(detail::api().eventCause(mHandle));
        }
    };

    /** A player's game mode changed. */
    class PlayerGameModeChangeAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_GAME_MODE_CHANGE_AFTER;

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

    /** A player took damage. */
    class EntityHurtAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_HURT_AFTER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        double damage() const {
            return detail::api().eventAmount(mHandle);
        }

        /** The death message key of the source. */
        std::string cause() const {
            return detail::text(detail::api().eventCause(mHandle));
        }
    };

    /** A player died. */
    class EntityDieAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_DIE_AFTER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The death message key of the source. */
        std::string cause() const {
            return detail::text(detail::api().eventCause(mHandle));
        }
    };

    /** A player used an item. */
    class PlayerItemUseAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_ITEM_USE_AFTER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The item's identifier. */
        std::string itemId() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }
    };

    /** A player started using an item that takes time. */
    class PlayerItemStartUseEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_ITEM_START_USE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The item's identifier. */
        std::string itemId() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }

        /** In ticks. */
        int32_t useDuration() const {
            return (int32_t) detail::api().eventAmount(mHandle);
        }
    };

    /** A player finished using an item that takes time. */
    class PlayerItemCompleteUseEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_ITEM_COMPLETE_USE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The item's identifier. */
        std::string itemId() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }

        /** In ticks. */
        int32_t useDuration() const {
            return (int32_t) detail::api().eventAmount(mHandle);
        }
    };

    /** An effect was given to a player. */
    class EntityEffectAddAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_EFFECT_ADD_AFTER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** Particles and ambient are not known here and read false. */
        Effect effect() const {
            FalconEffect value{};
            detail::api().eventEffect(mHandle, &value);
            return Effect::from(value);
        }
    };

    /** A player selected another hotbar slot. */
    class PlayerHotbarSlotChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_HOTBAR_SLOT_CHANGE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        int32_t slot() const {
            return (int32_t) detail::api().eventAmount(mHandle);
        }

        int32_t previousSlot() const {
            return (int32_t) detail::api().eventPreviousAmount(mHandle);
        }

        /** The identifier of the item now held. */
        std::string itemId() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }
    };

    /** A player picked an item up. */
    class EntityItemPickupAfterEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_ITEM_PICKUP_AFTER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        /** The item's identifier. */
        std::string itemId() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }

        int32_t count() const {
            return (int32_t) detail::api().eventAmount(mHandle);
        }
    };
}
