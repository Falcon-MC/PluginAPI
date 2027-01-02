package falcon.api.config;

import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;

import java.io.IOException;
import java.lang.foreign.Arena;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.NoSuchFileException;
import java.nio.file.Path;
import java.nio.file.StandardCopyOption;
import java.util.List;
import java.util.Locale;
import java.util.Objects;

/**
 * A file of settings, .yml, .yaml, .json, .toml or .ini. It is read into a record whose components carry a
 * {@link ConfigKey}, or kept as a map in a {@link ConfigNode}. Everything that is wrong is a {@link ConfigException}.
 * Any thread, one at a time.
 */
public final class ConfigFile<T> {
    private final Path mPath;
    private final String mName;
    private final Class<T> mType;
    private final int mFormat;
    private T mValue;
    private ConfigNode mOnDisk;

    /** Does not read the file: call {@link #load}. The name is what the errors call it. */
    public ConfigFile(Path path, String name, Class<T> type) {
        this(path, name, type, ConfigFormat.AUTO);
    }

    public ConfigFile(Path path, String name, Class<T> type, ConfigFormat format) {
        if (type != ConfigNode.class && !type.isRecord()) {
            throw new ConfigException("expected a record or ConfigNode, found " + type.getName(), name, 0, "");
        }
        mPath = path;
        mName = name;
        mType = type;
        mFormat = format == ConfigFormat.AUTO ? format(path.getFileName().toString()) : format.value();
        if (mFormat < 0) {
            throw new ConfigException("expected a .yml, .yaml, .json, .toml or .ini file", name, 0, "");
        }
        mValue = initial();
    }

    /** Whether a file of that name can be read. */
    public static boolean isSupported(String name) {
        return format(name) >= 0;
    }

    /** False when there is no file: the value is then an empty map, or a record of the fallbacks. */
    public boolean load() {
        String text;
        try {
            text = Files.readString(mPath);
        } catch (NoSuchFileException exception) {
            mValue = initial();
            mOnDisk = null;
            return false;
        } catch (IOException exception) {
            throw new ConfigException("the file cannot be read: " + exception, mName, 0, "");
        }
        if (text.indexOf('\0') >= 0) {
            throw new ConfigException("the file is not a text", mName, 0, "");
        }
        ConfigNode answer = answer(true, text);
        ConfigNode node = answer.find("value");
        node.place(mName, answer.find("lines").items(), 0, "", mFormat == FalconAbi.CONFIG_OLD);
        mValue = node.as(mType);
        // the value of a plain map is the node itself: a copy tells what changed
        mOnDisk = mType == ConfigNode.class ? answer(true, text).find("value") : node;
        return true;
    }

    /**
     * Writes the file when the value is not what it holds: one nobody changed keeps its comments and its layout.
     * Otherwise only the descriptions of the labels are written as comments.
     */
    public void save() {
        ConfigNode node;
        StringBuilder value = new StringBuilder();
        StringBuilder comments = new StringBuilder();
        try {
            node = ConfigNode.of(mValue);
            if (mOnDisk != null && mOnDisk.holds(node)) {
                return;
            }
            ConfigJson.write(node, value, comments);
        } catch (ConfigException exception) {
            throw new ConfigException(exception.getMessage(), mName, 0, "");
        }
        String request = "{\"value\":" + value + ",\"comments\":[" + comments + "]}";
        String text = answer(false, request).getString("text");
        Path pending = mPath.resolveSibling(mPath.getFileName() + ".tmp");
        try {
            Files.createDirectories(mPath.toAbsolutePath().getParent());
            // in one step: a crash never leaves half a file
            Files.writeString(pending, text);
            Files.move(pending, mPath, StandardCopyOption.REPLACE_EXISTING);
        } catch (IOException exception) {
            throw new ConfigException("the file cannot be written: " + exception, mName, 0, "");
        }
        mOnDisk = new ConfigJson(value.toString()).read();
    }

    public Path path() {
        return mPath;
    }

    public T value() {
        return mValue;
    }

    /** A record does not change: give the new one, then {@link #save}. */
    public void set(T value) {
        mValue = Objects.requireNonNull(value, "value");
    }

    private T initial() {
        return mType == ConfigNode.class ? mType.cast(ConfigNode.map()) : ConfigTypes.defaults(mType);
    }

    private ConfigNode answer(boolean read, String text) {
        String answer;
        try (Arena arena = Arena.ofConfined()) {
            answer = Interop.string(read
                    ? Interop.api().configRead(mFormat, arena.allocateFrom(text, StandardCharsets.UTF_8))
                    : Interop.api().configWrite(mFormat, arena.allocateFrom(text, StandardCharsets.UTF_8)));
        }
        if (answer.isEmpty()) {
            throw new ConfigException("the server refused the text", mName, 0, "");
        }
        ConfigNode node = new ConfigJson(answer).read();
        if (node.has("error")) {
            throw new ConfigException(node.getString("error"), mName, node.getInt("line", 0), node.getString("path", ""));
        }
        return node;
    }

    private static int format(String name) {
        String lower = name.toLowerCase(Locale.ROOT);
        for (String extension : List.of(".yml", ".yaml", ".json", ".toml", ".ini")) {
            if (lower.endsWith(extension)) {
                return switch (extension) {
                    case ".json" -> FalconAbi.CONFIG_JSON;
                    case ".toml" -> FalconAbi.CONFIG_TOML;
                    case ".ini" -> FalconAbi.CONFIG_INI;
                    default -> FalconAbi.CONFIG_YAML;
                };
            }
        }
        return -1;
    }
}
