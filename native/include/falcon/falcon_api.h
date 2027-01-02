#ifndef FALCON_API_H
#define FALCON_API_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(_WIN32)
#define FALCON_EXPORT __declspec(dllexport)
#else
#define FALCON_EXPORT __attribute__((visibility("default")))
#endif

#define FALCON_API_VERSION_MAJOR 1
#define FALCON_API_VERSION_MINOR 2
#define FALCON_API_VERSION_PATCH 0
#define FALCON_PLUGIN_ENTRY_NAME "falcon_plugin_entry"

/*
 * Rules that hold for the whole table.
 *
 * Versions. A patch release appends functions to FalconServerApi and never moves one; a minor release may add
 * fields or types. The table reports only its major and minor version: compare FalconServerApi.size with the
 * size you were built for before calling a function appended after 1.0.0, or require that size at load time.
 *
 * Threads. Every function runs on the server thread: in plugin callbacks, events, commands, tasks and the done
 * callback of runAsync. The work callback of runAsync runs on one worker thread shared by every plugin and may
 * only use plugin data: no player, entity, level, item, event or command function there. A world generator's
 * handler runs on the chunk threads, several at once, under the same limits. The functions marked
 * "Main thread" below say it again where a mistake is easy.
 *
 * Strings. A returned const char * is borrowed. Unless a function says otherwise it lives in a ring of 32 slots
 * per thread: copy it before 32 more string-returning calls. Strings passed in are copied during the call.
 *
 * Items. A FalconItem returned by itemCreate, itemCopy, the inventory, container, window, equipment and dropped
 * item getters is owned: free it with itemDestroy. Items given by eventItem, eventResult, eventDropAt and the
 * custom item handlers are borrowed: they belong to the server and stop being valid when the handler returns;
 * never pass them to itemDestroy. Functions that take an item copy it.
 *
 * Players, entities and levels. These handles are valid during the callback that gave them. A player or an
 * entity can be gone by the next tick: keep its runtime id (entityRuntimeId) and look it up with serverEntity.
 * A level stays valid while its world is loaded.
 *
 * Events. Handlers run from FALCON_PRIORITY_LOWEST to FALCON_PRIORITY_MONITOR, in subscription order within a
 * priority. A MONITOR handler sees the final values: every setter does nothing there. A setter that does not
 * apply to the event being handled does nothing. Events fired from inside a handler nest at most 8 deep.
 * eventPlayer, eventEntity and the other accessors return NULL, 0 or "" when the event carries no such value.
 * Some accessors carry another meaning in some events:
 *   eventAmount / eventPreviousAmount: the new and old value of what changes (damage, heal, food, experience,
 *     redstone power, moisture, view distance, difficulty), a radius or a force for explosions, frost walker
 *     and bows, seconds of fire for ENTITY_COMBUST_*, the client port for PLAYER_PRE_LOGIN, PLAYER_CREATION and
 *     PLAYER_DUPLICATE_LOGIN, the action of PLAYER_EDIT_BOOK, 1 to set the spawn and 0 to explode for
 *     PLAYER_RESPAWN_ANCHOR_USE, a fire chance as the previous amount of ENTITY_PRE_EXPLODE; for
 *     PLAYER_LOGIN_ATTEMPT the previous amount is the client port and an amount set to 1 requires
 *     authentication;
 *   eventState: the new state of a toggle, weather or chunk generation, "pushing" for HOPPER_TRANSFER, the
 *     front side for SIGN_CHANGE, the same account for PLAYER_DUPLICATE_LOGIN, required packs for
 *     PLAYER_RESOURCE_PACK_OFFER, authentication for PLAYER_LOGIN_ATTEMPT, whether blocks break for
 *     ENTITY_PRE_EXPLODE;
 *   eventChunkX / eventChunkZ: the pages of PLAYER_EDIT_BOOK;
 *   eventTo: the other chest of CHEST_PAIR, the destination of BLOCK_TELEPORT; eventFrom: the previous spawn of
 *     SPAWN_CHANGE;
 *   eventData / eventSetData: a JSON description the handler may rewrite for the events added after
 *     FALCON_EVENT_PORTAL_CREATE that change blocks, skins, effects, options or recipients; the language
 *     bindings name and document each one.
 *
 * Registration. Custom blocks and entities register during load (the entry function or onLoad); custom items
 * until the end of onEnable. Commands, events, tasks, services and permissions register at any time and end
 * when the plugin is disabled.
 */

typedef struct FalconPlugin FalconPlugin;
typedef struct FalconPlayer FalconPlayer;
typedef struct FalconEvent FalconEvent;
typedef struct FalconCommandSender FalconCommandSender;
typedef struct FalconEntity FalconEntity;
typedef struct FalconLevel FalconLevel;
typedef struct FalconItem FalconItem;

typedef struct FalconVec3 {
    double x;
    double y;
    double z;
} FalconVec3;

typedef struct FalconBlockPos {
    int32_t x;
    int32_t y;
    int32_t z;
} FalconBlockPos;

typedef uint32_t FalconEventType;
/* PLAYER_JOIN fires before the join message goes out and PLAYER_QUIT before the leave message: eventMessage and
   eventSetMessage read and replace it, "" sends none. PLAYER_QUIT's eventCause is why the player left. */
#define FALCON_EVENT_PLAYER_JOIN 1u
#define FALCON_EVENT_PLAYER_QUIT 2u
#define FALCON_EVENT_PLAYER_CHAT 3u
#define FALCON_EVENT_BLOCK_BREAK 4u
#define FALCON_EVENT_BLOCK_PLACE 5u
#define FALCON_EVENT_PLAYER_INTERACT_BLOCK 6u
#define FALCON_EVENT_ENTITY_DAMAGE 7u
/* ENTITY_DEATH: eventAttacker is whoever dealt the fatal damage, a mob or a player; NULL for the environment */
#define FALCON_EVENT_ENTITY_DEATH 8u
#define FALCON_EVENT_PLAYER_DEATH 9u
#define FALCON_EVENT_PLAYER_RESPAWN 10u
#define FALCON_EVENT_PLAYER_MOVE 11u
#define FALCON_EVENT_PLAYER_DROP_ITEM 12u
#define FALCON_EVENT_PLAYER_PICKUP_ITEM 13u
#define FALCON_EVENT_DATA_PACKET_RECEIVE 14u
#define FALCON_EVENT_DATA_PACKET_SEND 15u
#define FALCON_EVENT_PLAYER_INTERACT_ENTITY 16u
#define FALCON_EVENT_INVENTORY_OPEN 17u
#define FALCON_EVENT_INVENTORY_CLOSE 18u
#define FALCON_EVENT_INVENTORY_TRANSACTION 19u
#define FALCON_EVENT_CRAFT_ITEM 20u
#define FALCON_EVENT_PLAYER_COMMAND 21u
#define FALCON_EVENT_SERVER_COMMAND 22u
#define FALCON_EVENT_SERVER_TICK 23u
#define FALCON_EVENT_PLAYER_GAME_MODE_CHANGE 24u
#define FALCON_EVENT_PLAYER_CHANGE_DIMENSION 25u
/* PROJECTILE_HIT: eventAttacker is the entity that shot it, a mob or a player */
#define FALCON_EVENT_PROJECTILE_HIT 26u
#define FALCON_EVENT_EXPLOSION 27u
#define FALCON_EVENT_FIRE_SPREAD 28u
#define FALCON_EVENT_BLOCK_BURN 29u
#define FALCON_EVENT_CUSTOM 30u
/* PLAYER_PRE_LOGIN is the login after authentication, the ban list, the allow list and the player limit: the
   player's name, XUID and client data are known; cancelling refuses the login with eventMessage as the reason */
#define FALCON_EVENT_PLAYER_PRE_LOGIN 31u
#define FALCON_EVENT_PLAYER_TOGGLE_SNEAK 32u
#define FALCON_EVENT_PLAYER_TOGGLE_SPRINT 33u
#define FALCON_EVENT_PLAYER_TOGGLE_FLIGHT 34u
#define FALCON_EVENT_PLAYER_ITEM_HELD 35u
#define FALCON_EVENT_PLAYER_ITEM_CONSUME 36u
#define FALCON_EVENT_PLAYER_BED_ENTER 37u
#define FALCON_EVENT_PLAYER_BED_LEAVE 38u
#define FALCON_EVENT_PLAYER_JUMP 39u
#define FALCON_EVENT_PLAYER_FOOD_CHANGE 40u
#define FALCON_EVENT_PLAYER_EXPERIENCE_CHANGE 41u
#define FALCON_EVENT_ENTITY_SPAWN 42u
#define FALCON_EVENT_ENTITY_TRANSFORM 43u
#define FALCON_EVENT_ENTITY_TARGET 44u
#define FALCON_EVENT_PROJECTILE_LAUNCH 45u
#define FALCON_EVENT_BLOCK_GROW 46u
#define FALCON_EVENT_BLOCK_SPREAD 47u
#define FALCON_EVENT_BLOCK_FORM 48u
#define FALCON_EVENT_BLOCK_FADE 49u
#define FALCON_EVENT_LIQUID_FLOW 50u
#define FALCON_EVENT_PISTON_EXTEND 51u
#define FALCON_EVENT_PISTON_RETRACT 52u
#define FALCON_EVENT_REDSTONE_CHANGE 53u
#define FALCON_EVENT_SIGN_CHANGE 54u
#define FALCON_EVENT_LEAVES_DECAY 55u
#define FALCON_EVENT_WEATHER_CHANGE 56u
#define FALCON_EVENT_THUNDER_CHANGE 57u
#define FALCON_EVENT_CHUNK_LOAD 58u
#define FALCON_EVENT_CHUNK_UNLOAD 59u
#define FALCON_EVENT_FURNACE_SMELT 60u
#define FALCON_EVENT_FURNACE_BURN 61u
#define FALCON_EVENT_ITEM_ENCHANT 62u
#define FALCON_EVENT_ITEM_DAMAGE 63u
#define FALCON_EVENT_ITEM_BREAK 64u
#define FALCON_EVENT_WORLD_LOAD 65u
#define FALCON_EVENT_WORLD_UNLOAD 66u
#define FALCON_EVENT_PLAYER_CHANGE_WORLD 67u
#define FALCON_EVENT_CONNECTION_OPEN 68u
#define FALCON_EVENT_PLAYER_FORM_RESPONSE 69u
#define FALCON_EVENT_PLAYER_TELEPORT 70u
#define FALCON_EVENT_PLAYER_ITEM_USE 71u
#define FALCON_EVENT_PLAYER_BUCKET_FILL 72u
#define FALCON_EVENT_PLAYER_BUCKET_EMPTY 73u
#define FALCON_EVENT_PLAYER_FISH 74u
#define FALCON_EVENT_PLAYER_ARMOR_CHANGE 75u
#define FALCON_EVENT_PLAYER_EMOTE 76u
#define FALCON_EVENT_ENTITY_EFFECT_ADD 77u
#define FALCON_EVENT_ENTITY_HEAL 78u
#define FALCON_EVENT_ENTITY_BREED 79u
#define FALCON_EVENT_ENTITY_TAME 80u
#define FALCON_EVENT_ENTITY_MOUNT 81u
#define FALCON_EVENT_ENTITY_DISMOUNT 82u
#define FALCON_EVENT_ENTITY_TELEPORT 83u
#define FALCON_EVENT_HOPPER_TRANSFER 84u
#define FALCON_EVENT_BLOCK_DISPENSE 85u
#define FALCON_EVENT_BREW 86u
#define FALCON_EVENT_ANVIL_USE 87u
#define FALCON_EVENT_ITEM_SPAWN 88u
#define FALCON_EVENT_PORTAL_CREATE 89u
/* WORLD_SAVE fires as a save starts, before anything is written: what a handler changes is saved with it */
#define FALCON_EVENT_WORLD_SAVE 90u
#define FALCON_EVENT_BLOCK_DEATH 91u
/* BLOCK_PRE_EXPLODE: eventAmount the radius (128 at most); eventData starts as {"breaks":bool,"fire":chance} and
   is read back */
#define FALCON_EVENT_BLOCK_PRE_EXPLODE 92u
#define FALCON_EVENT_BLOCK_TELEPORT 93u
#define FALCON_EVENT_BLOCK_UPDATE 94u
#define FALCON_EVENT_BREWING_FUEL_USE 95u
#define FALCON_EVENT_CAMPFIRE_COOK 96u
#define FALCON_EVENT_CHEST_PAIR 97u
#define FALCON_EVENT_FARMLAND_HYDRATION_CHANGE 98u
#define FALCON_EVENT_PRESSURE_PLATE_UPDATE 99u
#define FALCON_EVENT_STRUCTURE_GROW 100u
#define FALCON_EVENT_CHUNK_POPULATE 101u
/* SPAWN_CHANGE: eventFrom the previous world spawn, eventTo the new one */
#define FALCON_EVENT_SPAWN_CHANGE 102u
/* WORLD_DIFFICULTY_CHANGE fires once per change: the difficulty is server-wide, eventLevel is the default world's
   overworld */
#define FALCON_EVENT_WORLD_DIFFICULTY_CHANGE 103u
#define FALCON_EVENT_WORLD_INIT 104u
#define FALCON_EVENT_ENTITY_BLOCK_CHANGE 105u
#define FALCON_EVENT_ENTITY_FROST_WALKER 106u
#define FALCON_EVENT_ENTITY_TRAMPLE_FARMLAND 107u
#define FALCON_EVENT_AREA_EFFECT_CLOUD_APPLY 108u
#define FALCON_EVENT_BREW_ITEM 110u
#define FALCON_EVENT_UPDATE_NOTIFY 111u
#define FALCON_EVENT_WORLD_SOUND 112u
#define FALCON_EVENT_WORLD_PARTICLE 113u
#define FALCON_EVENT_PLAYER_BLOCK_PICK 116u
#define FALCON_EVENT_PLAYER_CHANGE_SKIN 117u
#define FALCON_EVENT_PLAYER_CREATION 118u
#define FALCON_EVENT_PLAYER_DATA_SAVE 119u
#define FALCON_EVENT_PLAYER_DUPLICATE_LOGIN 120u
#define FALCON_EVENT_PLAYER_EDIT_BOOK 121u
#define FALCON_EVENT_PLAYER_ENCHANTING_OPTIONS 122u
#define FALCON_EVENT_PLAYER_ENTITY_PICK 123u
#define FALCON_EVENT_PLAYER_MISS_SWING 124u
#define FALCON_EVENT_PLAYER_POST_CHUNK_SEND 125u
#define FALCON_EVENT_PLAYER_RESOURCE_PACK_OFFER 126u
#define FALCON_EVENT_PLAYER_RESPAWN_ANCHOR_USE 127u
#define FALCON_EVENT_PLAYER_TOGGLE_GLIDE 128u
#define FALCON_EVENT_PLAYER_TOGGLE_SWIM 129u
#define FALCON_EVENT_PLAYER_VIEW_DISTANCE_CHANGE 130u
#define FALCON_EVENT_ENTITY_COMBUST_BY_BLOCK 131u
#define FALCON_EVENT_ENTITY_COMBUST_BY_ENTITY 132u
/* ENTITY_PRE_EXPLODE: eventAmount the size (128 at most); eventData starts as
   {"breakBlocks":bool,"fireChance":chance} and is read back */
