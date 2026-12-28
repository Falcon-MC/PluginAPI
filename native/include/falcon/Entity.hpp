#pragma once

#include "falcon/Api.hpp"
#include "falcon/Effects.hpp"
#include "falcon/Item.hpp"
#include "falcon/Vec3.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace falcon {
    class Level;
    class Player;

    enum class EquipmentSlot : uint32_t {
        Mainhand = FALCON_EQUIPMENT_MAINHAND,
        Offhand = FALCON_EQUIPMENT_OFFHAND,
        Head = FALCON_EQUIPMENT_HEAD,
        Chest = FALCON_EQUIPMENT_CHEST,
        Legs = FALCON_EQUIPMENT_LEGS,
        Feet = FALCON_EQUIPMENT_FEET,
        Body = FALCON_EQUIPMENT_BODY
    };

    /** Jumping and Emoting are always false for an entity that is not a player. */
    enum class EntityState : uint32_t {
        Sneaking = FALCON_ENTITY_STATE_SNEAKING,
        Sprinting = FALCON_ENTITY_STATE_SPRINTING,
        Swimming = FALCON_ENTITY_STATE_SWIMMING,
        Gliding = FALCON_ENTITY_STATE_GLIDING,
        OnGround = FALCON_ENTITY_STATE_ON_GROUND,
        InWater = FALCON_ENTITY_STATE_IN_WATER,
        Sleeping = FALCON_ENTITY_STATE_SLEEPING,
        Climbing = FALCON_ENTITY_STATE_CLIMBING,
        Falling = FALCON_ENTITY_STATE_FALLING,
        Jumping = FALCON_ENTITY_STATE_JUMPING,
        Emoting = FALCON_ENTITY_STATE_EMOTING
    };

    class Entity {
    public:
        explicit Entity(FalconEntity *handle) : mHandle(handle) {
        }

        bool valid() const {
            return mHandle != nullptr;
        }

        std::string type() const {
            return detail::text(detail::api().entityType(mHandle));
        }

        uint64_t runtimeId() const {
            return detail::api().entityRuntimeId(mHandle);
        }

        Level level() const;

        Vec3 position() const {
            return Vec3::from(detail::api().entityPosition(mHandle));
        }

        /** Squared distance in the same level. Returns -1 if unavailable. */
        double distanceSquared(const Entity &other) const {
            return detail::offers(&FalconServerApi::entityDistanceSquared)
                   ? detail::api().entityDistanceSquared(mHandle, other.mHandle) : -1.0;
        }

        /** Current collision width in blocks, or 0 if unavailable. */
        float width() const {
            return detail::offers(&FalconServerApi::entityWidth) ? detail::api().entityWidth(mHandle) : 0.0f;
        }

        /** Current collision height in blocks, or 0 if unavailable. */
        float height() const {
            return detail::offers(&FalconServerApi::entityHeight) ? detail::api().entityHeight(mHandle) : 0.0f;
        }

        Vec3 rotation() const {
            return Vec3::from(detail::api().entityRotation(mHandle));
        }

        void teleport(const Vec3 &position) const {
            detail::api().entityTeleport(mHandle, nullptr, position.raw());
        }

        void teleport(const Vec3 &position, const Level &level) const;

        bool teleport(const Vec3 &position, const Level &level, const Vec3 &rotation) const;

        Vec3 motion() const {
            return Vec3::from(detail::api().entityMotion(mHandle));
        }

        void setMotion(const Vec3 &motion) const {
            detail::api().entitySetMotion(mHandle, motion.raw());
        }

        float health() const {
            return detail::api().entityHealth(mHandle);
        }

        float maxHealth() const {
            return detail::api().entityMaxHealth(mHandle);
        }

        void setHealth(float health) const {
            detail::api().entitySetHealth(mHandle, health);
        }

        /** The ticks of immunity the last hit still leaves, to players too; 0 for none or a server that lacks it. */
        int32_t immunityTicks() const {
            const auto &api = detail::api();
            if (api.size < offsetof(FalconServerApi, entityImmunityTicks) + sizeof(api.entityImmunityTicks)
                || api.entityImmunityTicks == nullptr)
                return 0;
            return api.entityImmunityTicks(mHandle);
        }

        /** 0 lets the next hit land in full; ticks given to an entity that was not hit stop nothing. */
        void setImmunityTicks(int32_t ticks) const {
            const auto &api = detail::api();
            if (api.size < offsetof(FalconServerApi, entitySetImmunityTicks) + sizeof(api.entitySetImmunityTicks)
                || api.entitySetImmunityTicks == nullptr)
                return;
            api.entitySetImmunityTicks(mHandle, ticks);
        }

        /**
         * Gives this mob or player a component, such as "minecraft:rideable", over the ones of its definition and saved
         * with it; the others of its kind keep theirs. The json is the component as an entity file of a behavior pack
         * writes it; the same name again replaces it. Only what the server does for packs has an effect. False for
         * another entity, a name without a namespace or a json that is not an object.
         */
        bool setComponent(const std::string &name, const std::string &json = "{}") const {
            return detail::offers(&FalconServerApi::entitySetComponent)
                   && detail::api().entitySetComponent(mHandle, name.c_str(), json.c_str()) != 0;
        }

        /** Takes a component of the definition away from this one alone, such as "minecraft:behavior.panic". */
        bool hideComponent(const std::string &name) const {
            return detail::offers(&FalconServerApi::entitySetComponent)
                   && detail::api().entitySetComponent(mHandle, name.c_str(), nullptr) != 0;
        }

        /** Takes back what setComponent gave or hideComponent hid: the definition's own counts again. */
        bool removeComponent(const std::string &name) const {
            return detail::offers(&FalconServerApi::entityRemoveComponent)
                   && detail::api().entityRemoveComponent(mHandle, name.c_str()) != 0;
        }

        /** Whether a component is active, from the definition or given. */
        bool hasComponent(const std::string &name) const {
            return detail::offers(&FalconServerApi::entityHasComponent)
                   && detail::api().entityHasComponent(mHandle, name.c_str()) != 0;
        }

        /** The json setComponent gave under that name, "null" for a hidden one. */
        std::optional<std::string> ownComponent(const std::string &name) const {
            if (!detail::offers(&FalconServerApi::entityOwnComponent))
                return std::nullopt;
            return detail::optionalText(detail::api().entityOwnComponent(mHandle, name.c_str()));
        }

        /** The names of the components given to this one or hidden from it. */
        std::vector<std::string> ownComponents() const {
            std::vector<std::string> names;
            if (!detail::offers(&FalconServerApi::entityOwnComponentName))
                return names;
            const uint32_t count = detail::api().entityOwnComponentCount(mHandle);
            for (uint32_t index = 0; index < count; ++index)
                names.push_back(detail::text(detail::api().entityOwnComponentName(mHandle, index)));
            return names;
        }

        /** Sets the base maximum health; the current health is lowered to it when above. */
        bool setMaxHealth(float maximum) const {
            return detail::api().entitySetMaxHealth(mHandle, maximum) != 0;
        }

        /** A copy of the stack a dropped item entity holds; empty for any other entity. */
        std::optional<Item> droppedItem() const {
            return Item::adopt(detail::api().itemEntityItem(mHandle));
        }

        /** Ticks before a dropped item can be picked up; 0 for any other entity. */
        int32_t pickupDelay() const {
            return detail::api().itemEntityPickupDelay(mHandle);
        }

        void setPickupDelay(int32_t ticks) const {
            detail::api().itemEntitySetPickupDelay(mHandle, ticks);
        }

        bool isAlive() const {
            return detail::api().entityIsAlive(mHandle) != 0;
        }

        bool damage(float amount, const std::string &cause = "") const {
            return detail::api().entityDamage(mHandle, amount, detail::nullable(cause), nullptr) != 0;
        }

        bool damage(float amount, const std::string &cause, const Entity &attacker) const {
            return detail::api().entityDamage(mHandle, amount, detail::nullable(cause), attacker.mHandle) != 0;
        }

        void kill() const {
            detail::api().entityKill(mHandle);
        }

        void remove() const {
            detail::api().entityRemove(mHandle);
        }

        std::string nameTag() const {
            return detail::text(detail::api().entityNameTag(mHandle));
        }

        void setNameTag(const std::string &nameTag) const {
            detail::api().entitySetNameTag(mHandle, nameTag.c_str());
        }

        bool isOnFire() const {
            return detail::api().entityIsOnFire(mHandle) != 0;
        }

        void setOnFire(uint32_t ticks) const {
            detail::api().entitySetOnFire(mHandle, ticks);
        }

        bool isInvisible() const {
            return detail::api().entityIsInvisible(mHandle) != 0;
        }

        /**
         * Shows an entity of a custom type to clients through the plugin's own packets only: Falcon sends nothing
         * about it, gives it no physics or AI and moves it only when told. False for another type.
         */
        bool setPluginDrawn(bool pluginDrawn) const {
            return detail::api().entitySetPluginDrawn(mHandle, pluginDrawn ? 1 : 0) != 0;
        }

        bool isPluginDrawn() const {
            return detail::api().entityIsPluginDrawn(mHandle) != 0;
        }

        /** The box hits and projectiles aim at, for an entity of a custom type. */
        bool setSize(float width, float height) const {
            return detail::api().entitySetSize(mHandle, width, height) != 0;
        }

        /**
         * Hides the entity from every viewer, its name tag included, until it is made visible again.
         */
        void setInvisible(bool invisible) const {
            detail::api().entitySetInvisible(mHandle, invisible ? 1 : 0);
        }

        void extinguish() const {
            setOnFire(0);
        }

        /**
         * Adds a potion effect for duration ticks, or Effect::INFINITE. A weaker or shorter effect than the one
         * running is refused, as in the game.
         */
        bool addEffect(EffectType type, int32_t duration, int32_t amplifier = 0, bool showParticles = true) const {
            return detail::api().entityAddEffect(mHandle, static_cast<FalconEffectType>(type), duration, amplifier,
                                                 showParticles ? 1 : 0) != 0;
        }

        bool removeEffect(EffectType type) const {
            return detail::api().entityRemoveEffect(mHandle, static_cast<FalconEffectType>(type)) != 0;
        }

        std::optional<Effect> effect(EffectType type) const {
            FalconEffect value{};
            if (detail::api().entityEffect(mHandle, static_cast<FalconEffectType>(type), &value) == 0)
                return std::nullopt;
            return Effect::from(value);
        }

        bool hasEffect(EffectType type) const {
            return effect(type).has_value();
        }

        std::vector<Effect> effects() const {
            std::vector<Effect> result;
            const uint32_t count = detail::api().entityEffectCount(mHandle);
            for (uint32_t index = 0; index < count; ++index) {
                FalconEffect value{};
                if (detail::api().entityEffectAt(mHandle, index, &value) != 0)
                    result.push_back(Effect::from(value));
            }
            return result;
        }

        void clearEffects() const {
            detail::api().entityClearEffects(mHandle);
        }

        /**
         * An attribute by its identifier, such as minecraft:movement or minecraft:health. Only the attributes the
         * entity has are found: attributes() lists them.
         */
        std::optional<Attribute> attribute(const std::string &name) const {
            FalconAttribute value{};
            if (detail::api().entityAttribute(mHandle, name.c_str(), &value) == 0)
                return std::nullopt;
            return Attribute{name, value.value, value.minimum, value.maximum, value.defaultValue};
        }

        std::vector<Attribute> attributes() const {
            std::vector<Attribute> result;
            const uint32_t count = detail::api().entityAttributeCount(mHandle);
            for (uint32_t index = 0; index < count; ++index) {
                const std::string name = detail::text(detail::api().entityAttributeName(mHandle, index));
                std::optional<Attribute> found = attribute(name);
                if (found.has_value())
                    result.push_back(*found);
            }
            return result;
        }

        /** False when the entity has no such attribute or the value is outside its range. */
        bool setAttribute(const std::string &name, float value) const {
            return detail::api().entitySetAttribute(mHandle, name.c_str(), value) != 0;
        }

        /**
         * Text this plugin keeps on the entity or player, saved with it. Keys belong to the plugin: another plugin
         * never sees them. Entities without saved state, such as dropped items, keep nothing.
         */
        std::optional<std::string> data(const std::string &key) const {
            const char *value = detail::api().entityData(detail::plugin(), mHandle, key.c_str());
            if (value == nullptr)
                return std::nullopt;
            return std::string(value);
        }

        bool setData(const std::string &key, const std::string &value) const {
            return detail::api().entitySetData(detail::plugin(), mHandle, key.c_str(), value.c_str()) != 0;
        }

        bool removeData(const std::string &key) const {
            return detail::api().entitySetData(detail::plugin(), mHandle, key.c_str(), nullptr) != 0;
        }

        std::vector<std::string> dataKeys() const {
            std::vector<std::string> keys;
            const uint32_t count = detail::api().entityDataCount(detail::plugin(), mHandle);
            for (uint32_t index = 0; index < count; index++)
                keys.push_back(detail::text(detail::api().entityDataKey(detail::plugin(), mHandle, index)));
            return keys;
        }

        /** What the server would save for this entity, as little-endian NBT; read only. */
        std::vector<uint8_t> nbt() const {
            uint32_t length = 0;
            const uint8_t *data = detail::api().entityNbt(mHandle, &length);
            if (data == nullptr)
                return {};
            return std::vector<uint8_t>(data, data + length);
        }

        /**
         * Loads the entity from little-endian NBT, as the server does from a save, and shows the result to the
         * players who see it. Returns false for data that is not a compound, and for players.
         */
        bool setNbt(const std::vector<uint8_t> &data) const {
            return detail::api().entitySetNbt(mHandle, data.data(), static_cast<uint32_t>(data.size())) != 0;
        }

        /** What a mob wears or holds; nothing for an empty slot or an entity without equipment, players included. */
        std::optional<Item> equipment(EquipmentSlot slot) const {
            const FalconEquipmentSlot raw = static_cast<FalconEquipmentSlot>(slot);
            std::optional<Item> found = Item::adopt(detail::api().entityEquipment(mHandle, raw));
            if (found.has_value() && found->isEmpty())
                return std::nullopt;
            return found;
        }

        bool setEquipment(EquipmentSlot slot, const Item &item) const {
            const FalconEquipmentSlot raw = static_cast<FalconEquipmentSlot>(slot);
            return detail::api().entitySetEquipment(mHandle, raw, item.handle()) != 0;
        }

        bool clearEquipment(EquipmentSlot slot) const {
            return detail::api().entitySetEquipment(mHandle, static_cast<FalconEquipmentSlot>(slot), nullptr) != 0;
        }

        std::optional<Entity> vehicle() const {
            FalconEntity *ridden = detail::api().entityVehicle(mHandle);
            if (ridden == nullptr)
                return std::nullopt;
            return Entity(ridden);
        }

        std::vector<Entity> passengers() const {
            std::vector<Entity> result;
            const uint32_t count = detail::api().entityPassengerCount(mHandle);
            for (uint32_t index = 0; index < count; ++index) {
                FalconEntity *rider = detail::api().entityPassenger(mHandle, index);
                if (rider != nullptr)
                    result.emplace_back(rider);
            }
            return result;
        }

        /** Seats this entity on a vehicle that has a free seat, as when a player mounts it. */
        bool mount(const Entity &vehicle) const {
            return detail::api().entityMount(mHandle, vehicle.mHandle) != 0;
        }

        void dismount() const {
            detail::api().entityDismount(mHandle);
        }

        void ejectPassengers() const {
            detail::api().entityEjectPassengers(mHandle);
        }

        /** The tags of /tag, saved with the entity. */
        std::vector<std::string> tags() const {
            std::vector<std::string> result;
            const uint32_t count = detail::api().entityTagCount(mHandle);
            for (uint32_t index = 0; index < count; ++index)
                result.push_back(detail::text(detail::api().entityTag(mHandle, index)));
            return result;
        }

        bool hasTag(const std::string &tag) const {
            return detail::api().entityHasTag(mHandle, tag.c_str()) != 0;
        }

        bool addTag(const std::string &tag) const {
            return detail::api().entityAddTag(mHandle, tag.c_str()) != 0;
        }

        bool removeTag(const std::string &tag) const {
            return detail::api().entityRemoveTag(mHandle, tag.c_str()) != 0;
        }

        /** The entity a mob is attacking. */
        std::optional<Entity> attackTarget() const {
            FalconEntity *target = detail::api().entityAttackTarget(mHandle);
            if (target == nullptr)
                return std::nullopt;
            return Entity(target);
        }

        /** Makes a mob attack an entity; EntityTargetEvent listeners can refuse it. */
        bool setAttackTarget(const Entity &target) const {
            return detail::api().entitySetAttackTarget(mHandle, target.mHandle) != 0;
        }

        bool clearAttackTarget() const {
            return detail::api().entitySetAttackTarget(mHandle, nullptr) != 0;
        }

        std::optional<Player> asPlayer() const;

        FalconEntity *handle() const {
            return mHandle;
        }

        bool is(EntityState state) const {
            return detail::api().entityState(mHandle, static_cast<FalconEntityState>(state)) == 1;
        }

        /** Fires an event of the entity's definition, such as minecraft:become_angry. */
        bool triggerEvent(const std::string &event) const {
            return detail::api().entityTriggerEvent(mHandle, event.c_str()) != 0;
        }

        /** An entity property as text: a number, "true"/"false" or the enum value. */
        std::optional<std::string> property(const std::string &name) const {
            const char *value = detail::api().entityProperty(mHandle, name.c_str());
            if (value == nullptr)
                return std::nullopt;
            return std::string(value);
        }

        /** The value as property() gives it; false for an unknown property, a wrong type or a value out of bounds. */
        bool setProperty(const std::string &name, const std::string &value) const {
            return detail::api().entitySetProperty(mHandle, name.c_str(), value.c_str()) != 0;
        }

        bool resetProperty(const std::string &name) const {
            return detail::api().entityResetProperty(mHandle, name.c_str()) != 0;
        }

        bool applyImpulse(const Vec3 &impulse) const {
            return detail::api().entityApplyImpulse(mHandle, impulse.raw()) != 0;
        }

        /** x and z push the entity sideways; vertical is the upward speed it ends with. */
        bool applyKnockback(double x, double z, double vertical) const {
            return detail::api().entityApplyKnockback(mHandle, x, z, vertical) != 0;
        }

        /** Turns the entity, a player from its eyes, towards the point. */
        bool lookAt(const Vec3 &target) const {
            return detail::api().entityLookAt(mHandle, target.raw()) != 0;
        }

        bool setRotation(float pitch, float yaw) const {
            return detail::api().entitySetRotation(mHandle, pitch, yaw) != 0;
        }

        /** Plays an animation of the entity's resource pack, such as animation.player.wave. */
        bool playAnimation(const std::string &animation) const {
            return detail::api().entityPlayAnimation(mHandle, animation.c_str()) != 0;
        }

        /** Runs a command as the entity; how many targets it worked on, -1 for a command error. */
        int32_t executeCommand(const std::string &commandLine) const {
            return detail::api().entityExecuteCommand(mHandle, commandLine.c_str());
        }

    private:
        FalconEntity *mHandle;
    };
}

#include "falcon/Level.hpp"
#include "falcon/Player.hpp"

namespace falcon {
    inline Level Entity::level() const {
        return Level(detail::api().entityLevel(mHandle));
    }

    inline void Entity::teleport(const Vec3 &position, const Level &level) const {
        detail::api().entityTeleport(mHandle, level.handle(), position.raw());
    }

    inline bool Entity::teleport(const Vec3 &position, const Level &level, const Vec3 &rotation) const {
        const FalconVec3 facing = rotation.raw();
        return detail::api().entityTeleportWithRotation(mHandle, level.handle(), position.raw(), &facing) != 0;
    }

    inline std::optional<Player> Entity::asPlayer() const {
        FalconPlayer *player = detail::api().entityPlayer(mHandle);
        if (player == nullptr)
            return std::nullopt;
        return Player(player);
    }
}
