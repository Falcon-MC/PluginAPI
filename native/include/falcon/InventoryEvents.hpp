#pragma once

#include "falcon/BlockPos.hpp"
#include "falcon/Events.hpp"
#include "falcon/Item.hpp"
#include "falcon/Level.hpp"
#include "falcon/Player.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace falcon {
    class InventoryOpenEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_INVENTORY_OPEN;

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

        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }
    };

    class InventoryCloseEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_INVENTORY_CLOSE;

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

        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }
    };

    class InventoryTransactionEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_INVENTORY_TRANSACTION;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        std::string action() const {
            return detail::text(detail::api().eventCause(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        uint32_t count() const {
            return (uint32_t) detail::api().eventAmount(mHandle);
        }

        std::string sourceContainer() const {
            return detail::text(detail::api().eventSourceContainer(mHandle));
        }

        int32_t sourceSlot() const {
            return detail::api().eventSourceSlot(mHandle);
        }

        std::string destinationContainer() const {
            return detail::text(detail::api().eventDestinationContainer(mHandle));
        }

        int32_t destinationSlot() const {
            return detail::api().eventDestinationSlot(mHandle);
        }

        /** JSON [[action, source container, source slot, destination container, destination slot, count], ...].
         * The first event of a multi-action request carries the list. Later events carry []. A single action carries
         * an empty string. */
        std::string actions() const {
            return detail::text(detail::api().eventData(mHandle));
        }
    };

    class CraftItemEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_CRAFT_ITEM;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Item result() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        uint32_t times() const {
            return (uint32_t) detail::api().eventAmount(mHandle);
        }

        int32_t recipeId() const {
            return static_cast<int32_t>(detail::api().eventPreviousAmount(mHandle));
        }

        /** Input stacks borrowed for the duration of the event. */
        std::vector<Item> inputs() const {
            const uint32_t count = detail::api().eventDropCount(mHandle);
            std::vector<Item> items;
            items.reserve(count);
            for (uint32_t index = 0; index < count; ++index)
                items.push_back(Item::borrow(detail::api().eventDropAt(mHandle, index)));
            return items;
        }

        /** JSON [grid width, recipe width (0 for shapeless), [[slot, count per repetition], ...]]. */
        std::string grid() const {
            return detail::text(detail::api().eventData(mHandle));
        }
    };

    class FurnaceSmeltEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_FURNACE_SMELT;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        Item source() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        Item result() const {
            return Item::borrow(detail::api().eventResult(mHandle));
        }

        void setResult(const Item &result) const {
            detail::api().eventSetResult(mHandle, result.handle());
        }
    };

    class FurnaceBurnEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_FURNACE_BURN;

        using Event::Event;

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        Item fuel() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        int32_t burnTime() const {
            return (int32_t) detail::api().eventAmount(mHandle);
        }

        void setBurnTime(int32_t ticks) const {
            detail::api().eventSetAmount(mHandle, (double) ticks);
        }
    };

    class ItemEnchantEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ITEM_ENCHANT;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        int32_t levelCost() const {
            return (int32_t) detail::api().eventAmount(mHandle);
        }

        /** The proposed item for inspection during the event. */
        Item result() const {
            return Item::borrow(detail::api().eventResult(mHandle));
        }

        void setResult(const Item &result) const {
            detail::api().eventSetResult(mHandle, result.handle());
        }

        int32_t requiredLevel() const {
            return static_cast<int32_t>(detail::api().eventPreviousAmount(mHandle));
        }
    };

    class ItemDamageEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ITEM_DAMAGE;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        int32_t damage() const {
            return (int32_t) detail::api().eventAmount(mHandle);
        }

        void setDamage(int32_t damage) const {
            detail::api().eventSetAmount(mHandle, (double) damage);
        }
    };

    class ItemBreakEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ITEM_BREAK;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Item item() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }
    };
}