#define FALCON_EVENT_ENTITY_PRE_EXPLODE 133u
/* ENTITY_SHOOT_BOW: eventData starts as the projectile's runtime id; another entity's runtime id shoots that one in
   its place */
#define FALCON_EVENT_ENTITY_SHOOT_BOW 134u
#define FALCON_EVENT_ITEM_DESPAWN 135u
#define FALCON_EVENT_ITEM_MERGE 136u
#define FALCON_EVENT_PLAYER_LOGIN_ATTEMPT 137u
/* Outcome events: they fire once the action happened, after every cancellable listener, so none of them can be
   cancelled and nothing written in them is applied. */
/* a player broke a block: eventBlockPosition, eventBlockName (what stood there), eventItem the held item before the
   break and eventResult after its wear, both snapshots */
#define FALCON_EVENT_BLOCK_BREAK_AFTER 138u
/* a player placed a block: eventBlockPosition, eventBlockName */
#define FALCON_EVENT_BLOCK_PLACE_AFTER 139u
/* a chat line went out: eventMessage; eventState is 1 for a private message (/tell), 0 for the public chat */
#define FALCON_EVENT_PLAYER_CHAT_AFTER 140u
/* a player appeared in the world: eventState is 1 for the first spawn after joining, 0 for a respawn */
#define FALCON_EVENT_PLAYER_SPAWN 141u
/* a player finished joining, after the join message went out */
#define FALCON_EVENT_PLAYER_JOIN_AFTER 142u
/* a player left: eventCause is their name; eventPlayer is NULL once the player is gone */
#define FALCON_EVENT_PLAYER_LEAVE_AFTER 143u
/* a player's game mode changed: eventGameMode, eventPreviousGameMode */
#define FALCON_EVENT_PLAYER_GAME_MODE_CHANGE_AFTER 144u
/* a player took damage: eventAmount the damage dealt, eventCause the death message key of the source */
#define FALCON_EVENT_ENTITY_HURT_AFTER 145u
/* a player died: eventCause the death message key of the source */
#define FALCON_EVENT_ENTITY_DIE_AFTER 146u
/* a player used an item: eventBlockName is the item's identifier */
#define FALCON_EVENT_PLAYER_ITEM_USE_AFTER 147u
/* a player started or finished using an item that takes time (food, bows, shields...): eventBlockName is the
   item's identifier, eventAmount the use duration in ticks */
#define FALCON_EVENT_PLAYER_ITEM_START_USE 148u
#define FALCON_EVENT_PLAYER_ITEM_COMPLETE_USE 149u
/* an effect was given to a player: eventEffect */
#define FALCON_EVENT_ENTITY_EFFECT_ADD_AFTER 150u
/* a player selected another hotbar slot: eventAmount the new slot, eventPreviousAmount the old one, eventBlockName
   the identifier of the item now held */
#define FALCON_EVENT_PLAYER_HOTBAR_SLOT_CHANGE 151u
/* a player picked an item up: eventBlockName the item's identifier, eventAmount the count */
#define FALCON_EVENT_ENTITY_ITEM_PICKUP_AFTER 152u
/* a plugin was enabled or disabled (not fired to the plugin itself): eventCause its name, eventData its version */
#define FALCON_EVENT_PLUGIN_ENABLE 153u
#define FALCON_EVENT_PLUGIN_DISABLE 154u
/* the server listens and the startup worlds and scripts are loaded */
#define FALCON_EVENT_SERVER_STARTED 155u
/* the server is stopping, before plugins are disabled */
#define FALCON_EVENT_SERVER_STOPPING 156u
/* Cancellable: a player is about to be kicked by a command, a plugin, a script or the idle timer. eventMessage
   reads and replaces the reason; eventCause is "kick" or "idle". Disconnects for bad packets or exploits never
   fire it. */
#define FALCON_EVENT_PLAYER_KICK 157u
/* an entity is about to leave the world (removed, despawned or unloaded with its chunk): eventEntity, eventLevel */
#define FALCON_EVENT_ENTITY_REMOVE 158u
/* Cancellable: a game rule is about to change in a world: eventCause the rule's name, eventData the new value as
   text, eventWorldName and eventLevel the world's */
#define FALCON_EVENT_GAMERULE_CHANGE 159u
/* a button was pushed: eventLevel, eventBlockPosition, eventEntity what pushed it (NULL for a projectile or a
   command), eventPlayer when a player did */
#define FALCON_EVENT_BUTTON_PUSH 160u
/* a player flipped a lever: eventLevel, eventBlockPosition, eventState whether it is now powered */
#define FALCON_EVENT_LEVER_ACTION 161u
/* a tripwire was tripped or released: eventLevel, eventBlockPosition, eventState whether it is now powered */
#define FALCON_EVENT_TRIPWIRE_TRIP 162u
/* a projectile hit a target block: eventLevel, eventBlockPosition, eventPosition where it hit, eventAmount the
   redstone power it now gives and eventPreviousAmount the power before, eventEntity the projectile */
#define FALCON_EVENT_TARGET_BLOCK_HIT 163u
/* a player started breaking a block: eventBlockPosition, eventBlockFace */
#define FALCON_EVENT_PLAYER_START_BREAKING_BLOCK 164u
/* a player stopped breaking a block before it broke: eventBlockPosition, eventBlockFace, eventAmount the progress
   from 0 to 1 */
#define FALCON_EVENT_PLAYER_CANCEL_BREAKING_BLOCK 165u
/* a player hit an entity, whether or not it took damage: eventPlayer, eventEntity the player, eventTarget the
   entity hit */
#define FALCON_EVENT_ENTITY_HIT_ENTITY 166u
/* a player punched a block: eventBlockPosition, eventBlockFace, eventBlockName */
#define FALCON_EVENT_ENTITY_HIT_BLOCK 167u
/* Cancellable: a player is about to attack an entity, before any damage, knockback or wear: eventPlayer, eventEntity
   the player, eventTarget the entity, eventItem a snapshot of the held item. Scripts' attack listeners run first;
   eventIsCancelled tells whether one cancelled it. */
#define FALCON_EVENT_PLAYER_ITEM_ATTACK_ENTITY 168u
/* Cancellable: exhaustion is about to be added to a player (moving, jumping, attacking, healing...): eventAmount
   reads and changes it, never below 0 */
#define FALCON_EVENT_PLAYER_EXHAUST 169u
/* a player's data is about to be read from them to be saved: eventPlayer, eventState whether this is the last save of
   a player who left. What is changed on the player now is part of this save, which FALCON_EVENT_PLAYER_DATA_SAVE
   follows */
#define FALCON_EVENT_PLAYER_DATA_PREPARE 170u

typedef uint32_t FalconGameMode;
#define FALCON_GAME_MODE_SURVIVAL 0u
#define FALCON_GAME_MODE_CREATIVE 1u
#define FALCON_GAME_MODE_ADVENTURE 2u
#define FALCON_GAME_MODE_SPECTATOR 6u

typedef uint32_t FalconDimension;
#define FALCON_DIMENSION_OVERWORLD 0u
#define FALCON_DIMENSION_NETHER 1u
#define FALCON_DIMENSION_THE_END 2u

typedef uint32_t FalconPermissionDefault;
#define FALCON_PERMISSION_DEFAULT_FALSE 0u
#define FALCON_PERMISSION_DEFAULT_TRUE 1u
#define FALCON_PERMISSION_DEFAULT_OPERATOR 2u

typedef uint32_t FalconArmorSlot;
#define FALCON_ARMOR_HEAD 0u
#define FALCON_ARMOR_CHEST 1u
#define FALCON_ARMOR_LEGS 2u
#define FALCON_ARMOR_FEET 3u

typedef uint32_t FalconEventPriority;
#define FALCON_PRIORITY_LOWEST 0u
#define FALCON_PRIORITY_LOW 1u
#define FALCON_PRIORITY_NORMAL 2u
#define FALCON_PRIORITY_HIGH 3u
#define FALCON_PRIORITY_HIGHEST 4u
#define FALCON_PRIORITY_MONITOR 5u

typedef uint32_t FalconImageFit;
#define FALCON_IMAGE_FIT_STRETCH 0u
#define FALCON_IMAGE_FIT_CONTAIN 1u
#define FALCON_IMAGE_FIT_COVER 2u

#define FALCON_MAP_SIZE 128u

typedef uint32_t FalconEffectType;
#define FALCON_EFFECT_SPEED 1u
#define FALCON_EFFECT_SLOWNESS 2u
#define FALCON_EFFECT_HASTE 3u
#define FALCON_EFFECT_MINING_FATIGUE 4u
#define FALCON_EFFECT_STRENGTH 5u
#define FALCON_EFFECT_INSTANT_HEALTH 6u
#define FALCON_EFFECT_INSTANT_DAMAGE 7u
#define FALCON_EFFECT_JUMP_BOOST 8u
#define FALCON_EFFECT_NAUSEA 9u
#define FALCON_EFFECT_REGENERATION 10u
#define FALCON_EFFECT_RESISTANCE 11u
#define FALCON_EFFECT_FIRE_RESISTANCE 12u
#define FALCON_EFFECT_WATER_BREATHING 13u
#define FALCON_EFFECT_INVISIBILITY 14u
#define FALCON_EFFECT_BLINDNESS 15u
#define FALCON_EFFECT_NIGHT_VISION 16u
#define FALCON_EFFECT_HUNGER 17u
#define FALCON_EFFECT_WEAKNESS 18u
#define FALCON_EFFECT_POISON 19u
#define FALCON_EFFECT_WITHER 20u
#define FALCON_EFFECT_HEALTH_BOOST 21u
#define FALCON_EFFECT_ABSORPTION 22u
#define FALCON_EFFECT_SATURATION 23u
#define FALCON_EFFECT_LEVITATION 24u
#define FALCON_EFFECT_FATAL_POISON 25u
#define FALCON_EFFECT_CONDUIT_POWER 26u
#define FALCON_EFFECT_SLOW_FALLING 27u
#define FALCON_EFFECT_BAD_OMEN 28u
#define FALCON_EFFECT_VILLAGE_HERO 29u
#define FALCON_EFFECT_DARKNESS 30u
#define FALCON_EFFECT_WEAVING 33u
#define FALCON_EFFECT_RAID_OMEN 36u
#define FALCON_EFFECT_FREEZING 38u

#define FALCON_EFFECT_INFINITE -1

typedef uint32_t FalconDisplaySlot;
#define FALCON_DISPLAY_SLOT_SIDEBAR 0u
#define FALCON_DISPLAY_SLOT_LIST 1u
#define FALCON_DISPLAY_SLOT_BELOW_NAME 2u

#define FALCON_SCOREBOARD_MAX_LINES 15u
#define FALCON_SCOREBOARD_MAX_TEXT_BYTES 1024u

typedef uint32_t FalconSignSide;
#define FALCON_SIGN_FRONT 0u
#define FALCON_SIGN_BACK 1u

typedef uint32_t FalconDifficulty;
#define FALCON_DIFFICULTY_PEACEFUL 0u
#define FALCON_DIFFICULTY_EASY 1u
#define FALCON_DIFFICULTY_NORMAL 2u
#define FALCON_DIFFICULTY_HARD 3u

typedef uint32_t FalconBlockFace;
#define FALCON_FACE_DOWN 0u
#define FALCON_FACE_UP 1u
#define FALCON_FACE_NORTH 2u
#define FALCON_FACE_SOUTH 3u
#define FALCON_FACE_WEST 4u
#define FALCON_FACE_EAST 5u

typedef uint32_t FalconMirror;
#define FALCON_MIRROR_NONE 0u
#define FALCON_MIRROR_X 1u
#define FALCON_MIRROR_Z 2u
#define FALCON_MIRROR_XZ 3u

typedef uint32_t FalconEquipmentSlot;
#define FALCON_EQUIPMENT_MAINHAND 0u
#define FALCON_EQUIPMENT_OFFHAND 1u
#define FALCON_EQUIPMENT_HEAD 2u
#define FALCON_EQUIPMENT_CHEST 3u
#define FALCON_EQUIPMENT_LEGS 4u
#define FALCON_EQUIPMENT_FEET 5u
#define FALCON_EQUIPMENT_BODY 6u

typedef uint32_t FalconCameraEase;
#define FALCON_CAMERA_EASE_LINEAR 0u
#define FALCON_CAMERA_EASE_SPRING 1u
#define FALCON_CAMERA_EASE_IN_SINE 2u
#define FALCON_CAMERA_EASE_OUT_SINE 3u
#define FALCON_CAMERA_EASE_IN_OUT_SINE 4u
#define FALCON_CAMERA_EASE_IN_QUAD 5u
#define FALCON_CAMERA_EASE_OUT_QUAD 6u
#define FALCON_CAMERA_EASE_IN_OUT_QUAD 7u
#define FALCON_CAMERA_EASE_IN_CUBIC 8u
#define FALCON_CAMERA_EASE_OUT_CUBIC 9u
#define FALCON_CAMERA_EASE_IN_OUT_CUBIC 10u
#define FALCON_CAMERA_EASE_IN_QUART 11u
#define FALCON_CAMERA_EASE_OUT_QUART 12u
#define FALCON_CAMERA_EASE_IN_OUT_QUART 13u
#define FALCON_CAMERA_EASE_IN_QUINT 14u
#define FALCON_CAMERA_EASE_OUT_QUINT 15u
#define FALCON_CAMERA_EASE_IN_OUT_QUINT 16u
#define FALCON_CAMERA_EASE_IN_EXPO 17u
#define FALCON_CAMERA_EASE_OUT_EXPO 18u
#define FALCON_CAMERA_EASE_IN_OUT_EXPO 19u
#define FALCON_CAMERA_EASE_IN_CIRC 20u
#define FALCON_CAMERA_EASE_OUT_CIRC 21u
#define FALCON_CAMERA_EASE_IN_OUT_CIRC 22u
#define FALCON_CAMERA_EASE_IN_BACK 23u
#define FALCON_CAMERA_EASE_OUT_BACK 24u
#define FALCON_CAMERA_EASE_IN_OUT_BACK 25u
#define FALCON_CAMERA_EASE_IN_ELASTIC 26u
#define FALCON_CAMERA_EASE_OUT_ELASTIC 27u
#define FALCON_CAMERA_EASE_IN_OUT_ELASTIC 28u
#define FALCON_CAMERA_EASE_IN_BOUNCE 29u
#define FALCON_CAMERA_EASE_OUT_BOUNCE 30u
#define FALCON_CAMERA_EASE_IN_OUT_BOUNCE 31u

typedef uint32_t FalconLogLevel;
#define FALCON_LOG_INFO 0u
#define FALCON_LOG_WARNING 1u
#define FALCON_LOG_ERROR 2u

typedef uint32_t FalconCommandPermission;
#define FALCON_PERMISSION_ANY 0u
#define FALCON_PERMISSION_OPERATOR 1u

typedef uint32_t FalconCommandParamType;
#define FALCON_COMMAND_PARAM_INT 0u
#define FALCON_COMMAND_PARAM_FLOAT 1u
#define FALCON_COMMAND_PARAM_STRING 2u
#define FALCON_COMMAND_PARAM_BOOL 3u
#define FALCON_COMMAND_PARAM_TARGET 4u
#define FALCON_COMMAND_PARAM_POSITION 5u
#define FALCON_COMMAND_PARAM_BLOCK_POSITION 6u
#define FALCON_COMMAND_PARAM_MESSAGE 7u
#define FALCON_COMMAND_PARAM_JSON 8u
#define FALCON_COMMAND_PARAM_ENUM 9u
/* the rest of the line, words and spaces, as a command's default [args] */
#define FALCON_COMMAND_PARAM_RAWTEXT 10u

