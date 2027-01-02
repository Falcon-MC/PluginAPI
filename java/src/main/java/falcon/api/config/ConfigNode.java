package falcon.api.config;

import java.util.ArrayList;
import java.util.Collection;
import java.util.Collections;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.Objects;

/**
 * A value of a configuration file: a text, a number, a list or a map, in the order of the file. A path goes through the
 * maps, "objective.amount"; a key that has dots itself is found first.
 */
public final class ConfigNode {
    public enum Type { NULL, BOOL, INTEGER, DOUBLE, STRING, LIST, MAP }

    private Object mValue;
    private String mComment = "";
    private String mFile = "";
    private String mPath = "";
    private int mLine;
    private boolean mLoose;

    private ConfigNode(Object value) {
        mValue = value;
    }

    /**
     * A value as a node: null, a boolean, a number, a text, an enum, a record, or a collection or a map of them. A node
     * stays itself.
     */
    public static ConfigNode of(Object value) {
        return switch (value) {
            case ConfigNode node -> node;
            case null -> new ConfigNode(null);
            case Boolean flag -> new ConfigNode(flag);
            case Long number -> new ConfigNode(number);
            case Integer number -> new ConfigNode(number.longValue());
            case Short number -> new ConfigNode(number.longValue());
            case Byte number -> new ConfigNode(number.longValue());
            case Double number -> new ConfigNode(number);
            case Float number -> new ConfigNode(Double.parseDouble(number.toString()));
            case CharSequence text -> new ConfigNode(text.toString());
            case Enum<?> constant -> new ConfigNode(ConfigTypes.nameOf(constant));
            case Record fields -> ConfigTypes.write(fields);
            case Collection<?> items -> {
                List<ConfigNode> list = new ArrayList<>();
                items.forEach(item -> list.add(of(item)));
                yield new ConfigNode(list);
            }
            case Map<?, ?> entries -> {
                Map<String, ConfigNode> map = new LinkedHashMap<>();
                entries.forEach((key, item) -> map.put(ConfigTypes.writeKey(key), of(item)));
                yield new ConfigNode(map);
            }
            default -> throw new ConfigException("a configuration does not know " + value.getClass().getName());
        };
    }

    public static ConfigNode map() {
        return new ConfigNode(new LinkedHashMap<String, ConfigNode>());
    }

    public Type type() {
        return switch (mValue) {
            case null -> Type.NULL;
            case Boolean ignored -> Type.BOOL;
            case Long ignored -> Type.INTEGER;
            case Double ignored -> Type.DOUBLE;
            case String ignored -> Type.STRING;
            case List<?> ignored -> Type.LIST;
            default -> Type.MAP;
        };
    }

    /** The line of the file, from 1; 0 for a value a plugin made. */
    public int line() {
        return mLine;
    }

    /** Written above the key. */
    public String comment() {
        return mComment;
    }

    public void setComment(String comment) {
        mComment = Objects.requireNonNull(comment, "comment");
    }

    /** This value as a text, a number, a boolean, an enum, a record or a node. */
    public <T> T as(Class<T> type) {
        return ConfigTypes.read(this, type);
    }

    /** Throws a ConfigException when the value is missing or is not of that type. */
    public <T> T get(String path, Class<T> type) {
        ConfigNode node = find(path);
        if (node == null || node.mValue == null) {
            throw missing(path);
        }
        return node.as(type);
    }

    public String getString(String path) {
        return get(path, String.class);
    }

    /** The fallback when the value is missing; another type still throws. So do the ones below. */
    public String getString(String path, String fallback) {
        return isMissing(path) ? fallback : getString(path);
    }

    public int getInt(String path) {
        return get(path, int.class);
    }

    public int getInt(String path, int fallback) {
        return isMissing(path) ? fallback : getInt(path);
    }

    public long getLong(String path) {
        return get(path, long.class);
    }

    public long getLong(String path, long fallback) {
        return isMissing(path) ? fallback : getLong(path);
    }

    public double getDouble(String path) {
        return get(path, double.class);
    }

    public double getDouble(String path, double fallback) {
        return isMissing(path) ? fallback : getDouble(path);
    }

    public boolean getBool(String path) {
        return get(path, boolean.class);
    }

    public boolean getBool(String path, boolean fallback) {
        return isMissing(path) ? fallback : getBool(path);
    }

    /** Empty when it is missing. */
    public <T> List<T> getList(String path, Class<T> type) {
        List<T> result = new ArrayList<>();
        if (!isMissing(path)) {
            find(path).items().forEach(item -> result.add(item.as(type)));
        }
        return result;
    }

    /** Empty when it is missing. */
    public <T> Map<String, T> getMap(String path, Class<T> type) {
        Map<String, T> result = new LinkedHashMap<>();
        if (!isMissing(path)) {
            find(path).entries().forEach((key, item) -> result.put(key, item.as(type)));
        }
        return result;
    }

    /** null when there is none. */
    public ConfigNode find(String path) {
        if (!(mValue instanceof Map<?, ?>)) {
            return null;
        }
        // the longest key first: "a.b" may be a key of its own
        for (int end = path.length(); end >= 0; end = end == 0 ? -1 : path.lastIndexOf('.', end - 1)) {
            ConfigNode node = entries().get(path.substring(0, end));
            if (node == null) {
                continue;
            }
            if (end == path.length()) {
                return node;
            }
            ConfigNode found = node.find(path.substring(end + 1));
            if (found != null) {
                return found;
            }
        }
        return null;
    }

