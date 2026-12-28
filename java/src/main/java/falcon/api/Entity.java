package falcon.api;

import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.NativeApi;
import falcon.api.internal.PluginContext;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.util.ArrayList;
import java.util.List;
import java.util.Optional;

public final class Entity {
    private final PluginContext mContext;
    private final MemorySegment mHandle;

    public Entity(PluginContext context, MemorySegment handle) {
        mContext = context;
        mHandle = handle == null ? MemorySegment.NULL : handle;
    }

    public boolean valid() {
        return !Interop.isNull(mHandle);
    }

    public String type() {
        return Interop.string(api().entityType(mHandle));
    }

    public long runtimeId() {
        return api().entityRuntimeId(mHandle);
    }

    public Level level() {
        return new Level(mContext, api().entityLevel(mHandle));
    }

    public Vec3 position() {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.vec3(api().entityPosition(arena, mHandle));
        }
    }

    /** Squared distance in the same level. Returns -1 if unavailable. */
    public double distanceSquared(Entity other) {
        return other == null ? -1.0 : api().entityDistanceSquared(mHandle, other.mHandle);
    }

    /** Current collision width in blocks, or 0 if unavailable. */
    public float width() {
        return api().entityWidth(mHandle);
    }

    /** Current collision height in blocks, or 0 if unavailable. */
    public float height() {
        return api().entityHeight(mHandle);
    }

    public Vec3 rotation() {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.vec3(api().entityRotation(arena, mHandle));
        }
    }

    public void teleport(Vec3 position) {
        try (Arena arena = Arena.ofConfined()) {
            api().entityTeleport(mHandle, MemorySegment.NULL, Interop.vec3(arena, position));
        }
    }

    public void teleport(Vec3 position, Level level) {
        try (Arena arena = Arena.ofConfined()) {
            api().entityTeleport(mHandle, level.handle(), Interop.vec3(arena, position));
        }
    }

    /** Teleports and turns: rotation is pitch, yaw and head yaw. False when cancelled or unable to move. */
    public boolean teleport(Vec3 position, Level level, Vec3 rotation) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityTeleportWithRotation(mHandle, level.handle(), Interop.vec3(arena, position),
                    Interop.vec3(arena, rotation)) != 0;
        }
    }

    /** A copy of the stack a dropped item entity holds; empty for any other entity. */
    public Optional<Item> droppedItem() {
        return Item.adopt(api().itemEntityItem(mHandle));
    }

    /** Ticks before a dropped item can be picked up; 0 for any other entity. */
    public int pickupDelay() {
        return api().itemEntityPickupDelay(mHandle);
    }

    public void setPickupDelay(int ticks) {
        api().itemEntitySetPickupDelay(mHandle, ticks);
    }

    public Vec3 motion() {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.vec3(api().entityMotion(arena, mHandle));
        }
    }

    public void setMotion(Vec3 motion) {
        try (Arena arena = Arena.ofConfined()) {
            api().entitySetMotion(mHandle, Interop.vec3(arena, motion));
        }
    }

    public float health() {
        return api().entityHealth(mHandle);
    }

    public float maxHealth() {
        return api().entityMaxHealth(mHandle);
    }

    public void setHealth(float health) {
        api().entitySetHealth(mHandle, health);
    }

    /** The ticks of immunity the last hit still leaves, to players too; 0 for none. */
    public int immunityTicks() {
        return api().entityImmunityTicks(mHandle);
    }

    /** 0 lets the next hit land in full; ticks given to an entity that was not hit stop nothing. */
    public void setImmunityTicks(int ticks) {
        api().entitySetImmunityTicks(mHandle, ticks);
    }

    /** A component without settings, see {@link #setComponent(String, String)}. */
    public boolean setComponent(String name) {
        return setComponent(name, "{}");
    }

    /**
     * Gives this mob or player a component, such as {@code minecraft:rideable}, over the ones of its definition and
     * saved with it; the others of its kind keep theirs. The json is the component as an entity file of a behavior pack
     * writes it; the same name again replaces it. Only what the server does for packs has an effect. False for another
     * entity, a name without a namespace or a json that is not an object.
     */
    public boolean setComponent(String name, String json) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entitySetComponent(mHandle, Interop.text(arena, name), Interop.text(arena, json)) != 0;
        }
    }

    /** Takes a component of the definition away from this one alone, such as {@code minecraft:behavior.panic}. */
    public boolean hideComponent(String name) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entitySetComponent(mHandle, Interop.text(arena, name), MemorySegment.NULL) != 0;
        }
    }

    /** Takes back what setComponent gave or hideComponent hid: the definition's own counts again. */
    public boolean removeComponent(String name) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityRemoveComponent(mHandle, Interop.text(arena, name)) != 0;
        }
    }

    /** Whether a component is active, from the definition or given. */
    public boolean hasComponent(String name) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityHasComponent(mHandle, Interop.text(arena, name)) != 0;
        }
    }

    /** The json setComponent gave under that name, {@code null} as text for a hidden one. */
    public Optional<String> ownComponent(String name) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment json = api().entityOwnComponent(mHandle, Interop.text(arena, name));
            return Interop.isNull(json) ? Optional.empty() : Optional.of(Interop.string(json));
        }
    }

    /** The names of the components given to this one or hidden from it. */
    public List<String> ownComponents() {
        int count = api().entityOwnComponentCount(mHandle);
        List<String> names = new ArrayList<>(count);
        for (int index = 0; index < count; index++) {
            names.add(Interop.string(api().entityOwnComponentName(mHandle, index)));
        }
        return names;
    }

    public boolean isAlive() {
        return api().entityIsAlive(mHandle) != 0;
    }

    public boolean damage(float amount) {
        return damage(amount, "");
    }

    public boolean damage(float amount, String cause) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityDamage(mHandle, amount, Interop.nullableText(arena, cause), MemorySegment.NULL) != 0;
        }
    }

    public boolean damage(float amount, String cause, Entity attacker) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityDamage(mHandle, amount, Interop.nullableText(arena, cause), attacker.mHandle) != 0;
        }
    }

    public void kill() {
        api().entityKill(mHandle);
    }

    public void remove() {
        api().entityRemove(mHandle);
    }

    public String nameTag() {
        return Interop.string(api().entityNameTag(mHandle));
    }

    public void setNameTag(String nameTag) {
        try (Arena arena = Arena.ofConfined()) {
            api().entitySetNameTag(mHandle, Interop.text(arena, nameTag));
        }
    }

    public boolean isOnFire() {
        return api().entityIsOnFire(mHandle) != 0;
    }

    public void setOnFire(int ticks) {
        api().entitySetOnFire(mHandle, ticks);
    }

    public boolean isInvisible() {
        return api().entityIsInvisible(mHandle) != 0;
    }

    /**
     * Hides the entity from every viewer, its name tag included, until it is made visible again.
     */
    public void setInvisible(boolean invisible) {
        api().entitySetInvisible(mHandle, invisible ? 1 : 0);
    }

    public void extinguish() {
        setOnFire(0);
    }

    public boolean addEffect(EffectType type, int duration) {
        return addEffect(type, duration, 0, true);
    }

    /**
     * Adds a potion effect for duration ticks, or {@link Effect#INFINITE}. A weaker or shorter effect than the one
     * running is refused, as in the game.
     */
    public boolean addEffect(EffectType type, int duration, int amplifier, boolean showParticles) {
        return api().entityAddEffect(mHandle, type.value(), duration, amplifier, showParticles ? 1 : 0) != 0;
    }

    public boolean removeEffect(EffectType type) {
        return api().entityRemoveEffect(mHandle, type.value()) != 0;
    }

    public Optional<Effect> effect(EffectType type) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment out = arena.allocate(FalconAbi.Effect.LAYOUT);
            if (api().entityEffect(mHandle, type.value(), out) == 0) {
                return Optional.empty();
            }
            return Optional.of(Effect.read(out));
        }
    }

    public boolean hasEffect(EffectType type) {
        return effect(type).isPresent();
    }

    public List<Effect> effects() {
        int count = api().entityEffectCount(mHandle);
        List<Effect> result = new ArrayList<>(Math.max(count, 0));
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment out = arena.allocate(FalconAbi.Effect.LAYOUT);
            for (int index = 0; index < count; index++) {
                if (api().entityEffectAt(mHandle, index, out) != 0) {
                    result.add(Effect.read(out));
                }
            }
        }
        return result;
    }

    public void clearEffects() {
        api().entityClearEffects(mHandle);
    }

    /**
     * An attribute by its identifier, such as minecraft:movement or minecraft:health. Only the attributes the entity
     * has are found: {@link #attributes()} lists them.
     */
    public Optional<Attribute> attribute(String name) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment out = arena.allocate(FalconAbi.Attribute.LAYOUT);
            if (api().entityAttribute(mHandle, Interop.text(arena, name), out) == 0) {
                return Optional.empty();
            }
            return Optional.of(Attribute.read(name, out));
        }
    }

    public List<Attribute> attributes() {
        int count = api().entityAttributeCount(mHandle);
        List<Attribute> result = new ArrayList<>(Math.max(count, 0));
        for (int index = 0; index < count; index++) {
            attribute(Interop.string(api().entityAttributeName(mHandle, index))).ifPresent(result::add);
        }
        return result;
    }

    /**
     * Returns false when the entity has no such attribute or the value is outside its range.
     */
    public boolean setAttribute(String name, float value) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entitySetAttribute(mHandle, Interop.text(arena, name), value) != 0;
        }
    }

    /**
     * What the server would save for this entity, as little-endian NBT; read only.
     */
    public byte[] nbt() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment length = arena.allocate(ValueLayout.JAVA_INT);
            MemorySegment data = api().entityNbt(mHandle, length);
            int size = length.get(ValueLayout.JAVA_INT, 0);
            if (Interop.isNull(data) || size <= 0) {
                return new byte[0];
            }
            return data.reinterpret(size).toArray(ValueLayout.JAVA_BYTE);
        }
    }

    /**
     * Loads the entity from little-endian NBT, as the server does from a save, and shows the result to the players
     * who see it. Returns false for data that is not a compound, and for players.
     */
    public boolean setNbt(byte[] data) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment bytes = data.length == 0 ? MemorySegment.NULL : arena.allocateFrom(ValueLayout.JAVA_BYTE,
                    data);
            return api().entitySetNbt(mHandle, bytes, data.length) != 0;
        }
    }

    /**
     * What a mob wears or holds; empty for an empty slot or an entity without equipment, players included.
     */
    public Optional<Item> equipment(EquipmentSlot slot) {
        return Item.adoptFilled(api().entityEquipment(mHandle, slot.value()));
    }

    public boolean setEquipment(EquipmentSlot slot, Item item) {
        return api().entitySetEquipment(mHandle, slot.value(), item.handle()) != 0;
    }

    public boolean clearEquipment(EquipmentSlot slot) {
        return api().entitySetEquipment(mHandle, slot.value(), MemorySegment.NULL) != 0;
    }

    public Optional<Entity> vehicle() {
        return optional(api().entityVehicle(mHandle));
    }

    public List<Entity> passengers() {
        int count = api().entityPassengerCount(mHandle);
        List<Entity> result = new ArrayList<>(Math.max(count, 0));
        for (int index = 0; index < count; index++) {
            optional(api().entityPassenger(mHandle, index)).ifPresent(result::add);
        }
        return result;
    }

    /**
     * Seats this entity on a vehicle that has a free seat, as when a player mounts it.
     */
    public boolean mount(Entity vehicle) {
        return api().entityMount(mHandle, vehicle.mHandle) != 0;
    }

    public void dismount() {
        api().entityDismount(mHandle);
    }

    public void ejectPassengers() {
        api().entityEjectPassengers(mHandle);
    }

    /**
     * The tags of /tag, saved with the entity.
     */
    public List<String> tags() {
        int count = api().entityTagCount(mHandle);
        List<String> result = new ArrayList<>(Math.max(count, 0));
        for (int index = 0; index < count; index++) {
            result.add(Interop.string(api().entityTag(mHandle, index)));
        }
        return result;
    }

    public boolean hasTag(String tag) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityHasTag(mHandle, Interop.text(arena, tag)) != 0;
        }
    }

    public boolean addTag(String tag) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityAddTag(mHandle, Interop.text(arena, tag)) != 0;
        }
    }

    public boolean removeTag(String tag) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityRemoveTag(mHandle, Interop.text(arena, tag)) != 0;
        }
    }

    /**
     * The entity a mob is attacking.
     */
    public Optional<Entity> attackTarget() {
        return optional(api().entityAttackTarget(mHandle));
    }

    /**
     * Makes a mob attack an entity; EntityTargetEvent listeners can refuse it.
     */
    public boolean setAttackTarget(Entity target) {
        return api().entitySetAttackTarget(mHandle, target.mHandle) != 0;
    }

    public boolean clearAttackTarget() {
        return api().entitySetAttackTarget(mHandle, MemorySegment.NULL) != 0;
    }

    private Optional<Entity> optional(MemorySegment entity) {
        return Interop.isNull(entity) ? Optional.empty() : Optional.of(new Entity(mContext, entity));
    }

    public Optional<Player> asPlayer() {
        MemorySegment player = api().entityPlayer(mHandle);
        if (Interop.isNull(player)) {
            return Optional.empty();
        }
        return Optional.of(new Player(mContext, player));
    }

    public boolean setPluginDrawn(boolean drawn) {
        return api().entitySetPluginDrawn(mHandle, drawn ? 1 : 0) != 0;
    }

    public boolean isPluginDrawn() {
        return api().entityIsPluginDrawn(mHandle) != 0;
    }

    /** Sets the hit box of a custom entity. */
    public boolean setSize(float width, float height) {
        return api().entitySetSize(mHandle, width, height) != 0;
    }

    public boolean setMaxHealth(float maximum) {
        return api().entitySetMaxHealth(mHandle, maximum) != 0;
    }

    public boolean is(EntityState state) {
        return api().entityState(mHandle, state.value()) == 1;
    }

    /** Fires an event of the entity's definition, such as minecraft:become_angry. */
    public boolean triggerEvent(String event) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityTriggerEvent(mHandle, Interop.text(arena, event)) != 0;
        }
    }

    /** An entity property as text: a number, "true"/"false" or the enum value. */
    public Optional<String> property(String name) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment value = api().entityProperty(mHandle, Interop.text(arena, name));
            return Interop.isNull(value) ? Optional.empty() : Optional.of(Interop.string(value));
        }
    }

    /** The value as {@link #property} gives it; false for an unknown property, a wrong type or out of bounds. */
    public boolean setProperty(String name, String value) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entitySetProperty(mHandle, Interop.text(arena, name), Interop.text(arena, value)) != 0;
        }
    }

    public boolean resetProperty(String name) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityResetProperty(mHandle, Interop.text(arena, name)) != 0;
        }
    }

    public boolean applyImpulse(Vec3 impulse) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityApplyImpulse(mHandle, Interop.vec3(arena, impulse)) != 0;
        }
    }

    /** x and z push the entity sideways; vertical is the upward speed it ends with. */
    public boolean applyKnockback(double x, double z, double vertical) {
        return api().entityApplyKnockback(mHandle, x, z, vertical) != 0;
    }

    /** Turns the entity, a player from its eyes, towards the point. */
    public boolean lookAt(Vec3 target) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityLookAt(mHandle, Interop.vec3(arena, target)) != 0;
        }
    }

    public boolean setRotation(float pitch, float yaw) {
        return api().entitySetRotation(mHandle, pitch, yaw) != 0;
    }

    /** Plays an animation of the entity's resource pack, such as animation.player.wave. */
    public boolean playAnimation(String animation) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityPlayAnimation(mHandle, Interop.text(arena, animation)) != 0;
        }
    }

    /** Runs a command as the entity; how many targets it worked on, -1 for a command error. */
    public int executeCommand(String commandLine) {
        try (Arena arena = Arena.ofConfined()) {
            return api().entityExecuteCommand(mHandle, Interop.text(arena, commandLine));
        }
    }

    public MemorySegment handle() {
        return mHandle;
    }

    @Override
    public boolean equals(Object other) {
        return other instanceof Entity entity && entity.mHandle.address() == mHandle.address();
    }

    @Override
    public int hashCode() {
        return Long.hashCode(mHandle.address());
    }

    private static NativeApi api() {
        return Interop.api();
    }
}