typedef void (*FalconEventHandler)(FalconEvent *event, void *userData);
typedef const char *(*FalconServiceHandler)(const char *request, void *userData);
typedef void (*FalconTask)(void *userData);
typedef int (*FalconCommandHandler)(FalconCommandSender *sender, const char *const *arguments,
                                    uint32_t argumentCount, void *userData);

/* a window a plugin opened: called once when it closes, whoever closed it */
typedef void (*FalconWindowCloseHandler)(FalconPlayer *player, uint32_t window, void *userData);

/* a container screen holding the plugin's own items, with no block behind it: menus and virtual chests. The client
   draws it from a block or an entity it knows, such as a chest the plugin sent it with playerSendPacket. Moves in it
   fire INVENTORY_TRANSACTION with the "container" source or destination, which can refuse them */
typedef struct FalconWindowDescriptor {
    /* the game's container type: 0 a chest, 6 a dispenser, 7 a dropper, 8 a hopper, 12 a horse */
    uint32_t containerType;
    FalconBlockPos position;
    /* the entity it belongs to, -1 for none */
    int64_t actorUniqueId;
    uint32_t size;
    FalconWindowCloseHandler onClose;
    void *userData;
} FalconWindowDescriptor;

/* slots a plugin keeps in memory and shows to any number of players at once: what one of them moves, the others see.
   Main thread. It lives until containerDestroy or until its plugin is disabled */
typedef struct FalconContainer FalconContainer;

#define FALCON_CONTAINER_MAX_SIZE 54u
/* in bytes */
#define FALCON_CONTAINER_MAX_TITLE_LENGTH 256u

/* what playerOpenContainer answers */
typedef uint32_t FalconContainerOpenResult;
#define FALCON_CONTAINER_OPENED 0u
/* still loading into the world or changing dimension */
#define FALCON_CONTAINER_PLAYER_NOT_READY 1u
#define FALCON_CONTAINER_PLAYER_DEAD 2u
#define FALCON_CONTAINER_PLAYER_SLEEPING 3u
#define FALCON_CONTAINER_PLAYER_SPECTATING 4u
/* the client has not confirmed yet that the previous screen closed: try again a few ticks later */
#define FALCON_CONTAINER_PREVIOUS_SCREEN_CLOSING 5u
#define FALCON_CONTAINER_SCREEN_OPEN 6u
/* the player's game version has no virtual container screen: use playerOpenContainerWindow */
#define FALCON_CONTAINER_UNSUPPORTED 7u
/* a handle that is gone or belongs to another plugin, or a title that is too long */
#define FALCON_CONTAINER_INVALID 8u

/* why a virtual container screen closed */
typedef uint32_t FalconContainerCloseReason;
#define FALCON_CONTAINER_CLOSED_BY_PLAYER 0u
#define FALCON_CONTAINER_CLOSED_DEATH 1u
#define FALCON_CONTAINER_CLOSED_LEFT 2u
#define FALCON_CONTAINER_CLOSED_SPECTATING 3u
#define FALCON_CONTAINER_CLOSED_BY_SERVER 4u
/* the client refused the screen, for example because the chat or a form was open */
#define FALCON_CONTAINER_CLOSED_USER_BUSY 5u

/* called once for each screen that opened, whoever closed it */
typedef void (*FalconContainerCloseHandler)(FalconPlayer *player, FalconContainerCloseReason reason, void *userData);

/* what the game knows of an item type; the name is the English one, kept until the server stops */
typedef struct FalconItemInfo {
    const char *name;
    uint32_t maxStackSize;
    /* 0 for an item that takes no wear */
    int32_t maxDurability;
    /* 0 none, 1 sword, 2 shovel, 3 pickaxe, 4 axe, 5 shears, 6 hoe, 7 spear */
    uint32_t toolType;
    /* 0 none, 1 wooden, 2 gold, 3 stone, 4 copper, 5 iron, 6 diamond, 7 netherite */
    uint32_t toolTier;
    int32_t attackDamage;
    /* the FALCON_ARMOR_ slot + 1 for armour, 0 for an item worn nowhere */
    uint32_t armorSlot;
    int32_t armorPoints;
    int32_t armorToughness;
    /* the hunger and saturation eating it gives, 0 for an item that is not food */
    int32_t nutrition;
    float saturation;
} FalconItemInfo;

/* what the game knows of a block type; the name is the English one, kept until the server stops */
typedef struct FalconBlockInfo {
    const char *name;
    /* seconds of mining by hand, about; -1 for a block that cannot be broken */
    float hardness;
    float blastResistance;
    /* the tool that breaks it fastest, as FalconItemInfo.toolType, and the tier it needs to drop anything */
    uint32_t toolType;
    uint32_t toolTier;
    int32_t lightEmission;
    int32_t transparent;
    int32_t solid;
    /* how readily fire catches it and burns it away, 0 for a block that does not burn */
    int32_t flameEncouragement;
    int32_t flammability;
    uint32_t maxStackSize;
} FalconBlockInfo;

typedef struct FalconCommandDescriptor {
    const char *name;
    const char *description;
    const char *usage;
    FalconCommandPermission permission;
    FalconCommandHandler handler;
    void *userData;
} FalconCommandDescriptor;

/* what a part of a message is: a text shown as it is, a key the server translates or a key of the game, which the
   client translates */
typedef uint32_t FalconMessagePartKind;
#define FALCON_MESSAGE_PART_TEXT 0u
#define FALCON_MESSAGE_PART_KEY 1u
#define FALCON_MESSAGE_PART_CLIENT_KEY 2u

/* A message each player reads in their own language, as an array of parts: a key first, then its parameterCount
   parameters in order, each followed by its own. "%1$s joined %2$s" with a name and a message without parameters is
   3 parts: the key (2 parameters), the text, the key (0). A text has no parameters and is never the first part. At
   most 256 parts, nested 8 deep. A key of the game inside another one reaches the client without its parameters */
typedef struct FalconMessagePart {
    FalconMessagePartKind kind;
    uint32_t parameterCount;
    const char *text;
} FalconMessagePart;

/* one parameter of a command overload; an enum parameter lists its values, which the client completes */
typedef struct FalconCommandParameter {
    const char *name;
    FalconCommandParamType type;
    int32_t optional;
    const char *const *values;
    uint32_t valueCount;
} FalconCommandParameter;

/* a crafting table recipe; shaped: width x height ingredients row by row, NULL or "" for an empty cell */
typedef struct FalconRecipeDescriptor {
    const char *identifier;
    int32_t shaped;
    uint32_t width;
    uint32_t height;
    const char *const *ingredients;
    uint32_t ingredientCount;
    const char *result;
    uint32_t resultCount;
} FalconRecipeDescriptor;

/* the stonecutter and smithing ones are only read: registerTaggedRecipe refuses them */
typedef uint32_t FalconRecipeType;
#define FALCON_RECIPE_SHAPED 0u
#define FALCON_RECIPE_SHAPELESS 1u
#define FALCON_RECIPE_FURNACE 2u
#define FALCON_RECIPE_BREWING 3u
#define FALCON_RECIPE_STONECUTTER 4u
#define FALCON_RECIPE_SMITHING 5u

/* The tags of the game's blocks, which make the recipes that carry them. Each goes with one type of recipe: the
   crafting table with the shaped and shapeless ones, the furnaces and campfires with FALCON_RECIPE_FURNACE. Any other
   text is a tag of a plugin: it goes on every type, and no block of the game reads it. */
#define FALCON_RECIPE_TAG_CRAFTING_TABLE "crafting_table"
#define FALCON_RECIPE_TAG_FURNACE "furnace"
#define FALCON_RECIPE_TAG_BLAST_FURNACE "blast_furnace"
#define FALCON_RECIPE_TAG_SMOKER "smoker"
#define FALCON_RECIPE_TAG_CAMPFIRE "campfire"
#define FALCON_RECIPE_TAG_SOUL_CAMPFIRE "soul_campfire"
#define FALCON_RECIPE_TAG_BREWING_STAND "brewing_stand"
#define FALCON_RECIPE_TAG_STONECUTTER "stonecutter"
#define FALCON_RECIPE_TAG_SMITHING_TABLE "smithing_table"

typedef struct FalconRecipeItem {
    /* "" for an empty cell; "#minecraft:planks" for any item of that tag, in the recipes read only */
    const char *identifier;
    /* -1 for any */
    int32_t data;
    uint32_t count;
} FalconRecipeItem;

/* A recipe of any type. Shaped: width x height ingredients row by row, width and height being 0 for the other types.
   Furnace: one ingredient. Brewing: the potion, then the reagent. Smithing: the template, the base, the addition, and
   no result for a trim. */
typedef struct FalconRecipe {
    const char *identifier;
    FalconRecipeType type;
    const char *const *tags;
    uint32_t tagCount;
    uint32_t width;
    uint32_t height;
    const FalconRecipeItem *ingredients;
    uint32_t ingredientCount;
    FalconRecipeItem result;
    /* furnaces only, for one result */
    float experience;
} FalconRecipe;

typedef int (*FalconItemUseHandler)(FalconPlayer *player, FalconItem *item, void *userData);
typedef int (*FalconItemUseOnBlockHandler)(FalconPlayer *player, FalconItem *item, FalconBlockPos position,
                                           uint32_t face, void *userData);
typedef int (*FalconBlockInteractHandler)(FalconPlayer *player, FalconBlockPos position, uint32_t face,
                                          void *userData);
typedef void (*FalconBlockBreakHandler)(FalconPlayer *player, FalconBlockPos position, void *userData);
typedef void (*FalconEntityTickHandler)(FalconEntity *entity, void *userData);
typedef int (*FalconEntityInteractHandler)(FalconEntity *entity, FalconPlayer *player, void *userData);

typedef struct FalconCustomItemDescriptor {
    const char *identifier;
    const char *displayName;
    const char *icon;
    const char *creativeCategory;
    uint32_t maxStackSize;
    uint32_t maxDurability;
    int32_t handEquipped;
    FalconItemUseHandler onUse;
    FalconItemUseOnBlockHandler onUseOnBlock;
    void *userData;
} FalconCustomItemDescriptor;

typedef struct FalconCustomItemDescriptorV2 {
    FalconCustomItemDescriptor item;
    /* The item's behavior-pack components object as JSON. Copied during registration. */
    const char *components;
    uint32_t componentsSize;
} FalconCustomItemDescriptorV2;
#define FALCON_CUSTOM_ITEM_COMPONENTS_MAX_BYTES 65536u

typedef struct FalconCustomBlockDescriptor {
    const char *identifier;
    const char *displayName;
    const char *texture;
    const char *creativeCategory;
    float destroyTime;
    float explosionResistance;
    uint32_t lightEmission;
    float friction;
    const char *drop;
    FalconBlockInteractHandler onInteract;
    FalconBlockBreakHandler onBreak;
    void *userData;
} FalconCustomBlockDescriptor;

typedef struct FalconCustomBlockDescriptorV2 {
    FalconCustomBlockDescriptor block;
    /* The block's behavior-pack components object as JSON, applied over the descriptor's fields, such as
       minecraft:destructible_by_mining with item_specific_speeds. Copied during registration. */
    const char *components;
    uint32_t componentsSize;
} FalconCustomBlockDescriptorV2;
#define FALCON_CUSTOM_BLOCK_COMPONENTS_MAX_BYTES 65536u

typedef struct FalconCustomEntityDescriptor {
    const char *identifier;
    float width;
    float height;
    float maxHealth;
    int32_t summonable;
    FalconEntityTickHandler onTick;
    FalconEntityInteractHandler onInteract;
    void *userData;
} FalconCustomEntityDescriptor;

typedef struct FalconCustomEntityDescriptorV2 {
    FalconCustomEntityDescriptor entity;
    /* The entity's behavior-pack components object as JSON, such as minecraft:movement or minecraft:rideable: every
       entity of the type has them from its spawn on. A minecraft:health or minecraft:collision_box there goes over
       the descriptor's fields. Copied during registration. */
    const char *components;
    uint32_t componentsSize;
} FalconCustomEntityDescriptorV2;
#define FALCON_CUSTOM_ENTITY_COMPONENTS_MAX_BYTES 65536u

typedef struct FalconPluginCallbacks {
    void (*onLoad)(void *userData);
    int (*onEnable)(void *userData);
    void (*onDisable)(void *userData);
    void *userData;
} FalconPluginCallbacks;

typedef struct FalconEffect {
    FalconEffectType type;
    /* ticks left, FALCON_EFFECT_INFINITE for an endless effect */
    int32_t duration;
    int32_t amplifier;
    int32_t showParticles;
    int32_t ambient;
} FalconEffect;

typedef struct FalconAttribute {
    float value;
    float minimum;
    float maximum;
    float defaultValue;
} FalconAttribute;

typedef struct FalconBlockHit {
    FalconBlockPos block;
    FalconBlockFace face;
    /* where the ray enters the block */
    FalconVec3 position;
    double distance;
} FalconBlockHit;

/* a box between two corners, the lower one first */
typedef struct FalconBox {
    FalconVec3 min;
    FalconVec3 max;
} FalconBox;

/* what entityState asks; JUMPING and EMOTING are always 0 for an entity that is not a player */
typedef uint32_t FalconEntityState;
#define FALCON_ENTITY_STATE_SNEAKING 0u
#define FALCON_ENTITY_STATE_SPRINTING 1u
#define FALCON_ENTITY_STATE_SWIMMING 2u
#define FALCON_ENTITY_STATE_GLIDING 3u
#define FALCON_ENTITY_STATE_ON_GROUND 4u
#define FALCON_ENTITY_STATE_IN_WATER 5u
#define FALCON_ENTITY_STATE_SLEEPING 6u
#define FALCON_ENTITY_STATE_CLIMBING 7u
#define FALCON_ENTITY_STATE_FALLING 8u
#define FALCON_ENTITY_STATE_JUMPING 9u
#define FALCON_ENTITY_STATE_EMOTING 10u

typedef uint32_t FalconEntitySort;
#define FALCON_ENTITY_SORT_NONE 0u
#define FALCON_ENTITY_SORT_NEAREST 1u
#define FALCON_ENTITY_SORT_FARTHEST 2u

/* levelQueryEntities: every set filter must match. Strings are exact, NULL or "" leave the filter out; a type
   without a namespace is a minecraft one. location is only read for radius and sort */
typedef struct FalconEntityQuery {
    /* sizeof(FalconEntityQuery) */
    uint32_t size;
    const char *type;
    /* a type family, such as "monster" or "player" */
    const char *family;
    const char *tag;
    /* the name tag, or a player's name */
    const char *name;
    FalconVec3 location;
    /* < 0 for no distance limit */
    double radius;
    FalconEntitySort sort;
    /* 0 for every match; with a sort, the nearest or farthest ones */
    uint32_t limit;
    /* dropped item entities are left out unless set */
    int32_t includeItems;
} FalconEntityQuery;

/* a block passes when it is one of the types or has one of the tags; exclude turns that around. Empty lists
   (and a NULL filter) let every block through. A type without a namespace is a minecraft one */