    public boolean has(String path) {
        return find(path) != null;
    }

    /** Takes what {@link #of} does, and makes the maps on the way. */
    public void set(String path, Object value) {
        ConfigNode node = of(value);
        ConfigNode existing = find(path);
        if (existing != null) {
            existing.mValue = node.mValue;
            if (!node.mComment.isEmpty()) {
                existing.mComment = node.mComment;
            }
            return;
        }
        if (mValue == null) {
            mValue = new LinkedHashMap<String, ConfigNode>();
        }
        int dot = path.indexOf('.');
        if (dot < 0) {
            entries().put(path, node);
        } else {
            entries().computeIfAbsent(path.substring(0, dot), key -> new ConfigNode(null))
                    .set(path.substring(dot + 1), node);
        }
    }

    public void setDefault(String path, Object value) {
        if (!has(path)) {
            set(path, value);
        }
    }

    public void remove(String path) {
        if (!(mValue instanceof Map<?, ?>)) {
            return;
        }
        if (entries().remove(path) != null) {
            return;
        }
        for (int dot = path.lastIndexOf('.'); dot >= 0; dot = dot == 0 ? -1 : path.lastIndexOf('.', dot - 1)) {
            ConfigNode node = entries().get(path.substring(0, dot));
            if (node != null && node.has(path.substring(dot + 1))) {
                node.remove(path.substring(dot + 1));
                return;
            }
        }
    }

    /** The values of a map by key, in order; a change to it changes this node. */
    @SuppressWarnings("unchecked")
    public Map<String, ConfigNode> entries() {
        if (!(mValue instanceof Map<?, ?>)) {
            throw error("expected a map, found " + describe());
        }
        return (Map<String, ConfigNode>) mValue;
    }

    /** The values of a list, in order; a change to it changes this node. */
    @SuppressWarnings("unchecked")
    public List<ConfigNode> items() {
        if (!(mValue instanceof List<?>)) {
            throw error("expected a list, found " + describe());
        }
        return (List<ConfigNode>) mValue;
    }

    /** Throws for the first key that is not one of these: a key misspelled is not ignored. */
    public void onlyKeys(Collection<String> allowed) {
        entries().forEach((key, node) -> {
            if (!allowed.contains(key)) {
                throw node.error("unknown key");
            }
        });
    }

    /** An error that names the file, the line and the path of this value. */
    public ConfigException error(String message) {
        return new ConfigException(message, mFile, mLine, mPath);
    }

    public String describe() {
        return switch (mValue) {
            case null -> "nothing";
            case Boolean flag -> flag.toString();
            case Long number -> "the number " + number;
            case Double ignored -> "a decimal number";
            case String text -> "the text \"" + (text.length() > 40 ? text.substring(0, 40) + "..." : text) + "\"";
            case List<?> ignored -> "a list";
            default -> "a map";
        };
    }

    /** Neither the order of the keys nor the comments count, and 2 equals 2.0. */
    @Override
    public boolean equals(Object other) {
        if (!(other instanceof ConfigNode node)) {
            return false;
        }
        if (mValue instanceof Number left && node.mValue instanceof Number right
                && left.getClass() != right.getClass()) {
            return left.doubleValue() == right.doubleValue();
        }
        return Objects.equals(mValue, node.mValue);
    }

    @Override
    public int hashCode() {
        return mValue instanceof Number number ? Double.hashCode(number.doubleValue()) : Objects.hashCode(mValue);
    }

    Object value() {
        return mValue;
    }

    /** Whether a file with these values already has those of node, a text of the old format being any of its types. */
    boolean holds(ConfigNode node) {
        if (mValue instanceof Map<?, ?> && node.mValue instanceof Map<?, ?>) {
            return entries().keySet().equals(node.entries().keySet())
                    && entries().entrySet().stream().allMatch(entry -> entry.getValue().holds(node.entries().get(entry.getKey())));
        }
        if (mValue instanceof String text) {
            return switch (node.mValue) {
                case Long number -> text.equals(number.toString());
                case Double number -> number.equals(ConfigTypes.parseDouble(text));
                case Boolean flag -> flag.equals(ConfigTypes.parseBoolean(text));
                case null, default -> text.equals(node.mValue);
            };
        }
        return equals(node);
    }

    /** Every value is a text, and becomes what it is asked for. */
    boolean isLoose() {
        return mLoose;
    }

    /** Gives the values of a file their name and line, in the order they are written. */
    int place(String file, List<ConfigNode> lines, int next, String path, boolean loose) {
        mLoose = loose;
        mFile = file;
        mPath = path;
        mLine = next < lines.size() ? ((Long) lines.get(next).mValue).intValue() : 0;
        next++;
        if (mValue instanceof List<?>) {
            for (int index = 0; index < items().size(); index++) {
                next = items().get(index).place(file, lines, next, path + "[" + index + "]", loose);
            }
        } else if (mValue instanceof Map<?, ?>) {
            for (Map.Entry<String, ConfigNode> entry : entries().entrySet()) {
                next = entry.getValue().place(file, lines, next, join(entry.getKey()), loose);
            }
        }
        return next;
    }

    ConfigException missing(String path) {
        return new ConfigException("missing", mFile, mLine, join(path));
    }

    private String join(String path) {
        return mPath.isEmpty() ? path : mPath + "." + path;
    }

    private boolean isMissing(String path) {
        ConfigNode node = find(path);
        return node == null || node.mValue == null;
    }
}
