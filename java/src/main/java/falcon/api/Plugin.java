package falcon.api;

import falcon.api.command.Commands;
import falcon.api.config.ConfigException;
import falcon.api.config.ConfigFile;
import falcon.api.config.ConfigFormat;
import falcon.api.config.ConfigNode;
import falcon.api.content.Content;
import falcon.api.event.Events;
import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;
import falcon.api.middleware.Middlewares;
import falcon.api.service.Services;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.ValueLayout;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import java.util.stream.Stream;

public abstract class Plugin {
    private final PluginContext mContext;
    private final Logger mLogger;
    private final Server mServer;
    private final Events mEvents;
    private final Commands mCommands;
    private final Scheduler mScheduler;
    private final Permissions mPermissions;
    private final Content mContent;
    private final Services mServices;
    private final PersistentData mData;
    private final Translations mTranslations;
    private final Channels mChannels;
    private final Middlewares mMiddlewares;
    private Config mConfig;

    protected Plugin() {
        mContext = PluginContext.claim();
        mLogger = new Logger(mContext);
        mServer = new Server(mContext);
        mEvents = new Events(mContext);
        mCommands = new Commands(mContext, mServer);
        mScheduler = new Scheduler(mContext);
        mPermissions = new Permissions(mContext);
        mContent = new Content(mContext);
        mServices = new Services(mContext);
        mData = new PersistentData(mContext);
        mTranslations = new Translations(mContext);
        mChannels = new Channels(mContext);
        mMiddlewares = new Middlewares(mContext);
    }

    public void onLoad() {
    }

    public boolean onEnable() {
        return true;
    }

    public void onDisable() {
    }

    public final String name() {
        return Interop.string(Interop.api().pluginName(mContext.handle()));
    }

    public final Path dataFolder() {
        return Path.of(Interop.string(Interop.api().pluginDataFolder(mContext.handle())));
    }

    public final Logger logger() {
        return mLogger;
    }

    public final Server server() {
        return mServer;
    }

    public final Events events() {
        return mEvents;
    }

    public final Commands commands() {
        return mCommands;
    }

    public final Scheduler scheduler() {
        return mScheduler;
    }

    public final Permissions permissions() {
        return mPermissions;
    }

    public final Content content() {
        return mContent;
    }

    public final Services services() {
        return mServices;
    }

    public final PersistentData data() {
        return mData;
    }

    public final Translations translations() {
        return mTranslations;
    }

    public final Channels channels() {
        return mChannels;
    }

    public final Middlewares middlewares() {
        return mMiddlewares;
    }

    public final Config config() {
        if (mConfig == null) {
            mConfig = new Config(dataFolder().resolve("config.yml"));
            mConfig.load();
        }
        return mConfig;
    }

    public final void saveConfig() {
        config().save();
    }

    /** Reads a file of the data folder, "divers.yml", as a map. Without that file the map is empty: save() makes it. */
    public final ConfigFile<ConfigNode> openConfig(String name) {
        return openConfig(name, ConfigNode.class);
    }

    /**
     * Reads a file of the data folder, "quests/first.yml", into a record whose components carry a ConfigKey. Throws a
     * ConfigException that says what is wrong.
     */
    public final <T> ConfigFile<T> openConfig(String name, Class<T> type) {
        return openConfig(name, type, ConfigFormat.AUTO);
    }

    /** ConfigFormat.OLD reads the file {@link #config} made. */
    public final <T> ConfigFile<T> openConfig(String name, Class<T> type, ConfigFormat format) {
        ConfigFile<T> file = new ConfigFile<>(dataFolder().resolve(name), name, type, format);
        file.load();
        return file;
    }

    /** The configuration files of a folder of the data folder, in alphabetical order, as openConfig takes them. */
    public final List<String> configNames(String folder) {
        Path path = dataFolder().resolve(folder);
        if (!Files.isDirectory(path)) {
            return List.of();
        }
        try (Stream<Path> files = Files.list(path)) {
            return files.filter(Files::isRegularFile).map(file -> file.getFileName().toString())
                    .filter(ConfigFile::isSupported).sorted().map(name -> folder + "/" + name).toList();
        } catch (IOException exception) {
            throw new ConfigException("the folder cannot be read: " + exception, folder, 0, "");
        }
    }

    /** Replaces this plugin's resource packs for future logins. Call from the server thread. */
    public final boolean replaceResourcePacks(List<ResourcePack> packs, boolean required) {
        List<ResourcePack> stack = List.copyOf(packs);
        long total = 0;
        if (stack.size() > 128) {
            return false;
        }
        for (ResourcePack pack : stack) {
            total += pack.data().length;
            if (pack.data().length == 0 || total > 128L * 1024 * 1024) {
                return false;
            }
        }
        try (Arena arena = Arena.ofConfined()) {
            MemorySegment descriptors = stack.isEmpty() ? MemorySegment.NULL
                    : arena.allocate(FalconAbi.ResourcePackDescriptor.LAYOUT, stack.size());
            for (int index = 0; index < stack.size(); index++) {
                ResourcePack pack = stack.get(index);
                MemorySegment descriptor = descriptors.asSlice(index * FalconAbi.ResourcePackDescriptor.LAYOUT.byteSize(),
                        FalconAbi.ResourcePackDescriptor.LAYOUT);
                descriptor.set(ValueLayout.ADDRESS, FalconAbi.ResourcePackDescriptor.DATA,
                        arena.allocateFrom(ValueLayout.JAVA_BYTE, pack.data()));
                descriptor.set(ValueLayout.JAVA_INT, FalconAbi.ResourcePackDescriptor.SIZE, pack.data().length);
                descriptor.set(ValueLayout.ADDRESS, FalconAbi.ResourcePackDescriptor.CONTENT_KEY,
                        Interop.nullableText(arena, pack.contentKey()));
            }
            return Interop.api().resourcePacksReplace(mContext.handle(), descriptors, stack.size(), required ? 1 : 0) != 0;
        }
    }

    public final MemorySegment handle() {
        return mContext.handle();
    }
}
