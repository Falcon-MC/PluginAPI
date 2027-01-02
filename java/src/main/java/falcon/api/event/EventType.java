package falcon.api.event;

import falcon.api.internal.FalconAbi;
import falcon.api.internal.PluginContext;

import java.lang.foreign.MemorySegment;
import java.util.HashMap;
import java.util.Map;
import java.util.function.BiFunction;

final class EventType<T extends Event> {
    private static final Map<Class<?>, EventType<?>> TYPES = new HashMap<>();

    static {
        register(PlayerJoinEvent.class, FalconAbi.EVENT_PLAYER_JOIN, PlayerJoinEvent::new);
        register(PlayerQuitEvent.class, FalconAbi.EVENT_PLAYER_QUIT, PlayerQuitEvent::new);
        register(PlayerChatEvent.class, FalconAbi.EVENT_PLAYER_CHAT, PlayerChatEvent::new);
        register(BlockBreakEvent.class, FalconAbi.EVENT_BLOCK_BREAK, BlockBreakEvent::new);
        register(BlockPlaceEvent.class, FalconAbi.EVENT_BLOCK_PLACE, BlockPlaceEvent::new);
        register(PlayerInteractBlockEvent.class, FalconAbi.EVENT_PLAYER_INTERACT_BLOCK, PlayerInteractBlockEvent::new);
        register(EntityDamageEvent.class, FalconAbi.EVENT_ENTITY_DAMAGE, EntityDamageEvent::new);
        register(EntityDeathEvent.class, FalconAbi.EVENT_ENTITY_DEATH, EntityDeathEvent::new);
        register(PlayerDeathEvent.class, FalconAbi.EVENT_PLAYER_DEATH, PlayerDeathEvent::new);
        register(PlayerRespawnEvent.class, FalconAbi.EVENT_PLAYER_RESPAWN, PlayerRespawnEvent::new);
        register(PlayerMoveEvent.class, FalconAbi.EVENT_PLAYER_MOVE, PlayerMoveEvent::new);
        register(PlayerDropItemEvent.class, FalconAbi.EVENT_PLAYER_DROP_ITEM, PlayerDropItemEvent::new);
        register(PlayerPickupItemEvent.class, FalconAbi.EVENT_PLAYER_PICKUP_ITEM, PlayerPickupItemEvent::new);
        register(DataPacketReceiveEvent.class, FalconAbi.EVENT_DATA_PACKET_RECEIVE, DataPacketReceiveEvent::new);
        register(DataPacketSendEvent.class, FalconAbi.EVENT_DATA_PACKET_SEND, DataPacketSendEvent::new);
        register(PlayerInteractEntityEvent.class, FalconAbi.EVENT_PLAYER_INTERACT_ENTITY,
                PlayerInteractEntityEvent::new);
        register(InventoryOpenEvent.class, FalconAbi.EVENT_INVENTORY_OPEN, InventoryOpenEvent::new);
        register(InventoryCloseEvent.class, FalconAbi.EVENT_INVENTORY_CLOSE, InventoryCloseEvent::new);
        register(InventoryTransactionEvent.class, FalconAbi.EVENT_INVENTORY_TRANSACTION,
                InventoryTransactionEvent::new);
        register(CraftItemEvent.class, FalconAbi.EVENT_CRAFT_ITEM, CraftItemEvent::new);
        register(PlayerCommandEvent.class, FalconAbi.EVENT_PLAYER_COMMAND, PlayerCommandEvent::new);
        register(ServerCommandEvent.class, FalconAbi.EVENT_SERVER_COMMAND, ServerCommandEvent::new);
        register(ServerTickEvent.class, FalconAbi.EVENT_SERVER_TICK, ServerTickEvent::new);
        register(PlayerGameModeChangeEvent.class, FalconAbi.EVENT_PLAYER_GAME_MODE_CHANGE,
                PlayerGameModeChangeEvent::new);
        register(PlayerChangeDimensionEvent.class, FalconAbi.EVENT_PLAYER_CHANGE_DIMENSION,
                PlayerChangeDimensionEvent::new);
        register(ProjectileHitEvent.class, FalconAbi.EVENT_PROJECTILE_HIT, ProjectileHitEvent::new);
        register(ExplosionEvent.class, FalconAbi.EVENT_EXPLOSION, ExplosionEvent::new);
        register(FireSpreadEvent.class, FalconAbi.EVENT_FIRE_SPREAD, FireSpreadEvent::new);
        register(BlockBurnEvent.class, FalconAbi.EVENT_BLOCK_BURN, BlockBurnEvent::new);
        register(CustomEvent.class, FalconAbi.EVENT_CUSTOM, CustomEvent::new);
        register(PlayerPreLoginEvent.class, FalconAbi.EVENT_PLAYER_PRE_LOGIN, PlayerPreLoginEvent::new);
        register(PlayerToggleSneakEvent.class, FalconAbi.EVENT_PLAYER_TOGGLE_SNEAK, PlayerToggleSneakEvent::new);
        register(PlayerToggleSprintEvent.class, FalconAbi.EVENT_PLAYER_TOGGLE_SPRINT, PlayerToggleSprintEvent::new);
        register(PlayerToggleFlightEvent.class, FalconAbi.EVENT_PLAYER_TOGGLE_FLIGHT, PlayerToggleFlightEvent::new);
        register(PlayerItemHeldEvent.class, FalconAbi.EVENT_PLAYER_ITEM_HELD, PlayerItemHeldEvent::new);
        register(PlayerItemConsumeEvent.class, FalconAbi.EVENT_PLAYER_ITEM_CONSUME, PlayerItemConsumeEvent::new);
        register(PlayerBedEnterEvent.class, FalconAbi.EVENT_PLAYER_BED_ENTER, PlayerBedEnterEvent::new);
        register(PlayerBedLeaveEvent.class, FalconAbi.EVENT_PLAYER_BED_LEAVE, PlayerBedLeaveEvent::new);
        register(PlayerJumpEvent.class, FalconAbi.EVENT_PLAYER_JUMP, PlayerJumpEvent::new);
        register(PlayerFoodChangeEvent.class, FalconAbi.EVENT_PLAYER_FOOD_CHANGE, PlayerFoodChangeEvent::new);
        register(PlayerExperienceChangeEvent.class, FalconAbi.EVENT_PLAYER_EXPERIENCE_CHANGE,
                PlayerExperienceChangeEvent::new);
        register(EntitySpawnEvent.class, FalconAbi.EVENT_ENTITY_SPAWN, EntitySpawnEvent::new);
        register(EntityTransformEvent.class, FalconAbi.EVENT_ENTITY_TRANSFORM, EntityTransformEvent::new);
        register(EntityTargetEvent.class, FalconAbi.EVENT_ENTITY_TARGET, EntityTargetEvent::new);
        register(ProjectileLaunchEvent.class, FalconAbi.EVENT_PROJECTILE_LAUNCH, ProjectileLaunchEvent::new);
        register(BlockGrowEvent.class, FalconAbi.EVENT_BLOCK_GROW, BlockGrowEvent::new);
        register(BlockSpreadEvent.class, FalconAbi.EVENT_BLOCK_SPREAD, BlockSpreadEvent::new);
        register(BlockFormEvent.class, FalconAbi.EVENT_BLOCK_FORM, BlockFormEvent::new);
        register(BlockFadeEvent.class, FalconAbi.EVENT_BLOCK_FADE, BlockFadeEvent::new);
        register(LiquidFlowEvent.class, FalconAbi.EVENT_LIQUID_FLOW, LiquidFlowEvent::new);
        register(PistonExtendEvent.class, FalconAbi.EVENT_PISTON_EXTEND, PistonExtendEvent::new);
        register(PistonRetractEvent.class, FalconAbi.EVENT_PISTON_RETRACT, PistonRetractEvent::new);
        register(RedstoneChangeEvent.class, FalconAbi.EVENT_REDSTONE_CHANGE, RedstoneChangeEvent::new);
        register(SignChangeEvent.class, FalconAbi.EVENT_SIGN_CHANGE, SignChangeEvent::new);
        register(LeavesDecayEvent.class, FalconAbi.EVENT_LEAVES_DECAY, LeavesDecayEvent::new);
        register(WeatherChangeEvent.class, FalconAbi.EVENT_WEATHER_CHANGE, WeatherChangeEvent::new);
        register(ThunderChangeEvent.class, FalconAbi.EVENT_THUNDER_CHANGE, ThunderChangeEvent::new);
        register(ChunkLoadEvent.class, FalconAbi.EVENT_CHUNK_LOAD, ChunkLoadEvent::new);
        register(ChunkUnloadEvent.class, FalconAbi.EVENT_CHUNK_UNLOAD, ChunkUnloadEvent::new);
        register(FurnaceSmeltEvent.class, FalconAbi.EVENT_FURNACE_SMELT, FurnaceSmeltEvent::new);
        register(FurnaceBurnEvent.class, FalconAbi.EVENT_FURNACE_BURN, FurnaceBurnEvent::new);
        register(ItemEnchantEvent.class, FalconAbi.EVENT_ITEM_ENCHANT, ItemEnchantEvent::new);
        register(ItemDamageEvent.class, FalconAbi.EVENT_ITEM_DAMAGE, ItemDamageEvent::new);
        register(ItemBreakEvent.class, FalconAbi.EVENT_ITEM_BREAK, ItemBreakEvent::new);
        register(WorldLoadEvent.class, FalconAbi.EVENT_WORLD_LOAD, WorldLoadEvent::new);
        register(WorldUnloadEvent.class, FalconAbi.EVENT_WORLD_UNLOAD, WorldUnloadEvent::new);
        register(PlayerChangeWorldEvent.class, FalconAbi.EVENT_PLAYER_CHANGE_WORLD, PlayerChangeWorldEvent::new);
        register(ConnectionOpenEvent.class, FalconAbi.EVENT_CONNECTION_OPEN, ConnectionOpenEvent::new);
        register(PlayerFormResponseEvent.class, FalconAbi.EVENT_PLAYER_FORM_RESPONSE, PlayerFormResponseEvent::new);
        register(PlayerTeleportEvent.class, FalconAbi.EVENT_PLAYER_TELEPORT, PlayerTeleportEvent::new);
        register(PlayerItemUseEvent.class, FalconAbi.EVENT_PLAYER_ITEM_USE, PlayerItemUseEvent::new);
        register(PlayerBucketFillEvent.class, FalconAbi.EVENT_PLAYER_BUCKET_FILL, PlayerBucketFillEvent::new);
        register(PlayerBucketEmptyEvent.class, FalconAbi.EVENT_PLAYER_BUCKET_EMPTY, PlayerBucketEmptyEvent::new);
        register(PlayerFishEvent.class, FalconAbi.EVENT_PLAYER_FISH, PlayerFishEvent::new);
        register(PlayerArmorChangeEvent.class, FalconAbi.EVENT_PLAYER_ARMOR_CHANGE, PlayerArmorChangeEvent::new);
        register(PlayerEmoteEvent.class, FalconAbi.EVENT_PLAYER_EMOTE, PlayerEmoteEvent::new);
        register(EntityEffectAddEvent.class, FalconAbi.EVENT_ENTITY_EFFECT_ADD, EntityEffectAddEvent::new);
        register(EntityHealEvent.class, FalconAbi.EVENT_ENTITY_HEAL, EntityHealEvent::new);
        register(EntityBreedEvent.class, FalconAbi.EVENT_ENTITY_BREED, EntityBreedEvent::new);
        register(EntityTameEvent.class, FalconAbi.EVENT_ENTITY_TAME, EntityTameEvent::new);
        register(EntityMountEvent.class, FalconAbi.EVENT_ENTITY_MOUNT, EntityMountEvent::new);
        register(EntityDismountEvent.class, FalconAbi.EVENT_ENTITY_DISMOUNT, EntityDismountEvent::new);
        register(EntityTeleportEvent.class, FalconAbi.EVENT_ENTITY_TELEPORT, EntityTeleportEvent::new);
        register(HopperTransferEvent.class, FalconAbi.EVENT_HOPPER_TRANSFER, HopperTransferEvent::new);
        register(BlockDispenseEvent.class, FalconAbi.EVENT_BLOCK_DISPENSE, BlockDispenseEvent::new);
        register(BrewEvent.class, FalconAbi.EVENT_BREW, BrewEvent::new);
        register(AnvilUseEvent.class, FalconAbi.EVENT_ANVIL_USE, AnvilUseEvent::new);
        register(ItemSpawnEvent.class, FalconAbi.EVENT_ITEM_SPAWN, ItemSpawnEvent::new);
        register(PortalCreateEvent.class, FalconAbi.EVENT_PORTAL_CREATE, PortalCreateEvent::new);
        register(WorldSaveEvent.class, FalconAbi.EVENT_WORLD_SAVE, WorldSaveEvent::new);
        register(BlockDeathEvent.class, FalconAbi.EVENT_BLOCK_DEATH, BlockDeathEvent::new);
        register(BlockPreExplodeEvent.class, FalconAbi.EVENT_BLOCK_PRE_EXPLODE, BlockPreExplodeEvent::new);
        register(BlockTeleportEvent.class, FalconAbi.EVENT_BLOCK_TELEPORT, BlockTeleportEvent::new);
        register(BlockUpdateEvent.class, FalconAbi.EVENT_BLOCK_UPDATE, BlockUpdateEvent::new);
        register(BrewingFuelUseEvent.class, FalconAbi.EVENT_BREWING_FUEL_USE, BrewingFuelUseEvent::new);
        register(CampfireCookEvent.class, FalconAbi.EVENT_CAMPFIRE_COOK, CampfireCookEvent::new);
        register(ChestPairEvent.class, FalconAbi.EVENT_CHEST_PAIR, ChestPairEvent::new);
        register(FarmlandHydrationChangeEvent.class, FalconAbi.EVENT_FARMLAND_HYDRATION_CHANGE,
                FarmlandHydrationChangeEvent::new);
        register(PressurePlateUpdateEvent.class, FalconAbi.EVENT_PRESSURE_PLATE_UPDATE, PressurePlateUpdateEvent::new);
        register(StructureGrowEvent.class, FalconAbi.EVENT_STRUCTURE_GROW, StructureGrowEvent::new);
        register(ChunkPopulateEvent.class, FalconAbi.EVENT_CHUNK_POPULATE, ChunkPopulateEvent::new);
        register(SpawnChangeEvent.class, FalconAbi.EVENT_SPAWN_CHANGE, SpawnChangeEvent::new);
        register(WorldDifficultyChangeEvent.class, FalconAbi.EVENT_WORLD_DIFFICULTY_CHANGE,
                WorldDifficultyChangeEvent::new);
        register(WorldInitEvent.class, FalconAbi.EVENT_WORLD_INIT, WorldInitEvent::new);
        register(EntityBlockChangeEvent.class, FalconAbi.EVENT_ENTITY_BLOCK_CHANGE, EntityBlockChangeEvent::new);
        register(EntityFrostWalkerEvent.class, FalconAbi.EVENT_ENTITY_FROST_WALKER, EntityFrostWalkerEvent::new);
        register(EntityTrampleFarmlandEvent.class, FalconAbi.EVENT_ENTITY_TRAMPLE_FARMLAND,
                EntityTrampleFarmlandEvent::new);
        register(AreaEffectCloudApplyEvent.class, FalconAbi.EVENT_AREA_EFFECT_CLOUD_APPLY,
                AreaEffectCloudApplyEvent::new);
        register(BrewItemEvent.class, FalconAbi.EVENT_BREW_ITEM, BrewItemEvent::new);
        register(UpdateNotifyEvent.class, FalconAbi.EVENT_UPDATE_NOTIFY, UpdateNotifyEvent::new);
        register(WorldSoundEvent.class, FalconAbi.EVENT_WORLD_SOUND, WorldSoundEvent::new);
        register(WorldParticleEvent.class, FalconAbi.EVENT_WORLD_PARTICLE, WorldParticleEvent::new);
        register(PlayerBlockPickEvent.class, FalconAbi.EVENT_PLAYER_BLOCK_PICK, PlayerBlockPickEvent::new);
        register(PlayerChangeSkinEvent.class, FalconAbi.EVENT_PLAYER_CHANGE_SKIN, PlayerChangeSkinEvent::new);
        register(PlayerCreationEvent.class, FalconAbi.EVENT_PLAYER_CREATION, PlayerCreationEvent::new);
        register(PlayerDataPrepareEvent.class, FalconAbi.EVENT_PLAYER_DATA_PREPARE, PlayerDataPrepareEvent::new);
        register(PlayerDataSaveEvent.class, FalconAbi.EVENT_PLAYER_DATA_SAVE, PlayerDataSaveEvent::new);
        register(PlayerDuplicateLoginEvent.class, FalconAbi.EVENT_PLAYER_DUPLICATE_LOGIN,
                PlayerDuplicateLoginEvent::new);
        register(PlayerEditBookEvent.class, FalconAbi.EVENT_PLAYER_EDIT_BOOK, PlayerEditBookEvent::new);
        register(PlayerEnchantingOptionsEvent.class, FalconAbi.EVENT_PLAYER_ENCHANTING_OPTIONS,
                PlayerEnchantingOptionsEvent::new);
        register(PlayerEntityPickEvent.class, FalconAbi.EVENT_PLAYER_ENTITY_PICK, PlayerEntityPickEvent::new);
        register(PlayerMissSwingEvent.class, FalconAbi.EVENT_PLAYER_MISS_SWING, PlayerMissSwingEvent::new);
        register(PlayerPostChunkSendEvent.class, FalconAbi.EVENT_PLAYER_POST_CHUNK_SEND, PlayerPostChunkSendEvent::new);
        register(PlayerResourcePackOfferEvent.class, FalconAbi.EVENT_PLAYER_RESOURCE_PACK_OFFER,
                PlayerResourcePackOfferEvent::new);
        register(PlayerRespawnAnchorUseEvent.class, FalconAbi.EVENT_PLAYER_RESPAWN_ANCHOR_USE,
                PlayerRespawnAnchorUseEvent::new);
        register(PlayerToggleGlideEvent.class, FalconAbi.EVENT_PLAYER_TOGGLE_GLIDE, PlayerToggleGlideEvent::new);
        register(PlayerToggleSwimEvent.class, FalconAbi.EVENT_PLAYER_TOGGLE_SWIM, PlayerToggleSwimEvent::new);
        register(PlayerViewDistanceChangeEvent.class, FalconAbi.EVENT_PLAYER_VIEW_DISTANCE_CHANGE,
                PlayerViewDistanceChangeEvent::new);
        register(EntityCombustByBlockEvent.class, FalconAbi.EVENT_ENTITY_COMBUST_BY_BLOCK,
                EntityCombustByBlockEvent::new);
        register(EntityCombustByEntityEvent.class, FalconAbi.EVENT_ENTITY_COMBUST_BY_ENTITY,
                EntityCombustByEntityEvent::new);
        register(EntityPreExplodeEvent.class, FalconAbi.EVENT_ENTITY_PRE_EXPLODE, EntityPreExplodeEvent::new);
        register(EntityShootBowEvent.class, FalconAbi.EVENT_ENTITY_SHOOT_BOW, EntityShootBowEvent::new);
        register(ItemDespawnEvent.class, FalconAbi.EVENT_ITEM_DESPAWN, ItemDespawnEvent::new);
        register(ItemMergeEvent.class, FalconAbi.EVENT_ITEM_MERGE, ItemMergeEvent::new);
        register(PlayerLoginAttemptEvent.class, FalconAbi.EVENT_PLAYER_LOGIN_ATTEMPT, PlayerLoginAttemptEvent::new);
        register(BlockBreakAfterEvent.class, FalconAbi.EVENT_BLOCK_BREAK_AFTER, BlockBreakAfterEvent::new);
        register(BlockPlaceAfterEvent.class, FalconAbi.EVENT_BLOCK_PLACE_AFTER, BlockPlaceAfterEvent::new);
        register(PlayerChatAfterEvent.class, FalconAbi.EVENT_PLAYER_CHAT_AFTER, PlayerChatAfterEvent::new);
        register(PlayerSpawnEvent.class, FalconAbi.EVENT_PLAYER_SPAWN, PlayerSpawnEvent::new);
        register(PlayerJoinAfterEvent.class, FalconAbi.EVENT_PLAYER_JOIN_AFTER, PlayerJoinAfterEvent::new);
        register(PlayerLeaveAfterEvent.class, FalconAbi.EVENT_PLAYER_LEAVE_AFTER, PlayerLeaveAfterEvent::new);
        register(PlayerGameModeChangeAfterEvent.class, FalconAbi.EVENT_PLAYER_GAME_MODE_CHANGE_AFTER,
                PlayerGameModeChangeAfterEvent::new);
        register(EntityHurtAfterEvent.class, FalconAbi.EVENT_ENTITY_HURT_AFTER, EntityHurtAfterEvent::new);
        register(EntityDieAfterEvent.class, FalconAbi.EVENT_ENTITY_DIE_AFTER, EntityDieAfterEvent::new);
        register(PlayerItemUseAfterEvent.class, FalconAbi.EVENT_PLAYER_ITEM_USE_AFTER, PlayerItemUseAfterEvent::new);
        register(PlayerItemStartUseEvent.class, FalconAbi.EVENT_PLAYER_ITEM_START_USE, PlayerItemStartUseEvent::new);
        register(PlayerItemCompleteUseEvent.class, FalconAbi.EVENT_PLAYER_ITEM_COMPLETE_USE,
                PlayerItemCompleteUseEvent::new);
        register(EntityEffectAddAfterEvent.class, FalconAbi.EVENT_ENTITY_EFFECT_ADD_AFTER,
                EntityEffectAddAfterEvent::new);
        register(PlayerHotbarSlotChangeEvent.class, FalconAbi.EVENT_PLAYER_HOTBAR_SLOT_CHANGE,
                PlayerHotbarSlotChangeEvent::new);
        register(EntityItemPickupAfterEvent.class, FalconAbi.EVENT_ENTITY_ITEM_PICKUP_AFTER,
                EntityItemPickupAfterEvent::new);
        register(PluginEnableEvent.class, FalconAbi.EVENT_PLUGIN_ENABLE, PluginEnableEvent::new);
        register(PluginDisableEvent.class, FalconAbi.EVENT_PLUGIN_DISABLE, PluginDisableEvent::new);
        register(ServerStartedEvent.class, FalconAbi.EVENT_SERVER_STARTED, ServerStartedEvent::new);
        register(ServerStoppingEvent.class, FalconAbi.EVENT_SERVER_STOPPING, ServerStoppingEvent::new);
        register(PlayerKickEvent.class, FalconAbi.EVENT_PLAYER_KICK, PlayerKickEvent::new);
        register(EntityRemoveEvent.class, FalconAbi.EVENT_ENTITY_REMOVE, EntityRemoveEvent::new);
        register(GameRuleChangeEvent.class, FalconAbi.EVENT_GAMERULE_CHANGE, GameRuleChangeEvent::new);
        register(ButtonPushEvent.class, FalconAbi.EVENT_BUTTON_PUSH, ButtonPushEvent::new);
        register(LeverActionEvent.class, FalconAbi.EVENT_LEVER_ACTION, LeverActionEvent::new);
        register(TripWireTripEvent.class, FalconAbi.EVENT_TRIPWIRE_TRIP, TripWireTripEvent::new);
        register(TargetBlockHitEvent.class, FalconAbi.EVENT_TARGET_BLOCK_HIT, TargetBlockHitEvent::new);
        register(PlayerStartBreakingBlockEvent.class, FalconAbi.EVENT_PLAYER_START_BREAKING_BLOCK,
                PlayerStartBreakingBlockEvent::new);
        register(PlayerCancelBreakingBlockEvent.class, FalconAbi.EVENT_PLAYER_CANCEL_BREAKING_BLOCK,
                PlayerCancelBreakingBlockEvent::new);
        register(PlayerHitEntityEvent.class, FalconAbi.EVENT_ENTITY_HIT_ENTITY, PlayerHitEntityEvent::new);
        register(PlayerHitBlockEvent.class, FalconAbi.EVENT_ENTITY_HIT_BLOCK, PlayerHitBlockEvent::new);
        register(PlayerItemAttackEntityEvent.class, FalconAbi.EVENT_PLAYER_ITEM_ATTACK_ENTITY,
                PlayerItemAttackEntityEvent::new);
        register(PlayerExhaustEvent.class, FalconAbi.EVENT_PLAYER_EXHAUST, PlayerExhaustEvent::new);
    }

    private final int mId;
    private final BiFunction<PluginContext, MemorySegment, T> mFactory;

    private EventType(int id, BiFunction<PluginContext, MemorySegment, T> factory) {
        mId = id;
        mFactory = factory;
    }

    private static <T extends Event> void register(Class<T> type, int id,
                                                   BiFunction<PluginContext, MemorySegment, T> factory) {
        TYPES.put(type, new EventType<>(id, factory));
    }

    @SuppressWarnings("unchecked")
    static <T extends Event> EventType<T> of(Class<T> type) {
        EventType<?> eventType = TYPES.get(type);
        if (eventType == null) {
            throw new IllegalArgumentException(type.getName() + " is not an event the server fires");
        }
        return (EventType<T>) eventType;
    }

    int id() {
        return mId;
    }

    T create(PluginContext context, MemorySegment handle) {
        return mFactory.apply(context, handle);
    }
}
