package falcon.api;

import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.NativeApi;
import falcon.api.internal.PluginContext;
import falcon.api.internal.Upcalls;

import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.lang.invoke.MethodHandles;
import java.nio.CharBuffer;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.Optional;
import java.util.function.BiConsumer;
import java.util.function.ToIntFunction;

public final class Player {
    public static final int SCOREBOARD_MAX_LINES = FalconAbi.SCOREBOARD_MAX_LINES;
    public static final int SCOREBOARD_MAX_TEXT_BYTES = FalconAbi.SCOREBOARD_MAX_TEXT_BYTES;

    private static final MemorySegment WINDOW_CLOSE = Upcalls.stub(MethodHandles.lookup(), "onWindowClose",
            FalconAbi.WINDOW_CLOSE_HANDLER);
    private final PluginContext mContext;
    private final MemorySegment mHandle;

    public Player(PluginContext context, MemorySegment handle) {
        mContext = context;
        mHandle = handle == null ? MemorySegment.NULL : handle;
    }

    public boolean valid() {
        return !Interop.isNull(mHandle);
    }

    public String name() {
        return Interop.string(api().playerName(mHandle));
    }

    public boolean isOperator() {
        return api().playerIsOperator(mHandle) != 0;
    }

    public void setOperator(boolean value) {
        api().playerSetOperator(mHandle, value ? 1 : 0);
    }

    public void sendMessage(String message) {
        try (Arena arena = Arena.ofConfined()) {
            api().playerSendMessage(mHandle, Interop.text(arena, message));
        }
    }

    /** In the player's language. */
    public boolean sendTranslated(Translatable message) {
        try (Arena arena = Arena.ofConfined()) {
            List<Translatable> parts = message.parts();
            return api().playerSendTranslated(mHandle, Interop.messageParts(arena, parts), parts.size()) != 0;
        }
    }