typedef struct FalconBlockFilter {
    /* sizeof(FalconBlockFilter) */
    uint32_t size;
    const char *const *types;
    uint32_t typeCount;
    const char *const *tags;
    uint32_t tagCount;
    int32_t exclude;
} FalconBlockFilter;

/* COPY refuses overlapping regions, FORCE copies anyway, MOVE leaves air behind */
typedef uint32_t FalconCloneMode;
#define FALCON_CLONE_COPY 0u
#define FALCON_CLONE_FORCE 1u
#define FALCON_CLONE_MOVE 2u

typedef uint32_t FalconTextKind;
#define FALCON_TEXT_POPUP 0u
#define FALCON_TEXT_TIP 1u

/* the game's HUD element numbers */
typedef uint32_t FalconHudElement;
#define FALCON_HUD_PAPER_DOLL 0u
#define FALCON_HUD_ARMOR 1u
#define FALCON_HUD_TOOL_TIPS 2u
#define FALCON_HUD_TOUCH_CONTROLS 3u
#define FALCON_HUD_CROSSHAIR 4u
#define FALCON_HUD_HOTBAR 5u
#define FALCON_HUD_HEALTH 6u
#define FALCON_HUD_PROGRESS_BAR 7u
#define FALCON_HUD_HUNGER 8u
#define FALCON_HUD_AIR_BUBBLES 9u
#define FALCON_HUD_HORSE_HEALTH 10u
#define FALCON_HUD_STATUS_EFFECTS 11u
#define FALCON_HUD_ITEM_TEXT 12u

typedef uint32_t FalconCameraShake;
#define FALCON_CAMERA_SHAKE_POSITIONAL 0u
#define FALCON_CAMERA_SHAKE_ROTATIONAL 1u

/* the game's input permission categories */
typedef uint32_t FalconInputPermission;
#define FALCON_INPUT_CAMERA 1u
#define FALCON_INPUT_MOVEMENT 2u
#define FALCON_INPUT_LATERAL_MOVEMENT 4u
#define FALCON_INPUT_SNEAK 5u
#define FALCON_INPUT_JUMP 6u
#define FALCON_INPUT_MOUNT 7u
#define FALCON_INPUT_DISMOUNT 8u
#define FALCON_INPUT_MOVE_FORWARD 9u
#define FALCON_INPUT_MOVE_BACKWARD 10u
#define FALCON_INPUT_MOVE_LEFT 11u
#define FALCON_INPUT_MOVE_RIGHT 12u

typedef uint32_t FalconInputMode;
#define FALCON_INPUT_MODE_UNKNOWN 0u
#define FALCON_INPUT_MODE_KEYBOARD_AND_MOUSE 1u
#define FALCON_INPUT_MODE_TOUCH 2u
#define FALCON_INPUT_MODE_GAMEPAD 3u
#define FALCON_INPUT_MODE_MOTION_CONTROLLER 4u

typedef uint32_t FalconInputButton;
#define FALCON_BUTTON_JUMP 0u
#define FALCON_BUTTON_SNEAK 1u

typedef uint32_t FalconExperience;
/* all the experience the player holds now */
#define FALCON_XP_TOTAL 0u
/* what the current level holds so far */
#define FALCON_XP_AT_LEVEL 1u
/* what the current level needs in all to reach the next */
#define FALCON_XP_FOR_NEXT_LEVEL 2u

/* what goes around a player's name and before their messages in chat; empty for none */
typedef uint32_t FalconChatStyle;
#define FALCON_CHAT_NAME_PREFIX 0u
#define FALCON_CHAT_NAME_SUFFIX 1u
#define FALCON_CHAT_MESSAGE_PREFIX 2u

typedef uint32_t FalconItemFlag;
#define FALCON_ITEM_UNBREAKABLE 0u
#define FALCON_ITEM_KEEP_ON_DEATH 1u

typedef uint32_t FalconItemLock;
#define FALCON_ITEM_LOCK_NONE 0u
#define FALCON_ITEM_LOCK_SLOT 1u
#define FALCON_ITEM_LOCK_INVENTORY 2u

/* the blocks an adventure mode player may place the item on, or break with it */
typedef uint32_t FalconItemBlockList;
#define FALCON_ITEM_CAN_PLACE_ON 0u
#define FALCON_ITEM_CAN_DESTROY 1u

#define FALCON_API_PLAYER_COMPATIBILITY 1
#define FALCON_API_ENTITY_MAX_HEALTH 1
#define FALCON_API_RESOURCE_PACKS 1
#define FALCON_API_PLAYER_FLIGHT 1
#define FALCON_API_PLAYER_SCALE 1
#define FALCON_API_ENTITY_TELEPORT_DETAILS 1
#define FALCON_API_WORLD_SPAWN_POSITION 1
#define FALCON_API_RESOURCE_PACK_OFFER 1
#define FALCON_API_SCRIPT_PARITY 1

typedef struct FalconResourcePackDescriptor {
    /* zip bytes (including manifest.json) and optional Bedrock encryption key */
    const char *data;
    uint32_t size;
    const char *contentKey;
} FalconResourcePackDescriptor;

typedef struct FalconOfferedResourcePack {
    const char *id;
    const char *name;
    const char *version;
    const char *contentKey;
    const char *sha256;
    uint64_t size;
    const char *data;
    size_t dataSize;
} FalconOfferedResourcePack;

typedef struct FalconResourcePackOfferEntry {
    /* Existing offered UUID when archive.size is zero, or a replacement archive otherwise. */
    const char *id;
    FalconResourcePackDescriptor archive;
} FalconResourcePackOfferEntry;

/* the chunk a world generator is asked for */
typedef struct FalconChunkRequest {
    /* of the world */
    int64_t seed;
    int32_t chunkX;
    int32_t chunkZ;
    /* the lowest block, and how many there are in a column */
    int32_t minY;
    uint32_t height;
} FalconChunkRequest;

/* Fills one chunk. blocks holds 256 * height entries, all 0 on entry: the block x, y, z of the chunk is at
   (x * 16 + z) * height + (y - minY). 0 is air, n is the n-th block of the descriptor. biomes holds 256 entries, all 0
   on entry: the column x, z is at x * 16 + z, n is the biome n of the descriptor, counted from 0.
   Called on any of the server's chunk threads, several at once, and at times on the server thread. The result may only
   depend on the request: the same chunk can be asked for again, in any order. Only log, pluginName and
   pluginDataFolder may be called here. Returns 0 when the chunk could not be made: the server saves nothing and asks
   again later. */
typedef int (*FalconChunkHandler)(const FalconChunkRequest *request, uint16_t *blocks, uint8_t *biomes,
                                  void *userData);

typedef struct FalconGeneratorBlock {
    const char *name;
    /* a JSON object of block states, NULL for the default ones */
    const char *statesJson;
} FalconGeneratorBlock;

#define FALCON_GENERATOR_MAX_BLOCKS 65535u
#define FALCON_GENERATOR_MAX_BIOMES 256u

typedef struct FalconGeneratorDescriptor {
    /* what serverCreateWorld and the saved world know it by: 1 to 64 of a-z, 0-9, _, -, . and : */
    const char *name;
    const FalconGeneratorBlock *blocks;
    uint32_t blockCount;
    /* such as minecraft:plains; none is plains everywhere */
    const char *const *biomes;
    uint32_t biomeCount;
    FalconChunkHandler handler;
    void *userData;
} FalconGeneratorDescriptor;

/* Where a middleware makes the player wait. LOGIN: the account passed every check of the server and has no resource
   packs yet. SPAWN: the world is sent and the client still shows its loading screen, before PLAYER_JOIN. PACKET: a
   packet the server read and has not handled yet. */
typedef uint32_t FalconMiddlewareStep;
#define FALCON_MIDDLEWARE_LOGIN 0u
#define FALCON_MIDDLEWARE_SPAWN 1u
#define FALCON_MIDDLEWARE_PACKET 2u

/* What the player does when a packet is held, added together */
#define FALCON_MIDDLEWARE_WHILE_LOADING 1u
#define FALCON_MIDDLEWARE_WHILE_SPAWNED 2u

/* DROP forgets the packet; at LOGIN and SPAWN it disconnects the player */
typedef uint32_t FalconMiddlewareResult;
#define FALCON_MIDDLEWARE_NEXT 0u
#define FALCON_MIDDLEWARE_DROP 1u
#define FALCON_MIDDLEWARE_DISCONNECT 2u

/* Valid during the handler only: keep the token, and the player's runtime id */
typedef struct FalconMiddlewareCall {
    /* for middlewareSettle, once */
    uint64_t token;
    FalconPlayer *player;
    FalconMiddlewareStep step;
    /* 0 at LOGIN and SPAWN */
    uint32_t packetId;
    /* the bytes after the header; none at LOGIN and SPAWN */
    const uint8_t *data;
    uint32_t size;
} FalconMiddlewareCall;

/* On the server thread. The player waits until middlewareSettle gets the token, in the handler or later. */
typedef void (*FalconMiddlewareHandler)(const FalconMiddlewareCall *call, void *userData);
/* Called once, when the middleware is gone and its handler no longer runs */
typedef void (*FalconMiddlewareRelease)(void *userData);

typedef struct FalconMiddlewareDescriptor {
    /* for the log */
    const char *name;
    FalconMiddlewareStep step;
    /* for PACKET. Not the packets of the login, of the resource packs and of the terrain, nor PlayerAuthInput and
       NetworkStackLatency. The client predicts what its inventory packets do: a long wait there shows. */
    const uint32_t *packets;
    uint32_t packetCount;
    /* from LOWEST to MONITOR, then in the order they were registered; the next one runs once this one let go */
    FalconEventPriority priority;
    /* a single time for each session, for PACKET */
    int once;
    /* FALCON_MIDDLEWARE_WHILE_*, for PACKET; 0 is WHILE_SPAWNED */
    uint32_t states;
    FalconMiddlewareHandler handler;
    /* may be NULL */
    FalconMiddlewareRelease release;
    void *userData;
} FalconMiddlewareDescriptor;

/* What a FalconServiceValue holds, and where. BOOL and INTEGER: integer. NUMBER: number. TEXT: count bytes of UTF-8 at
   data, without a final zero. BYTES to DOUBLES: count uint8_t, int32_t, int64_t, float or double at data. TEXTS: count
   FalconServiceText at data. OBJECT: the address of a C++ object, its size in count and a hash of its type in integer;
   MUTABLE_OBJECT is one the provider may change. */
typedef uint32_t FalconServiceValueType;
#define FALCON_SERVICE_VALUE_NULL 0u
#define FALCON_SERVICE_VALUE_BOOL 1u
#define FALCON_SERVICE_VALUE_INTEGER 2u
#define FALCON_SERVICE_VALUE_NUMBER 3u
#define FALCON_SERVICE_VALUE_TEXT 4u
#define FALCON_SERVICE_VALUE_BYTES 5u
#define FALCON_SERVICE_VALUE_INTS 6u
#define FALCON_SERVICE_VALUE_LONGS 7u
#define FALCON_SERVICE_VALUE_FLOATS 8u
#define FALCON_SERVICE_VALUE_DOUBLES 9u
#define FALCON_SERVICE_VALUE_TEXTS 10u
#define FALCON_SERVICE_VALUE_OBJECT 11u
#define FALCON_SERVICE_VALUE_MUTABLE_OBJECT 12u

typedef struct FalconServiceText {
    /* may be NULL when size is 0 */
    const char *data;
    uint32_t size;
} FalconServiceText;

typedef struct FalconServiceValue {
    FalconServiceValueType type;
    uint32_t count;
    int64_t integer;
    double number;
    /* may be NULL when count is 0 */
    const void *data;
} FalconServiceValue;

/* Gives the answer of a service. The value, and what it points to, are only valid until this returns. */
typedef void (*FalconServiceReply)(const FalconServiceValue *value, void *replyData);
/* Calls reply once, before it returns; without it the caller sees no answer. The arguments are valid until it returns. */
typedef void (*FalconServiceValueHandler)(const FalconServiceValue *arguments, uint32_t count, FalconServiceReply reply,
                                          void *replyData, void *userData);

typedef uint32_t FalconConfigFormat;
#define FALCON_CONFIG_YAML 0u
#define FALCON_CONFIG_JSON 1u
#define FALCON_CONFIG_TOML 2u
#define FALCON_CONFIG_INI 3u
/* the key: value lines of config.yml before configRead; every value is given as a text */
#define FALCON_CONFIG_OLD 4u

