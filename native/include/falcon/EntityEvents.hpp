#pragma once

#include "falcon/Drops.hpp"
#include "falcon/Effects.hpp"
#include "falcon/Entity.hpp"
#include "falcon/Events.hpp"
#include "falcon/Level.hpp"
#include "falcon/Player.hpp"
#include "falcon/Vec3.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <string>

namespace falcon {
    class PlayerInteractEntityEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_PLAYER_INTERACT_ENTITY;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }
    };

    class EntityDamageEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_DAMAGE;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        std::optional<Entity> attacker() const {
            FalconEntity *source = detail::api().eventAttacker(mHandle);
            if (source == nullptr)
                return std::nullopt;
            return Entity(source);
        }

        /** What hit directly, such as the arrow the attacker shot; empty when the server knows none. */
        std::optional<Entity> directSource() const {
            FalconEntity *source = detail::api().eventTarget(mHandle);
            if (source == nullptr)
                return std::nullopt;
            return Entity(source);
        }

        double amount() const {
            return detail::api().eventAmount(mHandle);
        }

        void setAmount(double amount) const {
            detail::api().eventSetAmount(mHandle, amount);
        }

        std::string cause() const {
            return detail::text(detail::api().eventCause(mHandle));
        }

        /** The push the hit gives, horizontal then vertical; empty for damage that pushes nothing. */
        std::optional<std::pair<float, float>> knockback() const {
            float horizontal = 0.0f, vertical = 0.0f;
            if (detail::api().eventKnockback(mHandle, &horizontal, &vertical) == 0)
                return std::nullopt;
            return std::make_pair(horizontal, vertical);
        }

        void setKnockback(float horizontal, float vertical) const {
            detail::api().eventSetKnockback(mHandle, horizontal, vertical);
        }

        /**
         * For how many ticks this hit leaves its target immune, 10 by default; while immune only a hit stronger than
         * the last one lands, for the difference. -1 when the server lacks it.
         */
        int32_t immunityTicks() const {
            const auto &api = detail::api();
            if (api.size < offsetof(FalconServerApi, eventImmunityTicks) + sizeof(api.eventImmunityTicks)
                || api.eventImmunityTicks == nullptr)
                return -1;
            return api.eventImmunityTicks(mHandle);
        }

        /** 0 leaves no immunity: the next hit lands in full. */
        void setImmunityTicks(int32_t ticks) const {
            const auto &api = detail::api();
            if (api.size < offsetof(FalconServerApi, eventSetImmunityTicks) + sizeof(api.eventSetImmunityTicks)
                || api.eventSetImmunityTicks == nullptr)
                return;
            api.eventSetImmunityTicks(mHandle, ticks);
        }
    };

    /** Fires as a mob dies, before its loot and experience drop. */
    class EntityDeathEvent : public DropsEvent {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_DEATH;

        using DropsEvent::DropsEvent;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        /** The entity that dealt the fatal damage, when known. */
        std::optional<Entity> attacker() const {
            FalconEntity *source = detail::api().eventAttacker(mHandle);
            if (source == nullptr)
                return std::nullopt;
            return Entity(source);
        }
    };

    class EntitySpawnEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_SPAWN;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        Vec3 position() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }
    };

    class EntityTransformEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_TRANSFORM;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        Entity result() const {
            return Entity(detail::api().eventTarget(mHandle));
        }
    };

    class EntityTargetEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_TARGET;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        std::optional<Entity> target() const {
            FalconEntity *target = detail::api().eventTarget(mHandle);
            if (target == nullptr)
                return std::nullopt;
            return Entity(target);
        }
    };

    /** An entity or player gets a potion effect; cancellable. */
    class EntityEffectAddEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_EFFECT_ADD;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        Effect effect() const {
            FalconEffect value{};
            detail::api().eventEffect(mHandle, &value);
            return Effect::from(value);
        }
    };

    /** An entity or player regains health; cancellable, the amount can change. */
    class EntityHealEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_HEAL;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        double amount() const {
            return detail::api().eventAmount(mHandle);
        }

        void setAmount(double value) const {
            detail::api().eventSetAmount(mHandle, value);
        }

        std::string cause() const {
            return detail::text(detail::api().eventCause(mHandle));
        }
    };

    /** Two mobs in love make a baby; cancellable. */
    class EntityBreedEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_BREED;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        std::optional<Entity> partner() const {
            FalconEntity *entity = detail::api().eventTarget(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }

        std::string babyType() const {
            return detail::text(detail::api().eventCause(mHandle));
        }
    };

    /** A mob is tamed; cancellable. */
    class EntityTameEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_TAME;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        std::optional<Entity> tamer() const {
            FalconEntity *entity = detail::api().eventTarget(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }
    };

    /** An entity or player gets on a vehicle; cancellable. */
    class EntityMountEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_MOUNT;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        std::optional<Entity> vehicle() const {
            FalconEntity *entity = detail::api().eventTarget(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }
    };

    /** An entity or player gets off a vehicle; not cancellable. */
    class EntityDismountEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_DISMOUNT;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        std::optional<Entity> vehicle() const {
            FalconEntity *entity = detail::api().eventTarget(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }
    };

    /** An entity other than a player is moved by an end gateway, a pet following its owner or a plugin; cancellable. */
    class EntityTeleportEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_TELEPORT;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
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

    /** An entity changes a block, such as an enderman taking one or a falling block landing. */
    class EntityBlockChangeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_BLOCK_CHANGE;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        /** The block it leaves there. */
        std::string blockName() const {
            return detail::text(detail::api().eventBlockName(mHandle));
        }

        /** The block it leaves as JSON, {"name": ..., "states": {...}}. */
        std::string newBlock() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        /** Replaces the block it leaves; JSON the server cannot read cancels the change. */
        void setNewBlock(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** Frost walker freezes the liquid around a player. */
    class EntityFrostWalkerEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_FROST_WALKER;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos center() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }

        int32_t radius() const {
            return static_cast<int32_t>(detail::api().eventAmount(mHandle));
        }

        /** A negative radius cancels it; capped at 64. */
        void setRadius(int32_t value) const {
            detail::api().eventSetAmount(mHandle, static_cast<double>(value));
        }

        /** JSON {"liquid": the block it freezes, "target": the block it becomes}. */
        std::string blocks() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        /** Changes both blocks; JSON the server cannot read cancels it. */
        void setBlocks(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** An entity tramples farmland back into dirt. */
    class EntityTrampleFarmlandEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_TRAMPLE_FARMLAND;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }
    };

    /** A lingering cloud applies its effects. */
    class AreaEffectCloudApplyEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_AREA_EFFECT_CLOUD_APPLY;

        using Event::Event;

        Entity cloud() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        /**
         * JSON {"entities": [runtime ids], "effects": [[id, duration, amplifier, particles, ambient], ...], "age",
         * "maxAge", "radius", "radiusChangeOnUse", "radiusChangePerTick", "reapplicationDelay"}.
         */
        std::string details() const {
            return detail::text(detail::api().eventData(mHandle));
        }

        /** Only "effects" is read back. */
        void setDetails(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** An entity catches fire from a block. */
    class EntityCombustByBlockEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_COMBUST_BY_BLOCK;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        /** How long it burns. */
        double seconds() const {
            return detail::api().eventAmount(mHandle);
        }

        /** 0 or less cancels it. */
        void setSeconds(double value) const {
            detail::api().eventSetAmount(mHandle, value);
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        /** The burning block. */
        BlockPos position() const {
            return BlockPos::from(detail::api().eventBlockPosition(mHandle));
        }
    };

    /** An entity catches fire from an entity. */
    class EntityCombustByEntityEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_COMBUST_BY_ENTITY;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        /** How long it burns. */
        double seconds() const {
            return detail::api().eventAmount(mHandle);
        }

        /** 0 or less cancels it. */
        void setSeconds(double value) const {
            detail::api().eventSetAmount(mHandle, value);
        }

        /** The entity that set it on fire. */
        std::optional<Entity> source() const {
            FalconEntity *entity = detail::api().eventAttacker(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }
    };

    /** An entity is about to explode, such as a creeper or a TNT. */
    class EntityPreExplodeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_PRE_EXPLODE;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        Vec3 position() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }

        double radius() const {
            return detail::api().eventAmount(mHandle);
        }

        /** 0 or less cancels the explosion; capped at 128. */
        void setRadius(double value) const {
            detail::api().eventSetAmount(mHandle, value);
        }

        bool breaksBlocks() const {
            return detail::api().eventState(mHandle) != 0;
        }

        /** From 0 to 1. */
        double fireChance() const {
            return detail::api().eventPreviousAmount(mHandle);
        }

        /** Changes the explosion: JSON {"breakBlocks": bool, "fireChance": 0 to 1}, either key optional. */
        void setOptions(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** A player shoots a bow or a crossbow. */
    class EntityShootBowEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_SHOOT_BOW;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        /** The projectile about to fly. */
        std::optional<Entity> projectile() const {
            FalconEntity *entity = detail::api().eventTarget(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }

        /** A copy of the weapon. */
        Item bow() const {
            return Item::borrow(detail::api().eventItem(mHandle));
        }

        double force() const {
            return detail::api().eventAmount(mHandle);
        }

        /** A negative force cancels it; capped at 128. */
        void setForce(double value) const {
            detail::api().eventSetAmount(mHandle, value);
        }

        /** The runtime id, in decimal, of an entity shot in place of the projectile. */
        void setReplacement(const std::string &json) const {
            detail::api().eventSetData(mHandle, json.c_str());
        }
    };

    /** A dropped item is about to despawn. */
    class ItemDespawnEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ITEM_DESPAWN;

        using Event::Event;

        /** The dropped item entity. */
        Entity item() const {
            return Entity(detail::api().eventEntity(mHandle));
        }
    };

    /** A dropped item merges into another. */
    class ItemMergeEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ITEM_MERGE;

        using Event::Event;

        /** The item that disappears. */
        Entity item() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        /** The item that grows. */
        std::optional<Entity> into() const {
            FalconEntity *entity = detail::api().eventTarget(mHandle);
            if (entity == nullptr)
                return std::nullopt;
            return Entity(entity);
        }
    };
    /** An entity is about to leave the world: removed, despawned or unloaded with its chunk. */
    class EntityRemoveEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_REMOVE;

        using Event::Event;

        Entity entity() const {
            return Entity(detail::api().eventEntity(mHandle));
        }

        Level level() const {
            return Level(detail::api().eventLevel(mHandle));
        }

        Vec3 position() const {
            return Vec3::from(detail::api().eventPosition(mHandle));
        }
    };

    /** A player hit an entity, whether or not it took damage. */
    class PlayerHitEntityEvent : public Event {
    public:
        static constexpr FalconEventType TYPE = FALCON_EVENT_ENTITY_HIT_ENTITY;

        using Event::Event;

        Player player() const {
            return Player(detail::api().eventPlayer(mHandle));
        }

        Entity target() const {
            return Entity(detail::api().eventTarget(mHandle));
        }
    };
}