    /**
     * What the player types goes to that channel from now on, an empty name for the public chat again. False for a
     * channel that does not reach the player. Once it is closed to them, their next message is not sent: they are told,
     * and their chat is public again.
     */
    public boolean setChatChannel(String channel) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSetChatChannel(mHandle, Interop.text(arena, channel)) != 0;
        }
    }

    /** Empty for the public chat. */
    public String chatChannel() {
        return Interop.string(api().playerChatChannel(mHandle));
    }

    public void kick(String reason) {
        try (Arena arena = Arena.ofConfined()) {
            api().playerKick(mHandle, Interop.text(arena, reason));
        }
    }

    public Entity entity() {
        return new Entity(mContext, api().playerEntity(mHandle));
    }

    public GameMode gameMode() {
        return GameMode.of(api().playerGameMode(mHandle));
    }

    /** Whether the server plays this player, as one from Server#spawnSimulatedPlayer. */
    public boolean isSimulated() {
        return api().playerIsSimulated(mHandle) != 0;
    }

    /** Makes a simulated player leave as a player who disconnects; false for any other player. */
    public boolean removeSimulated() {
        return api().playerRemoveSimulated(mHandle) != 0;
    }

    public void setGameMode(GameMode gameMode) {
        api().playerSetGameMode(mHandle, gameMode.value());
    }

    public String xuid() {
        return Interop.string(api().playerXuid(mHandle));
    }

    public String uuid() {
        return Interop.string(api().playerUuid(mHandle));
    }

    public String address() {
        return Interop.string(api().playerAddress(mHandle));
    }

    /**
     * The network protocol of the player's game version, which can be older than the server's when it accepts
     * several versions.
     */
    public int protocolVersion() {
        return api().playerProtocolVersion(mHandle);
    }

    /**
     * The player's unique actor id: the one packets name the player by, such as UpdateAbilities, and the one their
     * saved data keeps from one session to the next. Not the runtime id of Entity#runtimeId.
     */
    public long uniqueId() {
        return api().playerUniqueId(mHandle);
    }

    /**
     * Shows a form built from its JSON definition and returns its id, which the matching
     * PlayerFormResponseEvent carries. Returns 0 when the form could not be sent.
     */
    public int sendForm(String formJson) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSendForm(mHandle, Interop.text(arena, formJson));
        }
    }

    /**
     * Sends the player to another server. Returns false when the address is empty or the port invalid.
     */
    public boolean transfer(String address, int port) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerTransfer(mHandle, Interop.text(arena, address), port) != 0;
        }
    }

    public boolean transfer(String address) {
        return transfer(address, 19132);
    }

    public void sendTitle(String title) {
        sendTitle(title, "");
    }

    public void sendTitle(String title, String subtitle) {
        try (Arena arena = Arena.ofConfined()) {
            api().playerSendTitle(mHandle, Interop.text(arena, title), Interop.text(arena, subtitle));
        }
    }

    /**
     * Shows or replaces the private sidebar in top-to-bottom order. The title must be nonempty.
     * The title and each line must be UTF-8 without NUL and fit in SCOREBOARD_MAX_TEXT_BYTES.
     */
    public boolean sendScoreboard(String title, List<String> lines) {
        if (lines == null || !validScoreboardText(title) || title.isEmpty()) {
            return false;
        }
        int count = lines.size();
        if (count > SCOREBOARD_MAX_LINES) {
            return false;
        }
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment values = MemorySegment.NULL;
            if (count > 0) {
                values = arena.allocate(ValueLayout.ADDRESS, count);
                for (int index = 0; index < count; index++) {
                    String line = lines.get(index);
                    if (!validScoreboardText(line)) {
                        return false;
                    }
                    values.setAtIndex(ValueLayout.ADDRESS, index, Interop.text(arena, line));
                }
            }
            return api().playerSendScoreboard(mHandle, Interop.text(arena, title), values, count) != 0;
        }
    }

    /** Whether this plugin currently owns the player's private sidebar. */
    public boolean hasScoreboard() {
        return api().playerHasScoreboard(mHandle) != 0;
    }

    /** Updates an existing line of this plugin's sidebar, counting from zero at the top. */
    public boolean setScoreboardLine(int index, String text) {
        if (index < 0 || index >= SCOREBOARD_MAX_LINES || !validScoreboardText(text)) {
            return false;
        }
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSetScoreboardLine(mHandle, index, Interop.text(arena, text)) != 0;
        }
    }

    private static boolean validScoreboardText(String text) {
        if (text == null || text.length() > SCOREBOARD_MAX_TEXT_BYTES || text.indexOf('\0') >= 0) {
            return false;
        }
        try {
            return StandardCharsets.UTF_8.newEncoder().encode(CharBuffer.wrap(text)).remaining()
                    <= SCOREBOARD_MAX_TEXT_BYTES;
        } catch (CharacterCodingException malformed) {
            return false;
        }
    }

    /** Restores the current server sidebar if this plugin still owns the player's sidebar. */
    public boolean removeScoreboard() {
        return api().playerRemoveScoreboard(mHandle) != 0;
    }

    /**
     * Shows a boss bar and returns its id. The newest bar of a player is displayed, the others wait behind it, and a
     * raid bar replaces them all while it is up. Percent goes from 0 to 1. Colors: 0 pink, 1 blue, 2 red, 3 green,
     * 4 yellow, 5 purple, 6 rebecca purple, 7 white.
     */
    public int addBossBar(String title, float percent, int color) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerAddBossBar(mHandle, Interop.text(arena, title), percent, color);
        }
    }

    public boolean updateBossBar(int bar, String title, float percent, int color) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerUpdateBossBar(mHandle, bar, Interop.text(arena, title), percent, color) != 0;
        }
    }

    public boolean removeBossBar(int bar) {
        return api().playerRemoveBossBar(mHandle, bar) != 0;
    }

    /** Gives a filled image map of this player's world; dropped at the feet when the inventory is full. */
    public boolean giveMap(long mapId) {
        return api().playerGiveMap(mHandle, mapId) != 0;
    }

    public void sendActionBar(String message) {
        try (Arena arena = Arena.ofConfined()) {
            api().playerSendActionBar(mHandle, Interop.text(arena, message));
        }
    }

    /**
     * The spawn point a bed, an anchor or /spawnpoint set; empty when the player has none.
     */
    public Optional<SpawnPoint> spawnPoint() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment position = arena.allocate(FalconAbi.BlockPos.LAYOUT);
            MemorySegment dimension = arena.allocate(ValueLayout.JAVA_INT);
            if (api().playerSpawnPoint(mHandle, position, dimension) == 0) {
                return Optional.empty();
            }
            return Optional.of(new SpawnPoint(Interop.blockPos(position),
                    Dimension.of(dimension.get(ValueLayout.JAVA_INT, 0))));
        }
    }

    public boolean setSpawnPoint(Level level, BlockPos position) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSetSpawnPoint(mHandle, level.handle(), Interop.blockPos(arena, position)) != 0;
        }
    }

    public void clearSpawnPoint() {
        api().playerClearSpawnPoint(mHandle);
    }

    /**
     * The language code of the client, such as en_US.
     */
    public String language() {
        return Interop.string(api().playerLanguage(mHandle));
    }

    /**
     * The platform number the client sent at login, in the game's own numbering.
     */
    public int deviceOs() {
        return api().playerDeviceOs(mHandle);
    }

    public String skinId() {
        return Interop.string(api().playerSkinId(mHandle));
    }

    public SkinImage skinImage() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment width = arena.allocate(ValueLayout.JAVA_INT);
            MemorySegment height = arena.allocate(ValueLayout.JAVA_INT);
            MemorySegment length = arena.allocate(ValueLayout.JAVA_INT);
            MemorySegment data = api().playerSkinImage(mHandle, width, height, length);
            int size = length.get(ValueLayout.JAVA_INT, 0);
            byte[] rgba = Interop.isNull(data) || size <= 0 ? new byte[0]
                                                           : data.reinterpret(size).toArray(ValueLayout.JAVA_BYTE);
            return new SkinImage(width.get(ValueLayout.JAVA_INT, 0), height.get(ValueLayout.JAVA_INT, 0), rgba);
        }
    }

    /**
     * Gives the player a classic skin and shows it to everyone. The image is RGBA, four bytes a pixel, at most 128
     * by 128. Returns false when the image does not have the size it announces.
     */
    public boolean setSkin(String skinId, SkinImage image) {
        try (Arena arena = Arena.ofConfined()) {
            byte[] rgba = image.rgba();
            MemorySegment bytes = rgba.length == 0 ? MemorySegment.NULL : arena.allocateFrom(ValueLayout.JAVA_BYTE,
                    rgba);
            return api().playerSetSkin(mHandle, Interop.text(arena, skinId), bytes, rgba.length, image.width(),
                    image.height()) != 0;
        }
    }

    /**
     * Switches the camera to a preset such as minecraft:free, easing over easeTime seconds when above 0.
     */
    public boolean setCamera(String preset, float easeTime, CameraEase ease) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSetCamera(mHandle, Interop.text(arena, preset), MemorySegment.NULL, MemorySegment.NULL,
                    easeTime, ease.value()) != 0;
        }
    }

    /**
     * A preset placed at a position and rotation (x pitch, y yaw, in degrees).
     */
    public boolean setCamera(String preset, Vec3 position, Vec3 rotation, float easeTime, CameraEase ease) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSetCamera(mHandle, Interop.text(arena, preset), Interop.vec3(arena, position),
                    Interop.vec3(arena, rotation), easeTime, ease.value()) != 0;
        }
    }

    /**
     * Fades the screen to a 0xRRGGBB color and back, times in seconds.
     */
    public boolean fadeCamera(float fadeIn, float hold, float fadeOut, int color) {
        return api().playerFadeCamera(mHandle, fadeIn, hold, fadeOut, color) != 0;
    }

    public void clearCamera() {
        api().playerClearCamera(mHandle);
    }

    /**
     * Ticks left on the cooldown of the item's category, 0 when it is ready.
     */
    public int itemCooldown(Item item) {
        return api().playerItemCooldown(mHandle, item.handle());
    }

    public boolean startItemCooldown(Item item, int ticks) {
        return api().playerStartItemCooldown(mHandle, item.handle(), ticks) != 0;
    }

    /**
     * Says one line in the public chat as this player, as if they typed it; the chat events fire.
     */
    public boolean chat(String message) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerChat(mHandle, Interop.text(arena, message)) != 0;
        }
    }

    /**
     * Runs a command line, without the slash, as this player, with the player's permissions.
     */
    public boolean executeCommand(String commandLine) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerExecuteCommand(mHandle, Interop.text(arena, commandLine)) != 0;
        }
    }

    public void playSound(String sound, Vec3 position) {
        playSound(sound, position, 1.0f, 1.0f);
    }

    /**
     * Plays a sound only this player hears, from a position in its level.
     */
    public void playSound(String sound, Vec3 position, float volume, float pitch) {
        try (Arena arena = Arena.ofConfined()) {
            api().playerPlaySound(mHandle, Interop.text(arena, sound), Interop.vec3(arena, position), volume, pitch);
        }
    }

    public void stopAllSounds() {
        api().playerStopSound(mHandle, MemorySegment.NULL);
    }

    public void stopSound(String sound) {
        try (Arena arena = Arena.ofConfined()) {
            api().playerStopSound(mHandle, Interop.nullableText(arena, sound));
        }
    }

    /**
     * Shows a particle effect only this player sees, in its level.
     */
    public void spawnParticle(String particle, Vec3 position) {
        try (Arena arena = Arena.ofConfined()) {
            api().playerSpawnParticle(mHandle, Interop.text(arena, particle), Interop.vec3(arena, position));
        }
    }

    public float food() {
        return api().playerFood(mHandle);
    }

    /** Effective chunk streaming radius in chunks. */
    public int viewDistance() {
        return api().playerViewDistance(mHandle);
    }

    public float saturation() {
        return api().playerSaturation(mHandle);
    }

    public float exhaustion() {
        return api().playerExhaustion(mHandle);
    }

    public void setFood(float food) {
        api().playerSetFood(mHandle, food);
    }

    public int xpLevel() {
        return api().playerXpLevel(mHandle);
    }

    public void setXpLevel(int level) {
        api().playerSetXpLevel(mHandle, level);
    }

    public PlayerInventory inventory() {
        return new PlayerInventory(mHandle);
    }

    public boolean hasPermission(String node) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerHasPermission(mHandle, Interop.text(arena, node)) != 0;
        }
    }

    public void setPermission(String node) {
        setPermission(node, true);
    }

    public void setPermission(String node, boolean value) {
        try (Arena arena = Arena.ofConfined()) {
            api().playerSetPermission(mContext.handle(), mHandle, Interop.text(arena, node), value ? 1 : 0);
        }
    }

    public void unsetPermission(String node) {
        try (Arena arena = Arena.ofConfined()) {
            api().playerUnsetPermission(mContext.handle(), mHandle, Interop.text(arena, node));
        }
    }

    public boolean sendPacket(int packetId, byte[] data) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment bytes = MemorySegment.NULL;
            if (data.length > 0) {
                bytes = arena.allocateFrom(ValueLayout.JAVA_BYTE, data);
            }
            return api().playerSendPacket(mHandle, packetId, bytes, data.length) != 0;
        }
    }

    /** Shows a block in its default state to this player alone, see {@link #sendBlock(BlockPos, String, String)}. */
    public boolean sendBlock(BlockPos position, String name) {
        return sendBlock(position, name, "");
    }

    /**
     * Shows a block to this player alone, the world keeps its own. The player's movement collides with it, nobody
     * else's does. It lasts until {@link #resetBlock} or until the server sends the real block again: the block
     * changes, the player clicks or breaks it, its chunk leaves the view. False for an unknown block, a position
     * outside the world or a chunk the player was not sent.
     */
    public boolean sendBlock(BlockPos position, String name, String statesJson) {
        return sendBlockAtLayer(position, 0, name, statesJson);
    }

    /** Layer 0 is the block, 1 the water in it. */
    public boolean sendBlockAtLayer(BlockPos position, int layer, String name, String statesJson) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSendBlock(mHandle, Interop.blockPos(arena, position), layer,
                    Interop.text(arena, name), Interop.nullableText(arena, statesJson)) != 0;
        }
    }

    /** Shows the world's block again, both layers. */
    public boolean resetBlock(BlockPos position) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerResetBlock(mHandle, Interop.blockPos(arena, position)) != 0;
        }
    }

    /**
     * Opens a plugin-owned container. Returns 0 if the player already has a window open or the size is invalid.
     * The client needs a corresponding block or entity to display the container.
     */
    public int openWindow(int containerType, BlockPos position, long actorUniqueId, int size,
                          BiConsumer<Player, Integer> onClose) {
        return openWindow(containerType, position, actorUniqueId, size, onClose,
                descriptor -> api().playerOpenWindow(mContext.handle(), mHandle, descriptor));
    }

    int openWindow(int containerType, BlockPos position, long actorUniqueId, int size,
                   BiConsumer<Player, Integer> onClose, ToIntFunction<MemorySegment> open) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment descriptor = arena.allocate(FalconAbi.WindowDescriptor.LAYOUT);
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.WindowDescriptor.CONTAINER_TYPE, containerType);
            Interop.writeBlockPos(descriptor.asSlice(FalconAbi.WindowDescriptor.POSITION, FalconAbi.BlockPos.LAYOUT),
                    position);
            descriptor.set(ValueLayout.JAVA_LONG, FalconAbi.WindowDescriptor.ACTOR_UNIQUE_ID, actorUniqueId);
            descriptor.set(ValueLayout.JAVA_INT, FalconAbi.WindowDescriptor.SIZE, size);
            MemorySegment token = MemorySegment.NULL;
            if (onClose != null) {
                token = Upcalls.register(new WindowClose(mContext, onClose));
                descriptor.set(ValueLayout.ADDRESS, FalconAbi.WindowDescriptor.ON_CLOSE, WINDOW_CLOSE);
                descriptor.set(ValueLayout.ADDRESS, FalconAbi.WindowDescriptor.USER_DATA, token);
            }
            int window = 0;
            try {
                window = open.applyAsInt(descriptor);
                return window;
            } finally {
                if (window == 0 && onClose != null) {
                    Upcalls.release(token, WindowClose.class);
                }
            }
        }
    }

    /** A copy of the slot contents, empty if the window is closed or the slot is invalid. */
    public Optional<Item> windowItem(int window, int slot) {
        return Item.adopt(api().playerWindowItem(mHandle, window, slot));
    }

    public boolean setWindowItem(int window, int slot, Item item) {
        return api().playerSetWindowItem(mHandle, window, slot, item == null ? MemorySegment.NULL : item.handle()) != 0;
    }

    public void closeWindow(int window) {
        api().playerCloseWindow(mHandle, window);
    }

    private record WindowClose(PluginContext context, BiConsumer<Player, Integer> handler) {
    }

    private static void onWindowClose(MemorySegment player, int window, MemorySegment token) {
        WindowClose close = Upcalls.release(token, WindowClose.class);
        if (close != null) {
            close.context().guard("Window close handler threw",
                    () -> close.handler().accept(new Player(close.context(), player), window));
        }
    }

    public boolean hasChunk(int chunkX, int chunkZ) {
        return api().playerHasChunk(mHandle, chunkX, chunkZ) != 0;
    }

    public boolean sendCommands() {
        return api().playerSendCommands(mHandle) != 0;
    }

    /** Whether the player may toggle flight; a game mode change restores its default. */
    public boolean allowFlight() {
        return api().playerAllowFlight(mHandle) != 0;
    }

    public void setAllowFlight(boolean allowed) {
        api().playerSetAllowFlight(mHandle, allowed ? 1 : 0);
    }

    public boolean isFlying() {
        return api().playerIsFlying(mHandle) != 0;
    }

    /** The flying speed, 0.05 by default; the Speed effect does not change it. */
    public float flySpeed() {
        return api().playerFlySpeed(mHandle);
    }

    /** False when the speed is not a finite positive number. */
    public boolean setFlySpeed(float speed) {
        return api().playerSetFlySpeed(mHandle, speed) != 0;
    }

    public void setFlying(boolean flying) {
        api().playerSetFlying(mHandle, flying ? 1 : 0);
    }

    /** The body scale; 1 is the normal size. */
    public float scale() {
        return api().playerScale(mHandle);
    }

    public boolean setScale(float scale) {
        return api().playerSetScale(mHandle, scale) != 0;
    }

    /** Hides or shows this player for one viewer, also through later visibility updates. Main thread. */
    public void setVisibleTo(Player viewer, boolean visible) {
        api().playerSetVisibleTo(mHandle, viewer.handle(), visible ? 1 : 0);
    }

    /** Spawns this player for one viewer now; normal visibility resumes on the next update. */
    public void spawnTo(Player viewer) {
        api().playerSpawnTo(mHandle, viewer.handle());
    }

    public void despawnFrom(Player viewer) {
        despawnFrom(viewer, true);
    }

    public void despawnFrom(Player viewer, boolean sendPacket) {
        api().playerDespawnFrom(mHandle, viewer.handle(), sendPacket ? 1 : 0);
    }

    public boolean isSpawnedTo(Player viewer) {
        return api().playerIsSpawnedTo(mHandle, viewer.handle()) != 0;
    }

    public boolean closeForms() {
        return api().playerCloseForms(mHandle) != 0;
    }

    public boolean setNameTag(String nameTag) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSetNameTag(mHandle, Interop.text(arena, nameTag)) != 0;
        }
    }

    /** The explicit permission decision: -1 denies, 0 is unset, and 1 grants. */
    public int permissionOverride(String node) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerPermissionOverride(mHandle, Interop.text(arena, node));
        }
    }

    /** Average round-trip time in milliseconds, or -1 until it is known. */
    public int ping() {
        return api().playerPing(mHandle);
    }

    /** Times in ticks; an empty title clears it, an empty subtitle sends none. */
    public boolean sendTitle(String title, String subtitle, int fadeIn, int stay, int fadeOut) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSendTitleTimed(mHandle, Interop.text(arena, title),
                    Interop.nullableText(arena, subtitle), fadeIn, stay, fadeOut) != 0;
        }
    }

    public boolean sendText(TextKind kind, String message) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSendText(mHandle, kind.value(), Interop.text(arena, message)) != 0;
        }
    }

    public boolean sendToast(String title, String message) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSendToast(mHandle, Interop.text(arena, title), Interop.text(arena, message)) != 0;
        }
    }

    /** Hides or gives back the listed HUD elements; none listed means all of them. */
    public boolean setHudVisible(boolean visible, HudElement... elements) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment list = MemorySegment.NULL;
            if (elements.length > 0) {
                list = arena.allocate(ValueLayout.JAVA_INT, elements.length);
                for (int index = 0; index < elements.length; index++) {
                    list.setAtIndex(ValueLayout.JAVA_INT, index, elements[index].value());
                }
            }
            return api().playerSetHudVisible(mHandle, visible ? 1 : 0, list, elements.length) != 0;
        }
    }

    public boolean isHudElementHidden(HudElement element) {
        return api().playerIsHudElementHidden(mHandle, element.value()) != 0;
    }

    /** Pushes a fog on the player's fog stack (16 at most); the entry's index, -1 when refused. */
    public int pushFog(String fogId, String tag) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerPushFog(mHandle, Interop.text(arena, fogId), Interop.nullableText(arena, tag));
        }
    }

    /** Pops the topmost fog with the tag, any fog for an empty tag. */
    public Optional<String> popFog(String tag) {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment fog = api().playerPopFog(mHandle, Interop.nullableText(arena, tag));
            return Interop.isNull(fog) ? Optional.empty() : Optional.of(Interop.string(fog));
        }
    }

    /** Removes every fog with the tag, the whole stack for an empty tag. */
    public boolean removeFog(String tag) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerRemoveFog(mHandle, Interop.nullableText(arena, tag)) != 0;
        }
    }

    /** A preset camera at an optional position (null for none) looking at a point. */
    public boolean setCameraFacing(String preset, Vec3 facing, Vec3 position, float easeTime, CameraEase ease) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSetCameraFacing(mHandle, Interop.text(arena, preset),
                    position == null ? MemorySegment.NULL : Interop.vec3(arena, position), Interop.vec3(arena, facing),
                    MemorySegment.NULL, easeTime, ease.value()) != 0;
        }
    }

    /** A preset camera at an optional position (null for none) looking at an entity. */
    public boolean setCameraFacing(String preset, Entity facing, Vec3 position, float easeTime, CameraEase ease) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSetCameraFacing(mHandle, Interop.text(arena, preset),
                    position == null ? MemorySegment.NULL : Interop.vec3(arena, position), MemorySegment.NULL,
                    facing.handle(), easeTime, ease.value()) != 0;
        }
    }

    /** 30 to 110 degrees; 0 gives the player's own field of view back. */
    public boolean setCameraFov(float fov, float easeTime, CameraEase ease) {
        return api().playerSetCameraFov(mHandle, fov, easeTime, ease.value()) != 0;
    }

    /** Intensity in (0, 4], seconds above 0. */
    public boolean shakeCamera(float intensity, float seconds, CameraShake type) {
        return api().playerShakeCamera(mHandle, intensity, seconds, type.value()) != 0;
    }

    public boolean stopCameraShake() {
        return api().playerStopCameraShake(mHandle) != 0;
    }

    /** Null detaches the camera. */
    public boolean attachCamera(Entity entity) {
        return api().playerAttachCamera(mHandle, entity == null ? MemorySegment.NULL : entity.handle()) != 0;
    }

    public boolean setInputPermission(InputPermission category, boolean enabled) {
        return api().playerSetInputPermission(mHandle, category.value(), enabled ? 1 : 0) != 0;
    }

    public boolean inputPermission(InputPermission category) {
        return api().playerInputPermission(mHandle, category.value()) == 1;
    }

    /** Plays a music track, or queues it after the current one; fade in seconds. */
    public boolean playMusic(String track, float volume, float fade, boolean loop, boolean queue) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerPlayMusic(mHandle, Interop.text(arena, track), volume, fade, loop ? 1 : 0,
                    queue ? 1 : 0) != 0;
        }
    }

    public boolean stopMusic(float fade) {
        return api().playerStopMusic(mHandle, fade) != 0;
    }

    public InputMode inputMode() {
        return InputMode.of(api().playerInputMode(mHandle));
    }

    public boolean buttonPressed(InputButton button) {
        return api().playerButtonPressed(mHandle, button.value()) != 0;
    }

    /** The movement input as x then y, each in [-1, 1]. */
    public float[] movementVector() {
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment x = arena.allocate(ValueLayout.JAVA_FLOAT);
            MemorySegment y = arena.allocate(ValueLayout.JAVA_FLOAT);
            api().playerMovementVector(mHandle, x, y);
            return new float[]{x.get(ValueLayout.JAVA_FLOAT, 0), y.get(ValueLayout.JAVA_FLOAT, 0)};
        }
    }

    /** All the experience the player holds now. */
    public int totalXp() {
        return api().playerExperience(mHandle, FalconAbi.XP_TOTAL);
    }

    /** What the current level holds so far. */
    public int xpAtLevel() {
        return api().playerExperience(mHandle, FalconAbi.XP_AT_LEVEL);
    }

    /** What the current level needs in all to reach the next. */
    public int xpForNextLevel() {
        return api().playerExperience(mHandle, FalconAbi.XP_FOR_NEXT_LEVEL);
    }

    /** The new total. */
    public int addXp(int amount) {
        return api().playerAddExperience(mHandle, amount);
    }

    /** The new level. */
    public int addLevels(int levels) {
        return api().playerAddLevels(mHandle, levels);
    }

    public String chatStyle(ChatStyle field) {
        return Interop.string(api().playerChatStyle(mHandle, field.value()));
    }

    public boolean setChatStyle(ChatStyle field, String value) {
        try (Arena arena = Arena.ofConfined()) {
            return api().playerSetChatStyle(mHandle, field.value(), Interop.text(arena, value)) != 0;
        }
    }

    public MemorySegment handle() {
        return mHandle;
    }

    @Override
    public boolean equals(Object other) {
        return other instanceof Player player && player.mHandle.address() == mHandle.address();
    }

    @Override
    public int hashCode() {
        return Long.hashCode(mHandle.address());
    }

    private static NativeApi api() {
        return Interop.api();
    }
}