typedef struct FalconServerApi {
    uint32_t size;
    uint32_t versionMajor;
    uint32_t versionMinor;

    const char *(*serverVersion)(void);
    void (*log)(FalconPlugin *plugin, FalconLogLevel level, const char *message);
    const char *(*pluginName)(FalconPlugin *plugin);
    const char *(*pluginDataFolder)(FalconPlugin *plugin);

    uint32_t (*onlinePlayerCount)(void);
    FalconPlayer *(*onlinePlayer)(uint32_t index);
    FalconPlayer *(*findPlayer)(const char *name);
    const char *(*playerName)(FalconPlayer *player);
    int (*playerIsOperator)(FalconPlayer *player);
    void (*playerSendMessage)(FalconPlayer *player, const char *message);
    void (*playerKick)(FalconPlayer *player, const char *reason);
    void (*broadcastMessage)(const char *message);

    /* 0, with an error in the log, for an unknown type, CUSTOM (use subscribeCustomEvent), a priority above MONITOR
       or a NULL handler. ignoreCancelled skips the handler while the event is cancelled. Where scripts listen to the
       same server event (PLAYER_CHAT, the outcome events, PLAYER_ITEM_ATTACK_ENTITY), plugin handlers run after
       them, so a MONITOR handler sees the final outcome. */
    uint64_t (*subscribe)(FalconPlugin *plugin, FalconEventType type, FalconEventPriority priority,
                          int ignoreCancelled, FalconEventHandler handler, void *userData);
    void (*unsubscribe)(uint64_t subscription);
    FalconEventType (*eventType)(FalconEvent *event);
    int (*eventIsCancellable)(FalconEvent *event);
    int (*eventIsCancelled)(FalconEvent *event);
    /* does nothing on an event that cannot be cancelled (eventIsCancellable) or in a MONITOR handler */
    void (*eventSetCancelled)(FalconEvent *event, int cancelled);
    FalconPlayer *(*eventPlayer)(FalconEvent *event);
    const char *(*eventMessage)(FalconEvent *event);
    void (*eventSetMessage)(FalconEvent *event, const char *message);

    int (*registerCommand)(FalconPlugin *plugin, const FalconCommandDescriptor *descriptor);
    const char *(*senderName)(FalconCommandSender *sender);
    FalconPlayer *(*senderPlayer)(FalconCommandSender *sender);
    void (*senderSendMessage)(FalconCommandSender *sender, const char *message);

    /* delay 0 runs on the next tick; period 0 runs once */
    uint64_t (*scheduleTask)(FalconPlugin *plugin, FalconTask task, void *userData, uint64_t delayTicks,
                             uint64_t periodTicks);
    /* work on the shared worker thread, then done on the server thread, exactly once, even after a disable */
    uint64_t (*runAsync)(FalconPlugin *plugin, FalconTask work, FalconTask done, void *userData);
    /* scheduled tasks only: an async job always runs */
    void (*cancelTask)(uint64_t task);

    FalconEntity *(*eventEntity)(FalconEvent *event);
    FalconEntity *(*eventAttacker)(FalconEvent *event);
    FalconBlockPos (*eventBlockPosition)(FalconEvent *event);
    uint32_t (*eventBlockFace)(FalconEvent *event);
    const char *(*eventBlockName)(FalconEvent *event);
    double (*eventAmount)(FalconEvent *event);
    /* NaN and infinities are refused; each event clamps the value to what the game accepts */
    void (*eventSetAmount)(FalconEvent *event, double amount);
    const char *(*eventCause)(FalconEvent *event);
    FalconVec3 (*eventFrom)(FalconEvent *event);
    FalconVec3 (*eventTo)(FalconEvent *event);
    /* NaN and infinities are refused */
    void (*eventSetTo)(FalconEvent *event, FalconVec3 position);
    /* A snapshot of the event's item, borrowed for the event: changing it changes nothing in the game, except on
       ITEM_SPAWN where it is the stack about to drop. */
    FalconItem *(*eventItem)(FalconEvent *event);
    uint32_t (*eventPacketId)(FalconEvent *event);
    const uint8_t *(*eventPacketData)(FalconEvent *event, uint32_t *length);
    /* does nothing where the bytes are only shown: WORLD_SOUND, WORLD_PARTICLE, PLAYER_LOGIN_ATTEMPT */
    void (*eventSetPacketData)(FalconEvent *event, const uint8_t *data, uint32_t length);

    FalconEntity *(*playerEntity)(FalconPlayer *player);
    FalconPlayer *(*entityPlayer)(FalconEntity *entity);
    const char *(*entityType)(FalconEntity *entity);
    uint64_t (*entityRuntimeId)(FalconEntity *entity);
    FalconLevel *(*entityLevel)(FalconEntity *entity);
    FalconVec3 (*entityPosition)(FalconEntity *entity);
    FalconVec3 (*entityRotation)(FalconEntity *entity);
    void (*entityTeleport)(FalconEntity *entity, FalconLevel *level, FalconVec3 position);
    FalconVec3 (*entityMotion)(FalconEntity *entity);
    void (*entitySetMotion)(FalconEntity *entity, FalconVec3 motion);
    float (*entityHealth)(FalconEntity *entity);
    float (*entityMaxHealth)(FalconEntity *entity);
    void (*entitySetHealth)(FalconEntity *entity, float health);
    int (*entityIsAlive)(FalconEntity *entity);
    int (*entityDamage)(FalconEntity *entity, float amount, const char *cause, FalconEntity *attacker);
    void (*entityKill)(FalconEntity *entity);
    void (*entityRemove)(FalconEntity *entity);
    const char *(*entityNameTag)(FalconEntity *entity);
    void (*entitySetNameTag)(FalconEntity *entity, const char *nameTag);
    int (*entityIsOnFire)(FalconEntity *entity);
    void (*entitySetOnFire)(FalconEntity *entity, uint32_t ticks);
    uint32_t (*levelEntityCount)(FalconLevel *level);
    FalconEntity *(*levelEntity)(FalconLevel *level, uint32_t index);

    FalconGameMode (*playerGameMode)(FalconPlayer *player);
    void (*playerSetGameMode)(FalconPlayer *player, FalconGameMode gameMode);
    const char *(*playerXuid)(FalconPlayer *player);
    const char *(*playerUuid)(FalconPlayer *player);
    const char *(*playerAddress)(FalconPlayer *player);
    void (*playerSendTitle)(FalconPlayer *player, const char *title, const char *subtitle);
    void (*playerSendActionBar)(FalconPlayer *player, const char *message);
    float (*playerFood)(FalconPlayer *player);
    void (*playerSetFood)(FalconPlayer *player, float food);
    int32_t (*playerXpLevel)(FalconPlayer *player);
    void (*playerSetXpLevel)(FalconPlayer *player, int32_t level);
    void (*playerSetOperator)(FalconPlayer *player, int operator_);

    FalconLevel *(*serverLevel)(FalconDimension dimension);
    FalconDimension (*levelDimension)(FalconLevel *level);
    const char *(*levelName)(FalconLevel *level);
    const char *(*levelGetBlock)(FalconLevel *level, FalconBlockPos position);
    const char *(*levelGetBlockStates)(FalconLevel *level, FalconBlockPos position);
    int (*levelSetBlock)(FalconLevel *level, FalconBlockPos position, const char *name, const char *statesJson);
    int (*levelBreakBlock)(FalconLevel *level, FalconBlockPos position, int dropItems);
    int (*levelIsChunkLoaded)(FalconLevel *level, int32_t chunkX, int32_t chunkZ);
    int32_t (*levelHighestBlockY)(FalconLevel *level, int32_t x, int32_t z);
    int64_t (*levelTime)(FalconLevel *level);
    void (*levelSetTime)(FalconLevel *level, int64_t time);
    int (*levelIsRaining)(FalconLevel *level);
    void (*levelSetRaining)(FalconLevel *level, int raining);
    int (*levelIsThundering)(FalconLevel *level);
    void (*levelSetThundering)(FalconLevel *level, int thundering);
    FalconVec3 (*levelSpawnPosition)(FalconLevel *level);
    FalconEntity *(*levelSpawnEntity)(FalconLevel *level, const char *identifier, FalconVec3 position);
    void (*levelDropItem)(FalconLevel *level, FalconVec3 position, FalconItem *item);
    void (*levelStrikeLightning)(FalconLevel *level, FalconVec3 position);
    void (*levelCreateExplosion)(FalconLevel *level, FalconVec3 position, float power, int breakBlocks);

    FalconItem *(*itemCreate)(const char *identifier, uint32_t count);
    FalconItem *(*itemCopy)(FalconItem *item);
    void (*itemDestroy)(FalconItem *item);
    int (*itemIsEmpty)(FalconItem *item);
    const char *(*itemIdentifier)(FalconItem *item);
    uint32_t (*itemCount)(FalconItem *item);
    void (*itemSetCount)(FalconItem *item, uint32_t count);
    int32_t (*itemDamage)(FalconItem *item);
    void (*itemSetDamage)(FalconItem *item, int32_t damage);
    const char *(*itemCustomName)(FalconItem *item);
    void (*itemSetCustomName)(FalconItem *item, const char *name);
    uint32_t (*itemLoreCount)(FalconItem *item);
    const char *(*itemLore)(FalconItem *item, uint32_t index);
    void (*itemSetLore)(FalconItem *item, const char *const *lines, uint32_t count);
    int32_t (*itemEnchantmentLevel)(FalconItem *item, uint32_t enchantment);
    void (*itemSetEnchantmentLevel)(FalconItem *item, uint32_t enchantment, int32_t level);
    uint32_t (*playerInventorySize)(FalconPlayer *player);
    FalconItem *(*playerInventoryItem)(FalconPlayer *player, uint32_t slot);
    void (*playerSetInventoryItem)(FalconPlayer *player, uint32_t slot, FalconItem *item);
    int (*playerGiveItem)(FalconPlayer *player, FalconItem *item);
    uint32_t (*playerSelectedSlot)(FalconPlayer *player);
    void (*playerSetSelectedSlot)(FalconPlayer *player, uint32_t slot);
    FalconItem *(*playerArmorItem)(FalconPlayer *player, FalconArmorSlot slot);
    void (*playerSetArmorItem)(FalconPlayer *player, FalconArmorSlot slot, FalconItem *item);
    FalconItem *(*playerOffhandItem)(FalconPlayer *player);
    void (*playerSetOffhandItem)(FalconPlayer *player, FalconItem *item);
    void (*playerClearInventory)(FalconPlayer *player);

    int (*registerPermission)(FalconPlugin *plugin, const char *node, FalconPermissionDefault defaultValue);
    int (*playerHasPermission)(FalconPlayer *player, const char *node);
    void (*playerSetPermission)(FalconPlugin *plugin, FalconPlayer *player, const char *node, int value);
    void (*playerUnsetPermission)(FalconPlugin *plugin, FalconPlayer *player, const char *node);
    int (*senderHasPermission)(FalconCommandSender *sender, const char *node);

    int (*playerSendPacket)(FalconPlayer *player, uint32_t packetId, const uint8_t *data, uint32_t length);

    int (*registerCustomItem)(FalconPlugin *plugin, const FalconCustomItemDescriptor *descriptor);
    int (*registerCustomBlock)(FalconPlugin *plugin, const FalconCustomBlockDescriptor *descriptor);
    int (*registerCustomEntity)(FalconPlugin *plugin, const FalconCustomEntityDescriptor *descriptor);

    FalconLevel *(*eventLevel)(FalconEvent *event);
    /* ENTITY_DAMAGE: the direct damage source when available, such as the attacker's projectile. */
    FalconEntity *(*eventTarget)(FalconEvent *event);
    FalconVec3 (*eventPosition)(FalconEvent *event);
    uint32_t (*eventBlockCount)(FalconEvent *event);
    FalconBlockPos (*eventBlockAt)(FalconEvent *event, uint32_t index);
    /* EXPLOSION only: positions in unloaded chunks or holding air are skipped. PISTON_EXTEND and PISTON_RETRACT
       show their blocks but do nothing here. */
    void (*eventSetBlocks)(FalconEvent *event, const FalconBlockPos *positions, uint32_t count);
    FalconGameMode (*eventGameMode)(FalconEvent *event);
    FalconGameMode (*eventPreviousGameMode)(FalconEvent *event);
    FalconDimension (*eventDimension)(FalconEvent *event);
    FalconDimension (*eventPreviousDimension)(FalconEvent *event);
    uint64_t (*eventTick)(FalconEvent *event);
    const char *(*eventSourceContainer)(FalconEvent *event);
    int32_t (*eventSourceSlot)(FalconEvent *event);
    const char *(*eventDestinationContainer)(FalconEvent *event);
    int32_t (*eventDestinationSlot)(FalconEvent *event);

    int (*registerService)(FalconPlugin *plugin, const char *name, FalconServiceHandler handler, void *userData);
    void (*unregisterService)(FalconPlugin *plugin, const char *name);
    int (*hasService)(const char *name);
    const char *(*serviceProvider)(const char *name);
    const char *(*callService)(const char *name, const char *request, int *found);
    uint64_t (*subscribeCustomEvent)(FalconPlugin *plugin, const char *name, FalconEventPriority priority,
                                     int ignoreCancelled, FalconEventHandler handler, void *userData);
    const char *(*fireCustomEvent)(FalconPlugin *plugin, const char *name, const char *data, int cancellable,
                                   int *cancelled);
    const char *(*eventName)(FalconEvent *event);
    const char *(*eventData)(FalconEvent *event);
    /* does nothing where the data is only shown: BLOCK_GROW, BLOCK_SPREAD, BLOCK_FORM, BLOCK_FADE, LEAVES_DECAY,
       PLAYER_LOGIN_ATTEMPT, GAMERULE_CHANGE. AREA_EFFECT_CLOUD_APPLY reads back its "effects" only. */
    void (*eventSetData)(FalconEvent *event, const char *data);

    int (*eventState)(FalconEvent *event);
    double (*eventPreviousAmount)(FalconEvent *event);
    const char *(*eventPreviousBlockName)(FalconEvent *event);
    int32_t (*eventChunkX)(FalconEvent *event);
    int32_t (*eventChunkZ)(FalconEvent *event);
    FalconItem *(*eventResult)(FalconEvent *event);
    /* Copies the item in. Does nothing on CRAFT_ITEM (the client already holds the output it predicted),
       PLAYER_ENCHANTING_OPTIONS (the lapis) and the outcome events. */
    void (*eventSetResult)(FalconEvent *event, FalconItem *item);

    uint32_t (*serverWorldCount)(void);
    const char *(*serverWorldName)(uint32_t index);
    const char *(*serverDefaultWorldName)(void);
    FalconLevel *(*worldLevel)(const char *world, FalconDimension dimension);
    int (*serverLoadWorld)(const char *name, int create, const char *seed);
    int (*serverUnloadWorld)(const char *name);
    const char *(*eventWorldName)(FalconEvent *event);
    const char *(*eventPreviousWorldName)(FalconEvent *event);

    const char *(*eventAddress)(FalconEvent *event);
    const char *(*eventTransport)(FalconEvent *event);
    uint64_t (*eventClientGuid)(FalconEvent *event);
    uint32_t (*eventMtuSize)(FalconEvent *event);
    const char *(*eventClientData)(FalconEvent *event);
    const char *(*eventClientDataField)(FalconEvent *event, const char *key);

    uint32_t (*playerSendForm)(FalconPlayer *player, const char *formJson);
    int (*playerTransfer)(FalconPlayer *player, const char *address, uint32_t port);
    uint32_t (*eventFormId)(FalconEvent *event);
    const char *(*eventFormResponse)(FalconEvent *event);
    int (*entityIsInvisible)(FalconEntity *entity);
    void (*entitySetInvisible)(FalconEntity *entity, int invisible);

    int32_t (*playerProtocolVersion)(FalconPlayer *player);

    uint32_t (*playerAddBossBar)(FalconPlayer *player, const char *title, float percent, uint32_t color);
    int (*playerUpdateBossBar)(FalconPlayer *player, uint32_t bar, const char *title, float percent, uint32_t color);
    int (*playerRemoveBossBar)(FalconPlayer *player, uint32_t bar);

    int64_t (*mapCreateImage)(FalconLevel *level, const uint8_t *rgba, uint32_t length);
    uint32_t (*mapCreateImageGrid)(FalconLevel *level, const uint8_t *rgba, uint32_t length, uint32_t width,
                                   uint32_t height, uint32_t columns, uint32_t rows, FalconImageFit fit,
                                   int64_t *mapIds, uint32_t capacity, uint32_t *outColumns, uint32_t *outRows);
    uint32_t (*mapCreateImageGridFromPng)(FalconLevel *level, const uint8_t *png, uint32_t length, uint32_t columns,
                                          uint32_t rows, FalconImageFit fit, int64_t *mapIds, uint32_t capacity,
                                          uint32_t *outColumns, uint32_t *outRows);
    int (*mapPlaceImageGrid)(FalconLevel *level, FalconBlockPos topLeft, uint32_t facing, const int64_t *mapIds,
                             uint32_t count, uint32_t columns, uint32_t rows, int glowing);
    int (*mapUpdateImage)(FalconLevel *level, int64_t mapId, uint32_t x, uint32_t y, uint32_t width,
                          uint32_t height, const uint8_t *rgba, uint32_t length);
    int (*mapIsImage)(FalconLevel *level, int64_t mapId);
    int (*playerGiveMap)(FalconPlayer *player, int64_t mapId);
    const char *(*mapLastError)(void);
    int (*mapDeleteImage)(FalconLevel *level, int64_t mapId);

    int (*entityAddEffect)(FalconEntity *entity, FalconEffectType type, int32_t duration, int32_t amplifier,
                           int showParticles);
    int (*entityRemoveEffect)(FalconEntity *entity, FalconEffectType type);
    int (*entityEffect)(FalconEntity *entity, FalconEffectType type, FalconEffect *out);
    uint32_t (*entityEffectCount)(FalconEntity *entity);
    int (*entityEffectAt)(FalconEntity *entity, uint32_t index, FalconEffect *out);
    void (*entityClearEffects)(FalconEntity *entity);
    uint32_t (*entityAttributeCount)(FalconEntity *entity);
    const char *(*entityAttributeName)(FalconEntity *entity, uint32_t index);
    int (*entityAttribute)(FalconEntity *entity, const char *name, FalconAttribute *out);
    int (*entitySetAttribute)(FalconEntity *entity, const char *name, float value);
    void (*playerPlaySound)(FalconPlayer *player, const char *sound, FalconVec3 position, float volume, float pitch);
    void (*levelPlaySound)(FalconLevel *level, const char *sound, FalconVec3 position, float volume, float pitch);
    void (*playerStopSound)(FalconPlayer *player, const char *sound);
    void (*playerSpawnParticle)(FalconPlayer *player, const char *particle, FalconVec3 position);
    void (*levelSpawnParticle)(FalconLevel *level, const char *particle, FalconVec3 position);

    int (*scoreboardAddObjective)(const char *name, const char *displayName);
    int (*scoreboardRemoveObjective)(const char *name);
    uint32_t (*scoreboardObjectiveCount)(void);
    const char *(*scoreboardObjectiveName)(uint32_t index);
    const char *(*scoreboardObjectiveDisplayName)(const char *objective);
    int (*scoreboardEntityScore)(const char *objective, FalconEntity *entity, int32_t *score);
    int (*scoreboardSetEntityScore)(const char *objective, FalconEntity *entity, int32_t score);
    int (*scoreboardResetEntityScore)(const char *objective, FalconEntity *entity);
    int (*scoreboardFakePlayerScore)(const char *objective, const char *name, int32_t *score);
    int (*scoreboardSetFakePlayerScore)(const char *objective, const char *name, int32_t score);
    int (*scoreboardResetFakePlayerScore)(const char *objective, const char *name);
    uint32_t (*scoreboardScoreCount)(const char *objective);
    const char *(*scoreboardScoreAt)(const char *objective, uint32_t index, int32_t *score);
    FalconEntity *(*scoreboardScoreEntity)(const char *objective, uint32_t index);
    int (*scoreboardSetDisplay)(FalconDisplaySlot slot, const char *objective, int ascending);
    const char *(*scoreboardDisplayObjective)(FalconDisplaySlot slot);

    uint32_t (*levelContainerSize)(FalconLevel *level, FalconBlockPos position);
    FalconItem *(*levelContainerItem)(FalconLevel *level, FalconBlockPos position, uint32_t slot);
    int (*levelSetContainerItem)(FalconLevel *level, FalconBlockPos position, uint32_t slot, FalconItem *item);
    const char *(*levelSignText)(FalconLevel *level, FalconBlockPos position, FalconSignSide side);
    int (*levelSetSignText)(FalconLevel *level, FalconBlockPos position, FalconSignSide side, const char *text);
    uint32_t (*playerEnderChestSize)(FalconPlayer *player);
    FalconItem *(*playerEnderChestItem)(FalconPlayer *player, uint32_t slot);
    int (*playerSetEnderChestItem)(FalconPlayer *player, uint32_t slot, FalconItem *item);

    /* text kept on the entity or item for this plugin only, saved with it; a NULL value removes the key */
    const char *(*entityData)(FalconPlugin *plugin, FalconEntity *entity, const char *key);
    int (*entitySetData)(FalconPlugin *plugin, FalconEntity *entity, const char *key, const char *value);
    uint32_t (*entityDataCount)(FalconPlugin *plugin, FalconEntity *entity);
    const char *(*entityDataKey)(FalconPlugin *plugin, FalconEntity *entity, uint32_t index);
    const char *(*itemData)(FalconPlugin *plugin, FalconItem *item, const char *key);
    int (*itemSetData)(FalconPlugin *plugin, FalconItem *item, const char *key, const char *value);
    uint32_t (*itemDataCount)(FalconPlugin *plugin, FalconItem *item);
    const char *(*itemDataKey)(FalconPlugin *plugin, FalconItem *item, uint32_t index);
    const uint8_t *(*itemNbt)(FalconItem *item, uint32_t *length);
    int (*itemSetNbt)(FalconItem *item, const uint8_t *data, uint32_t length);
    const uint8_t *(*entityNbt)(FalconEntity *entity, uint32_t *length);

    int (*commandAddOverload)(FalconPlugin *plugin, const char *command, const FalconCommandParameter *parameters,
                              uint32_t count);
    int (*serverExecuteCommand)(const char *commandLine);
    int (*playerExecuteCommand)(FalconPlayer *player, const char *commandLine);
    int (*registerRecipe)(FalconPlugin *plugin, const FalconRecipeDescriptor *descriptor);
    int (*removeRecipe)(const char *identifier);

    uint32_t (*levelGameRuleCount)(FalconLevel *level);
    const char *(*levelGameRuleName)(FalconLevel *level, uint32_t index);
    const char *(*levelGameRule)(FalconLevel *level, const char *name);
    int (*levelSetGameRule)(FalconLevel *level, const char *name, const char *value);
    FalconDifficulty (*serverDifficulty)(void);
    int (*serverSetDifficulty)(FalconDifficulty difficulty);
    const char *(*levelBiome)(FalconLevel *level, FalconBlockPos position);
    int (*levelRaycastBlock)(FalconLevel *level, FalconVec3 origin, FalconVec3 direction, double maxDistance,
                             int includeLiquids, int includePassable, FalconBlockHit *out);
    FalconEntity *(*levelRaycastEntity)(FalconLevel *level, FalconVec3 origin, FalconVec3 direction, double maxDistance,
                                        FalconEntity *except, double *distance);
    uint32_t (*levelEntitiesInBox)(FalconLevel *level, FalconVec3 from, FalconVec3 to, FalconEntity **entities,
                                   uint32_t capacity);
    int (*levelPlaceStructure)(FalconLevel *level, const char *structure, FalconBlockPos position, uint32_t rotation,
                               FalconMirror mirror, int includeEntities, float integrity);
    int (*levelAddTickingArea)(FalconLevel *level, const char *name, FalconBlockPos from, FalconBlockPos to,
                               int preload);
    int (*levelRemoveTickingArea)(FalconLevel *level, const char *name);
    uint32_t (*levelTickingAreaCount)(FalconLevel *level);
    const char *(*levelTickingAreaName)(FalconLevel *level, uint32_t index);

    FalconItem *(*entityEquipment)(FalconEntity *entity, FalconEquipmentSlot slot);
    int (*entitySetEquipment)(FalconEntity *entity, FalconEquipmentSlot slot, FalconItem *item);
    FalconEntity *(*entityVehicle)(FalconEntity *entity);
    uint32_t (*entityPassengerCount)(FalconEntity *entity);
    FalconEntity *(*entityPassenger)(FalconEntity *entity, uint32_t index);
    int (*entityMount)(FalconEntity *rider, FalconEntity *vehicle);
    void (*entityDismount)(FalconEntity *rider);
    void (*entityEjectPassengers)(FalconEntity *vehicle);
    uint32_t (*entityTagCount)(FalconEntity *entity);
    const char *(*entityTag)(FalconEntity *entity, uint32_t index);
    int (*entityHasTag)(FalconEntity *entity, const char *tag);
    int (*entityAddTag)(FalconEntity *entity, const char *tag);
    int (*entityRemoveTag)(FalconEntity *entity, const char *tag);
    FalconEntity *(*entityAttackTarget)(FalconEntity *entity);
    int (*entitySetAttackTarget)(FalconEntity *entity, FalconEntity *target);

    int (*playerSpawnPoint)(FalconPlayer *player, FalconBlockPos *position, FalconDimension *dimension);
    int (*playerSetSpawnPoint)(FalconPlayer *player, FalconLevel *level, FalconBlockPos position);
    void (*playerClearSpawnPoint)(FalconPlayer *player);
    const char *(*playerLanguage)(FalconPlayer *player);
    int32_t (*playerDeviceOs)(FalconPlayer *player);
    const char *(*playerSkinId)(FalconPlayer *player);
    const uint8_t *(*playerSkinImage)(FalconPlayer *player, uint32_t *width, uint32_t *height, uint32_t *length);
    int (*playerSetCamera)(FalconPlayer *player, const char *preset, const FalconVec3 *position,
                           const FalconVec3 *rotation, float easeTime, FalconCameraEase ease);
    int (*playerFadeCamera)(FalconPlayer *player, float fadeIn, float hold, float fadeOut, uint32_t color);
    void (*playerClearCamera)(FalconPlayer *player);
    int32_t (*playerItemCooldown)(FalconPlayer *player, FalconItem *item);
    int (*playerStartItemCooldown)(FalconPlayer *player, FalconItem *item, int32_t ticks);

    int (*serverBan)(const char *name, const char *reason, const char *source);
    int (*serverPardon)(const char *name);
    int (*serverIsBanned)(const char *name);
    uint32_t (*serverBanCount)(void);
    const char *(*serverBannedName)(uint32_t index);
    int (*serverBanIp)(const char *address, const char *reason, const char *source);
    int (*serverPardonIp)(const char *address);
    int (*serverIsIpBanned)(const char *address);
    uint32_t (*serverIpBanCount)(void);
    const char *(*serverBannedIp)(uint32_t index);
    int (*serverAllowListAdd)(const char *name);
    int (*serverAllowListRemove)(const char *name);
    uint32_t (*serverAllowListCount)(void);
    const char *(*serverAllowListName)(uint32_t index);
    int (*serverAllowListEnabled)(void);
    void (*serverSetAllowListEnabled)(int enabled);
    const char *(*serverMotd)(void);
    void (*serverSetMotd)(const char *motd);
    uint32_t (*serverMaxPlayers)(void);
    int (*serverSetMaxPlayers)(uint32_t maxPlayers);
    double (*serverTps)(void);
    double (*serverMillisecondsPerTick)(void);
    void (*serverShutdown)(void);
    uint32_t (*serverPluginCount)(void);
    const char *(*serverPluginName)(uint32_t index);
    const char *(*serverPluginVersion)(const char *name);
    int (*serverPluginEnabled)(const char *name);

    int (*eventEffect)(FalconEvent *event, FalconEffect *out);

    int (*entitySetNbt)(FalconEntity *entity, const uint8_t *data, uint32_t length);
    int (*playerSetSkin)(FalconPlayer *player, const char *skinId, const uint8_t *rgba, uint32_t length,
                         uint32_t width, uint32_t height);

    FalconPlayer *(*serverSpawnSimulatedPlayer)(const char *name, FalconLevel *level, FalconVec3 position, float yaw,
                                               FalconGameMode gameMode);
    int (*playerIsSimulated)(FalconPlayer *player);
    int (*playerRemoveSimulated)(FalconPlayer *player);

    int64_t (*playerUniqueId)(FalconPlayer *player);

    /* PLAYER_JOIN and PLAYER_QUIT: 1 while the message is still the game's own, which each client translates;
       eventMessage gives it in English */
    int (*eventMessageIsDefault)(FalconEvent *event);
    /* the other names a command of this plugin answers to, in place of the ones set before */
    int (*commandSetAliases)(FalconPlugin *plugin, const char *command, const char *const *aliases, uint32_t count);
    /* says one line in the public chat as the player, as if they typed it: the chat events fire; 0 when the player
       is not in the world or the line is empty */
    int (*playerChat)(FalconPlayer *player, const char *message);

    /* the entity or player with that runtime id, NULL once it is gone: a handle kept across ticks is checked so */
    FalconEntity *(*serverEntity)(uint64_t runtimeId);

    /* the window's id, 0 while the player has another window open or for a size of 0 */
    uint32_t (*playerOpenWindow)(FalconPlugin *plugin, FalconPlayer *player, const FalconWindowDescriptor *descriptor);
    /* a copy of what the slot holds now, NULL once the window closed */
    FalconItem *(*playerWindowItem)(FalconPlayer *player, uint32_t window, uint32_t slot);
    int (*playerSetWindowItem)(FalconPlayer *player, uint32_t window, uint32_t slot, FalconItem *item);
    void (*playerCloseWindow)(FalconPlayer *player, uint32_t window);
    /* the id clients know a block state by, for packets a plugin builds such as UpdateBlock; 0 for an unknown block */
    uint32_t (*serverBlockNetworkId)(const char *name, const char *statesJson);

    /* 0 for an unknown identifier */
    int (*serverItemInfo)(const char *identifier, FalconItemInfo *out);
    int (*serverBlockInfo)(const char *identifier, FalconBlockInfo *out);

    /* BLOCK_BREAK, ENTITY_DEATH and PLAYER_DEATH: the items that will drop, borrowed for the event; a death with
       the keepInventory game rule drops none */
    uint32_t (*eventDropCount)(FalconEvent *event);
    FalconItem *(*eventDropAt)(FalconEvent *event, uint32_t index);
    /* what drops in their place, copied; NULL entries are skipped */
    void (*eventSetDrops)(FalconEvent *event, FalconItem *const *items, uint32_t count);
    /* the same events: the experience that will drop */
    int32_t (*eventExperience)(FalconEvent *event);
    void (*eventSetExperience)(FalconEvent *event, int32_t experience);
    /* PLAYER_DEATH: whether the player keeps their items, and their experience, as the keepInventory rule says
       until a plugin changes it */
    int (*eventKeepInventory)(FalconEvent *event);
    void (*eventSetKeepInventory)(FalconEvent *event, int keepInventory);
    int (*eventKeepExperience)(FalconEvent *event);
    void (*eventSetKeepExperience)(FalconEvent *event, int keepExperience);
    /* ENTITY_DAMAGE: the push the hit gives, horizontal and vertical; 0 for damage that pushes nothing, which
       setting does not change */
    int (*eventKnockback)(FalconEvent *event, float *horizontal, float *vertical);
    void (*eventSetKnockback)(FalconEvent *event, float horizontal, float vertical);

    /* an entity of a custom type its plugin shows to clients itself, with packets of its own: Falcon sends no spawn,
       movement or data for it, gives it no physics or AI, moves it only when told and fires no teleport event for
       that. Hits, interactions, projectiles and queries still find it. 0 for an entity of another type */
    int (*entitySetPluginDrawn)(FalconEntity *entity, int pluginDrawn);
    int (*entityIsPluginDrawn)(FalconEntity *entity);
    /* the box of an entity of a custom type, in place of its type's: what hits and projectiles aim at */
    int (*entitySetSize)(FalconEntity *entity, float width, float height);
    /* the boxes of the blocks in the box between two corners that entities collide with; writes at most capacity of
       them and gives how many there are */
    uint32_t (*levelCollisionBoxes)(FalconLevel *level, FalconVec3 from, FalconVec3 to, FalconBox *boxes,
                                    uint32_t capacity);
    /* whether the player's client holds that chunk of the player's level, so an entity in it can be shown */
    int (*playerHasChunk)(FalconPlayer *player, int32_t chunkX, int32_t chunkZ);
    /* the id clients know the item by, 0 for air, and in blockNetworkId the one of the block it places, 0 for none:
       for packets a plugin builds that carry items, such as MobEquipment */
    int32_t (*itemNetworkId)(FalconItem *item, int32_t *blockNetworkId);

    /* sends the player the commands it may run again, built anew as when it joined: after its permissions changed.
       DATA_PACKET_SEND fires for it; 0 when there is no spawned client to receive the list */
    int (*playerSendCommands)(FalconPlayer *player);
    /* queues a close after all earlier sends for this player */
    int (*playerCloseForms)(FalconPlayer *player);
    /* changes the overhead name for current and future viewers, without changing the login name */
    int (*playerSetNameTag)(FalconPlayer *player, const char *nameTag);
    /* -1: deny, 0: no explicit decision, 1: grant. Excludes defaults and operator fallback. */
    int (*playerPermissionOverride)(FalconPlayer *player, const char *node);
    /* average round-trip time in milliseconds; -1 until known */
    int (*playerPing)(FalconPlayer *player);
    /* sets the base maximum health, clamping current health if needed */
    int (*entitySetMaxHealth)(FalconEntity *entity, float maximum);

    /* Main thread. Replaces this plugin's contribution to future logins, preserving packs already offered to a
       client. Falcon copies the bytes during the call. Pass no packs and required=0 to remove the contribution.
       Returns 1 on success. Invalid archives and conflicting UUIDs leave the previous stack intact. */
    int (*resourcePacksReplace)(FalconPlugin *plugin, const FalconResourcePackDescriptor *packs, uint32_t count,
                                int required);

    int (*levelSetSpawnPosition)(FalconLevel *level, FalconBlockPos position);

    /* Login offer only. Borrowed pack data is valid until the offer is changed or the event ends. */
    uint32_t (*eventResourcePackCount)(FalconEvent *event);
    int (*eventResourcePackAt)(FalconEvent *event, uint32_t index, FalconOfferedResourcePack *pack);
    int (*eventReplaceResourcePackOffer)(FalconEvent *event, const FalconResourcePackOfferEntry *packs,
                                         uint32_t count, int required);

    /* the normal block (0) or its overlay (1) in a loaded chunk. Borrowed name and state JSON as for levelGetBlock. */
    const char *(*levelGetBlockLayer)(FalconLevel *level, FalconBlockPos position, uint32_t layer,
                                      const char **statesJson);
    int (*levelSetBlockLayer)(FalconLevel *level, FalconBlockPos position, uint32_t layer,
                              const char *name, const char *statesJson);

    int (*registerCustomItemWithComponents)(FalconPlugin *plugin, const FalconCustomItemDescriptorV2 *descriptor);

    /* Spawns a dropped item with optional initial motion and a pickup delay in ticks.
       NULL on an empty stack or a cancelled spawn. The item is copied. */
    FalconEntity *(*levelSpawnItem)(FalconLevel *level, FalconVec3 position, FalconItem *item,
                                    const FalconVec3 *motion, int32_t pickupDelay);
    /* The live dropped stack as an owned copy, or NULL for another entity type. */
    FalconItem *(*itemEntityItem)(FalconEntity *entity);
    int32_t (*itemEntityPickupDelay)(FalconEntity *entity);
    void (*itemEntitySetPickupDelay)(FalconEntity *entity, int32_t pickupDelay);

    /* Flight mode and whether the client can toggle it are independent. A game mode change restores its default. */
    int (*playerAllowFlight)(FalconPlayer *player);
    void (*playerSetAllowFlight)(FalconPlayer *player, int allowed);
    int (*playerIsFlying)(FalconPlayer *player);
    void (*playerSetFlying)(FalconPlayer *player, int flying);

    /* Main thread. Hide/show this target for one viewer, including future visibility passes. */
    void (*playerSetVisibleTo)(FalconPlayer *target, FalconPlayer *viewer, int visible);
    /* Spawn/despawn this target for one viewer. Normal visibility tracking resumes on the next update. */
    void (*playerSpawnTo)(FalconPlayer *target, FalconPlayer *viewer);
    void (*playerDespawnFrom)(FalconPlayer *target, FalconPlayer *viewer, int sendPacket);
    int (*playerIsSpawnedTo)(FalconPlayer *target, FalconPlayer *viewer);

    /* Teleport with an optional pitch, yaw and head yaw. Returns 0 when cancelled or unable to move. */
    int (*entityTeleportWithRotation)(FalconEntity *entity, FalconLevel *level, FalconVec3 position,
                                      const FalconVec3 *rotation);
    /* Redirect a teleport carrying a destination level. Returns 0 for a read-only or unsupported event. */
    int (*eventSetTeleportLevel)(FalconEvent *event, FalconLevel *level);

    /* Main thread. Makes a chunk available synchronously, loading it from storage or generating terrain. */
    int (*levelLoadChunk)(FalconLevel *level, int32_t chunkX, int32_t chunkZ);

    /* The player's body scale. Setting it updates dimensions and synchronizes current and future viewers. */
    float (*playerScale)(FalconPlayer *player);
    int (*playerSetScale)(FalconPlayer *player, float scale);

    /* Main thread. The entities and spawned players of the level the query matches; writes at most capacity of
       them and gives how many matched. 0 for a NULL query or one with a smaller size */
    uint32_t (*levelQueryEntities)(FalconLevel *level, const FalconEntityQuery *query, FalconEntity **entities,
                                   uint32_t capacity);
    /* 1 or 0; -1 for an unknown state */
    int (*entityState)(FalconEntity *entity, FalconEntityState state);
    /* Main thread. The corners in any order, every chunk loaded, less than 65536 blocks across in x and z; filter:
       the blocks replaced, NULL for all. Block entities are not created. The blocks set, -1 when nothing could be
       (unknown block, outside the world, unloaded chunk, region too large) */
    int64_t (*levelFillBlocks)(FalconLevel *level, FalconBlockPos from, FalconBlockPos to, const char *name,
                               const char *statesJson, const FalconBlockFilter *filter);
    /* Main thread. Copies the region to the one whose lower corner is destination, block entities included;
       filter: the blocks copied, NULL for all. 0 when the source is not loaded or too large (as for fill), or COPY
       overlaps */
    int (*levelCloneBlocks)(FalconLevel *level, FalconBlockPos from, FalconBlockPos to, FalconBlockPos destination,
                            FalconCloneMode mode, const FalconBlockFilter *filter);
    /* Main thread. The positions the filter lets through, in loaded chunks only (0 for a region too large, as for
       fill); writes at most capacity of them and gives how many there are */
    uint32_t (*levelGetBlocks)(FalconLevel *level, FalconBlockPos from, FalconBlockPos to,
                               const FalconBlockFilter *filter, FalconBlockPos *positions, uint32_t capacity);
    /* 0 to 15, as the block shows it (sky = 0) or the sky light alone (sky = 1); -1 outside the world or in an
       unloaded chunk */
    int32_t (*levelLightLevel)(FalconLevel *level, FalconBlockPos position, int sky);
    /* Main thread. Saves the region as a structure, in memory or in the world (saveToWorld = 1); entities come
       along when asked. A region at most 64 blocks in x and z. 0 when the identifier is taken or invalid, or the
       region is unloaded or too large. levelPlaceStructure places it */
    int (*structureSave)(const char *identifier, FalconLevel *level, FalconBlockPos from, FalconBlockPos to,
                         int includeEntities, int saveToWorld);
    /* memory and world structures go; pack ones stay */
    int (*structureDelete)(const char *identifier);
    /* memory, world and pack structures, each once; structureId reads the list the last structureCount took */
    uint32_t (*structureCount)(void);
    const char *(*structureId)(uint32_t index);
    /* Main thread. Rolls a loot table (a path such as "loot_tables/chests/simple_dungeon", the folder and the
       ".json" optional), the drops of a block or of an entity type; tool may be NULL for the bare hand. Writes owned items, at most capacity of them, and gives
       how many were rolled: the rest are dropped. 0 for an unknown table or a tool that cannot harvest the block */
    uint32_t (*lootFromTable)(const char *table, FalconItem *tool, FalconItem **items, uint32_t capacity);
    uint32_t (*lootFromBlock)(FalconLevel *level, FalconBlockPos position, FalconItem *tool, FalconItem **items,
                              uint32_t capacity);
    uint32_t (*lootFromEntityType)(const char *type, FalconItem *tool, FalconItem **items, uint32_t capacity);
    /* the times are ticks; an empty title clears it */
    int (*playerSendTitleTimed)(FalconPlayer *player, const char *title, const char *subtitle, int32_t fadeIn,
                                int32_t stay, int32_t fadeOut);
    int (*playerSendText)(FalconPlayer *player, FalconTextKind kind, const char *message);
    int (*playerSendToast)(FalconPlayer *player, const char *title, const char *message);
    /* elements NULL for every element; visible = 1 gives them back */
    int (*playerSetHudVisible)(FalconPlayer *player, int visible, const FalconHudElement *elements, uint32_t count);
    int (*playerIsHudElementHidden)(FalconPlayer *player, FalconHudElement element);
    /* the fog stack, 16 entries at most; a NULL tag files the entry as untagged. The new entry's index, -1 when
       the identifier is invalid or the stack is full */
    int32_t (*playerPushFog)(FalconPlayer *player, const char *fogId, const char *tag);
    /* the topmost entry with the tag (any entry for NULL) goes; its identifier, NULL when none did */
    const char *(*playerPopFog)(FalconPlayer *player, const char *tag);
    /* every entry with the tag goes, the whole stack for NULL */
    int (*playerRemoveFog)(FalconPlayer *player, const char *tag);
    /* a preset camera at an optional location looking at a location or an entity (one of them) */
    int (*playerSetCameraFacing)(FalconPlayer *player, const char *preset, const FalconVec3 *location,
                                 const FalconVec3 *facingLocation, FalconEntity *facingEntity, float easeTime,
                                 FalconCameraEase ease);
    /* 30 to 110 degrees; 0 gives the player's own field of view back */
    int (*playerSetCameraFov)(FalconPlayer *player, float fov, float easeTime, FalconCameraEase ease);
    /* intensity above 0, at most 4; seconds above 0 */
    int (*playerShakeCamera)(FalconPlayer *player, float intensity, float seconds, FalconCameraShake type);
    int (*playerStopCameraShake)(FalconPlayer *player);
    /* NULL detaches the camera */
    int (*playerAttachCamera)(FalconPlayer *player, FalconEntity *entity);
    int (*playerSetInputPermission)(FalconPlayer *player, FalconInputPermission category, int enabled);
    /* 1 or 0; -1 for an unknown category */
    int (*playerInputPermission)(FalconPlayer *player, FalconInputPermission category);
    /* volume 0 or more, fade in seconds; queue = 1 plays it after the current track */
    int (*playerPlayMusic)(FalconPlayer *player, const char *track, float volume, float fade, int loop, int queue);
    int (*playerStopMusic)(FalconPlayer *player, float fade);
    int (*itemFlag)(FalconItem *item, FalconItemFlag flag);
    int (*itemSetFlag)(FalconItem *item, FalconItemFlag flag, int value);
    FalconItemLock (*itemLockMode)(FalconItem *item);
    int (*itemSetLockMode)(FalconItem *item, FalconItemLock mode);
    uint32_t (*itemBlockListCount)(FalconItem *item, FalconItemBlockList list);
    const char *(*itemBlockListAt)(FalconItem *item, FalconItemBlockList list, uint32_t index);
    /* replaces the list; 0 and no change when a block is unknown */
    int (*itemSetBlockList)(FalconItem *item, FalconItemBlockList list, const char *const *blocks, uint32_t count);
    /* 0xRRGGBB, -1 for none */
    int64_t (*itemDyeColor)(FalconItem *item);
    /* -1 clears it */
    int (*itemSetDyeColor)(FalconItem *item, int64_t color);
    /* whether an enchanting table or an anvil would accept it: the item takes it, at that level, beside the ones
       it has */
    int (*itemCanEnchant)(FalconItem *item, uint32_t enchantment, int32_t level);
    /* an event of the entity's definition, such as "minecraft:become_angry"; 0 for an entity that has none */
    int (*entityTriggerEvent)(FalconEntity *entity, const char *event);
    /* an entity property as text: a number, "true"/"false" or the enum value; NULL when the entity lacks it */
    const char *(*entityProperty)(FalconEntity *entity, const char *name);
    /* the value as entityProperty gives it; 0 for an unknown property, a wrong type or a value out of bounds */
    int (*entitySetProperty)(FalconEntity *entity, const char *name, const char *value);
    int (*entityResetProperty)(FalconEntity *entity, const char *name);
    int (*entityApplyImpulse)(FalconEntity *entity, FalconVec3 impulse);
    /* x and z the horizontal push, vertical the upward speed it ends with */
    int (*entityApplyKnockback)(FalconEntity *entity, double x, double z, double vertical);
    /* turns the entity, a player from its eyes, towards the point */
    int (*entityLookAt)(FalconEntity *entity, FalconVec3 target);
    int (*entitySetRotation)(FalconEntity *entity, float pitch, float yaw);
    /* an animation of the entity's resource pack, such as "animation.player.wave" */
    int (*entityPlayAnimation)(FalconEntity *entity, const char *animation);
    /* runs a command as the entity, where it is; how many targets it worked on, -1 for a syntax, permission or
       unknown command error */
    int32_t (*entityExecuteCommand)(FalconEntity *entity, const char *commandLine);
    FalconInputMode (*playerInputMode)(FalconPlayer *player);
    int (*playerButtonPressed)(FalconPlayer *player, FalconInputButton button);
    /* the movement input, each axis in [-1, 1] */
    int (*playerMovementVector)(FalconPlayer *player, float *x, float *y);
    int32_t (*playerExperience)(FalconPlayer *player, FalconExperience which);
    /* the new total */
    int32_t (*playerAddExperience)(FalconPlayer *player, int32_t amount);
    /* the new level */
    int32_t (*playerAddLevels)(FalconPlayer *player, int32_t levels);
    const char *(*playerChatStyle)(FalconPlayer *player, FalconChatStyle field);
    int (*playerSetChatStyle)(FalconPlayer *player, FalconChatStyle field, const char *value);
    int (*registerCustomBlockWithComponents)(FalconPlugin *plugin, const FalconCustomBlockDescriptorV2 *descriptor);
    /* the player's flying speed, 0.05 by default; the Speed effect does not change it */
    float (*playerFlySpeed)(FalconPlayer *player);
    int (*playerSetFlySpeed)(FalconPlayer *player, float speed);
    /* ENTITY_DAMAGE: for how many ticks this hit leaves its target immune, 10 by default, 0 for not at all; -1 for
       another event. While immune only a hit stronger than the last one lands, for the difference. A hit that does
       not land leaves the ticks as they were. A negative number sets 0 */
    int32_t (*eventImmunityTicks)(FalconEvent *event);
    void (*eventSetImmunityTicks)(FalconEvent *event, int32_t ticks);
    /* what is left of the immunity of an entity or a player, 0 for none. Setting 0 lets the next hit land in full;
       ticks given to one that was not hit stop nothing: every hit is stronger than none */
    int32_t (*entityImmunityTicks)(FalconEntity *entity);
    void (*entitySetImmunityTicks)(FalconEntity *entity, int32_t ticks);
    /* Main thread. Shows a block to this player alone, the world keeps its own: layer 0, or 1 for the water in it;
       statesJson as for levelSetBlock. The player's movement collides with what it is shown, nobody else's does. It
       lasts until playerResetBlock or until the server sends the real block again: the block changes, the player
       clicks or breaks it, its chunk leaves the view. 0 for an unknown block, a position outside the world or a
       chunk the player was not sent */
    int (*playerSendBlock)(FalconPlayer *player, FalconBlockPos position, uint32_t layer, const char *name,
                           const char *statesJson);
    /* Main thread. Shows the world's block again, both layers; 0 outside the world or in a chunk the player was not
       sent */
    int (*playerResetBlock)(FalconPlayer *player, FalconBlockPos position);

    /* the texts of this plugin in one language, as the content of a .lang file ("key=text" lines, %s or %1$s for the
       parameters). The same language again replaces them, an empty content takes them back. A language without the
       text falls back to its main variant, then to en_US. The texts of a pack and of the server's languages folder go
       first, so a server can reword a plugin */
    int (*registerTranslations)(FalconPlugin *plugin, const char *locale, const char *content);
    /* a message as text in one language (playerLanguage gives a player's), for a form, a title or an item; NULL for an
       invalid message */
    const char *(*translate)(const char *locale, const FalconMessagePart *parts, uint32_t count);
    /* 0 for an invalid message */
    int (*playerSendTranslated)(FalconPlayer *player, const FalconMessagePart *parts, uint32_t count);
    int (*senderSendTranslated)(FalconCommandSender *sender, const FalconMessagePart *parts, uint32_t count);
    int (*broadcastTranslated)(const FalconMessagePart *parts, uint32_t count);

    /* A channel is a named audience, such as a faction or the staff: a message sent to it reaches the players that hold
       its permission and those added with channelAddPlayer. A NULL or empty permission leaves only the latter; one
       nobody registered belongs to the operators. prefix, which may be NULL, goes before the names in its chat. 0 for an
       empty name or one already taken. The channel goes when the plugin is disabled */
    int (*registerChannel)(FalconPlugin *plugin, const char *name, const char *permission, const char *prefix);
    /* only a channel of this plugin */
    int (*unregisterChannel)(FalconPlugin *plugin, const char *name);
    uint32_t (*channelCount)(void);
    const char *(*channelName)(uint32_t index);
    /* until the player leaves the server; 0 for an unknown channel */
    int (*channelAddPlayer)(const char *channel, FalconPlayer *player);
    /* takes channelAddPlayer back, 0 when there was nothing to take: the permission still opens the channel */
    int (*channelRemovePlayer)(const char *channel, FalconPlayer *player);
    int (*channelHasPlayer)(const char *channel, FalconPlayer *player);
    /* how many players it reached, -1 for an unknown channel or an invalid message */
    int32_t (*channelSendMessage)(const char *channel, const char *message);
    int32_t (*channelSendTranslated)(const char *channel, const FalconMessagePart *parts, uint32_t count);
    /* what the player types goes to that channel from now on, NULL or "" for the public chat again; 0 for a channel
       that does not reach the player. Once the channel is closed to them, their next message is not sent: they are told,
       and their chat is public again */
    int (*playerSetChatChannel)(FalconPlayer *player, const char *channel);
    /* NULL for the public chat */
    const char *(*playerChatChannel)(FalconPlayer *player);
    /* PLAYER_CHAT and PLAYER_CHAT_AFTER: the channel the message is said in, NULL for the public chat. PLAYER_CHAT comes
       for channels too: a plugin that copies the chat elsewhere has to look, or it gives away what was said to a few */
    const char *(*eventChatChannel)(FalconEvent *event);

    /* Gives one mob or player a component, such as "minecraft:rideable", over the ones of its definition and saved with
       it; the others of its kind keep theirs. json is the component as an entity file of a behavior pack writes it, at
       most 32 KiB; NULL hides the one of the definition instead, such as "minecraft:behavior.panic". The same name again
       replaces it. Only what the server does for packs has an effect. 0 for another entity, a name without a namespace
       or a json that is not an object. It is a setting, not a value to animate: every different text is kept until the
       server stops, and beyond 16 MiB of them new ones are refused */
    int (*entitySetComponent)(FalconEntity *entity, const char *name, const char *json);
    /* takes back what entitySetComponent gave or hid: the one of the definition counts again; 0 for nothing to take */
    int (*entityRemoveComponent)(FalconEntity *entity, const char *name);
    /* whether a component is active, from the definition or given */
    int (*entityHasComponent)(FalconEntity *entity, const char *name);
    /* the json given under that name, "null" for a hidden one; NULL when entitySetComponent gave nothing */
    const char *(*entityOwnComponent)(FalconEntity *entity, const char *name);
    uint32_t (*entityOwnComponentCount)(FalconEntity *entity);
    const char *(*entityOwnComponentName)(FalconEntity *entity, uint32_t index);

    /* Seconds from now, 0 for permanent. Replaces an existing mute, including its reason. */
    int (*serverMute)(const char *name, uint32_t seconds, const char *reason, const char *source);
    int (*serverUnmute)(const char *name);
    int (*serverIsMuted)(const char *name);
    uint32_t (*serverMuteCount)(void);
    const char *(*serverMutedName)(uint32_t index);

    /* Little-endian .mcstructure file contents, at most 64 MiB. Never replaces an existing identifier. */
    int (*levelImportStructure)(FalconLevel *level, const char *identifier, const uint8_t *data, uint32_t length,
                                int saveToWorld);
    int (*levelDeleteStructure)(FalconLevel *level, const char *identifier);

    /* Shows or replaces this player's private sidebar, top to bottom. The title must be nonempty. The title
       and each line take at most FALCON_SCOREBOARD_MAX_TEXT_BYTES bytes each, up to FALCON_SCOREBOARD_MAX_LINES
       lines. Returns 0 for invalid input or a player without a spawned client. */
    int (*playerSendScoreboard)(FalconPlayer *player, const char *title, const char *const *lines, uint32_t count);
    /* Restores the current server sidebar. Returns 0 if this plugin has no sidebar on the player. */
    int (*playerRemoveScoreboard)(FalconPlayer *player);

    /* True only while the calling plugin owns the player's personal sidebar. */
    int (*playerHasScoreboard)(FalconPlayer *player);
    /* Replace one existing zero-based row. An identical value succeeds without sending packets.
       Returns 0 for an invalid index or text, a missing client or a sidebar owned by another plugin. */
    int (*playerSetScoreboardLine)(FalconPlayer *player, uint32_t index, const char *text);

    /* Effective chunk streaming radius in chunks, or 0 for an invalid player. */
    int32_t (*playerViewDistance)(FalconPlayer *player);
    float (*playerSaturation)(FalconPlayer *player);
    float (*playerExhaustion)(FalconPlayer *player);

    /* Effective server stack limit, including custom items. Returns 0 for an empty or invalid item. */
    uint32_t (*itemMaxStackSize)(FalconItem *item);
    /* Maximum durability, including custom items. Returns 0 for an empty, invalid or non-durable item. */
    uint32_t (*itemMaxDurability)(FalconItem *item);

    /* Inclusive build limits for the level's dimension. Returns 0 for an invalid level. */
    int32_t (*levelMinHeight)(FalconLevel *level);
    int32_t (*levelMaxHeight)(FalconLevel *level);
    /* Scans layer 0 from the top of the column, for a solid block or any non-air block.
       Writes y and returns 1 on a match. Returns 0 without writing y if none is found or the chunk is unloaded. */
    int (*levelTopBlockY)(FalconLevel *level, int32_t x, int32_t z, int solidOnly, int32_t *y);

    /* Squared 3D distance between positions in the same level. Returns -1 for different levels or invalid handles. */
    double (*entityDistanceSquared)(FalconEntity *entity, FalconEntity *other);
    /* Current collision dimensions in blocks. Width is the larger horizontal extent. Returns 0 if unavailable. */
    float (*entityWidth)(FalconEntity *entity);
    float (*entityHeight)(FalconEntity *entity);
    /* Main thread for all of these. An empty container of 1 to FALCON_CONTAINER_MAX_SIZE slots, NULL for another size */
    FalconContainer *(*containerCreate)(FalconPlugin *plugin, uint32_t size);
    /* closes the screens showing it first, their close handlers still run; 0 for a container of another plugin */
    int (*containerDestroy)(FalconPlugin *plugin, FalconContainer *container);
    /* 0 once it is destroyed */
    uint32_t (*containerSize)(FalconContainer *container);
    /* a copy of what the slot holds now, to free with itemDestroy */
    FalconItem *(*containerItem)(FalconContainer *container, uint32_t slot);
    /* every player looking at it sees the change at the end of the tick */
    int (*containerSetItem)(FalconContainer *container, uint32_t slot, FalconItem *item);
    /* whether the player's game version has the virtual container screen, 1.26.70 and up */
    int (*playerSupportsContainers)(FalconPlayer *player);
    /* shows the container in the game's own chest style screen, without a block or an entity behind it. title may be a
       localization key, NULL for none. onClose may be NULL. Moves in it fire INVENTORY_TRANSACTION with the "container"
       source or destination, which can refuse them */
    FalconContainerOpenResult (*playerOpenContainer)(FalconPlugin *plugin, FalconPlayer *player,
                                                     FalconContainer *container, const char *title,
                                                     FalconContainerCloseHandler onClose, void *userData);
    /* playerOpenWindow with the slots of a container, for older game versions and for screens other than a chest:
       descriptor->size is ignored. Returns the window, 0 while another one is open */
    uint32_t (*playerOpenContainerWindow)(FalconPlugin *plugin, FalconPlayer *player, FalconContainer *container,
                                          const FalconWindowDescriptor *descriptor);
    /* closes the player's screen on that container, opened either way; 0 when there is none or it is closing already.
       The close handler of playerOpenContainer waits for the client's answer */
    int (*playerCloseContainer)(FalconPlayer *player, FalconContainer *container);

    /* The permission node a sender needs for a command of this plugin, or for one of its overloads: overload counts
       from 0 in the order commandAddOverload added them, -1 is the whole command. Without the node the client is not
       shown it and the server refuses the line before the handler runs. An empty node takes it off. */
    int (*commandSetPermission)(FalconPlugin *plugin, const char *command, int32_t overload, const char *node);
    /* The line of the running command from argument first on, spaces and quotes as typed. NULL without that argument.
       Only inside a command handler. */
    const char *(*senderArgumentText)(FalconCommandSender *sender, uint32_t first);

    /* registerCustomEntity with components; componentsSize 0 is registerCustomEntity. Returns 0 when they are no JSON
       object or longer than FALCON_CUSTOM_ENTITY_COMPONENTS_MAX_BYTES */
    int (*registerCustomEntityWithComponents)(FalconPlugin *plugin, const FalconCustomEntityDescriptorV2 *descriptor);

    /* Main thread. A world generator for the overworld of worlds made with it, until its plugin is disabled. Returns 0
       for a taken or invalid name, an unknown block, state or biome: the log says which. Register it in onEnable: a
       world of worlds-autoload that needs it loads right after. */
    int (*registerGenerator)(FalconPlugin *plugin, const FalconGeneratorDescriptor *descriptor);
    /* Main thread. Creates and loads a world whose overworld comes from that generator: one registerGenerator added,
       "flat" or "void". The world keeps the name of its generator, serverLoadWorld needs nothing more, and refuses the
       world while no plugin registers it. A NULL or empty seed picks a random one. Returns 0 when a world of that name
       exists, the generator is unknown or fails its first chunk. */
    int (*serverCreateWorld)(const char *name, const char *seed, const char *generator);

    /* Main thread for all of these. Makes every player wait at a step of the join, or one of their packets, until the
       plugin answers: to load their data without blocking the server. The other packets go on meanwhile; those of the
       same kind wait behind, 64 at most. Without an answer in 30 seconds, or once the plugin is disabled, the player is
       disconnected at LOGIN and SPAWN and the packet dropped at PACKET. Returns the middleware, 0 for an invalid
       descriptor: release is not called then. */
    uint64_t (*registerMiddleware)(FalconPlugin *plugin, const FalconMiddlewareDescriptor *descriptor);
    /* the same for one player, until they leave */
    uint64_t (*playerRegisterMiddleware)(FalconPlugin *plugin, FalconPlayer *player,
                                         const FalconMiddlewareDescriptor *descriptor);
    /* 0 for a middleware of another plugin or one already gone. What still waits for it is dropped. */
    int (*removeMiddleware)(FalconPlugin *plugin, uint64_t middleware);
    /* reason is what DISCONNECT shows, NULL for none. Returns 0 for a token answered already or whose player left. */
    int (*middlewareSettle)(FalconPlugin *plugin, uint64_t token, FalconMiddlewareResult result, const char *reason);

    /* registerService with values instead of a text, and the same names: nothing is copied or converted on the way.
       unregisterService ends it. callService reaches it too, with the request as its one TEXT. */
    int (*registerServiceValues)(FalconPlugin *plugin, const char *name, FalconServiceValueHandler handler,
                                 void *userData);
    /* Calls reply, which may be NULL, before it returns. A service of registerService gets a lone TEXT as it is, none as
       an empty text, and anything else as a JSON array; its answer is a TEXT. Returns 0 when there was no answer: no such
       service, a failed one, more than 255 arguments, or an object for a service that takes a text. */
    int (*callServiceValues)(const char *name, const FalconServiceValue *arguments, uint32_t count,
                             FalconServiceReply reply, void *replyData);

    /* Any thread for both, the work of runAsync included: they only turn a text into another, the plugin reads and
       writes its files. configRead takes the text of a configuration file and gives {"value":{...},"lines":[1,1,3]}:
       its values as JSON, then the line of each of them, the whole file first and every list or map before what it
       holds. A text that cannot be read gives {"error":"...","line":3}, the line being 0 when it is not known. */
    const char *(*configRead)(FalconConfigFormat format, const char *text);
    /* The other way: takes {"value":{...},"comments":["","..."]}, with the comment to write above each value in the
       order of the lines above, "" for none; comments may be left out, and JSON has none. Gives {"text":"..."}, or
       {"error":"...","path":"..."} for what the format cannot hold, a list in INI for example. */
    const char *(*configWrite)(FalconConfigFormat format, const char *json);

    /* Main thread for all of these. Adds a recipe of a crafting table, a furnace or a brewing stand until its plugin is
       disabled; it goes before the game's own for the same items, and removeRecipe removes it. 1 to 16 tags. The
       ingredients count 1, and those of a shaped or shapeless recipe take any data. A potion of any data is given the
       item of the result and keeps its data: the result then has data -1 too. Returns 0 for a taken identifier, an
       unknown item or a tag of another type of recipe. */
    int (*registerTaggedRecipe)(FalconPlugin *plugin, const FalconRecipe *recipe);
    /* The recipes of the game, the packs and the plugins with that tag, NULL for all of them. A tag can be the name of
       a block, lit or not: "minecraft:lit_smoker" reads as "smoker". The game gives one recipe per item of an item
       tag: they are listed apart, as id, id#1, id#2. Its brewing recipes have no identifier, Falcon names them. */
    uint32_t (*recipeCount)(const char *tag);
    /* What out points to is borrowed until a recipe or a tag is added or removed. Returns 0 past the last one. */
    int (*recipeAt)(const char *tag, uint32_t index, FalconRecipe *out);
    int (*recipeFind)(const char *identifier, FalconRecipe *out);
    /* Adds a tag to a recipe of anyone, the game's included, until the plugin is disabled: with the tag of a block,
       that block makes the recipe. Returns 0 for an unknown recipe, a tag it already has or one of another type of
       recipe. */
    int (*recipeAddTag)(FalconPlugin *plugin, const char *identifier, const char *tag);
    /* Takes back a tag this plugin added, or hides one the recipe came with until the plugin is disabled. Returns 0 for
       one another plugin added. */
    int (*recipeRemoveTag)(FalconPlugin *plugin, const char *identifier, const char *tag);
} FalconServerApi;

typedef int (*FalconPluginEntry)(const FalconServerApi *api, FalconPlugin *plugin, FalconPluginCallbacks *callbacks);

#ifdef __cplusplus
}
#endif

#endif
