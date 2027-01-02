package falcon.api.config;

import java.lang.reflect.Constructor;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.ParameterizedType;
import java.lang.reflect.RecordComponent;
import java.lang.reflect.Type;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Optional;

/** Turns nodes into Java values and back. */
final class ConfigTypes {
    private ConfigTypes() {
    }

    static <T> T read(ConfigNode node, Class<T> type) {
        @SuppressWarnings("unchecked")
        T value = (T) readAny(node, type);
        return value;
    }

    /** A record as it is without a file: its fallbacks, and an empty value for what the file has to give. */
    static <T> T defaults(Class<T> type) {
        RecordComponent[] components = type.getRecordComponents();
        Object[] values = new Object[components.length];
        for (int index = 0; index < components.length; index++) {
            Class<?> component = components[index].getType();
            values[index] = missing(components[index]).orElseGet(() -> empty(component));
        }
        return make(type, values, null);
    }

    static ConfigNode write(Record fields) {
        ConfigNode node = ConfigNode.map();
        for (RecordComponent component : fields.getClass().getRecordComponents()) {
            String key = keyOf(component);
            Object value = valueOf(component, fields);
            if (value instanceof Optional<?> optional) {
                value = optional.orElse(null);
            }
            if (value == null) {
                continue;
            }
            ConfigNode written;
            try {
                written = ConfigNode.of(value);
                check(component, written);
            } catch (ConfigException exception) {
                throw new ConfigException(exception.getMessage(), "", 0, key);
            }
            node.set(key, written);
            node.find(key).setComment(commentOf(component));
        }
        return node;
    }

    static String nameOf(Enum<?> constant) {
        return constant.name().toLowerCase(Locale.ROOT).replace('_', '-');
    }

    static String writeKey(Object key) {
        return switch (key) {
            case Enum<?> constant -> nameOf(constant);
            case String text -> text;
            case Integer number -> number.toString();
            case Long number -> number.toString();
            case null, default -> throw new ConfigException("expected a text, a whole number or an enum as a key");
        };
    }

    private static Object readAny(ConfigNode node, Type type) {
        if (type instanceof ParameterizedType generic) {
            Type[] arguments = generic.getActualTypeArguments();
            if (generic.getRawType() == List.class) {
                List<Object> list = new ArrayList<>();
                node.items().forEach(item -> list.add(readAny(item, arguments[0])));
                return list;
            }
            if (generic.getRawType() == Map.class) {
                Map<Object, Object> map = new LinkedHashMap<>();
                node.entries().forEach((key, item) -> {
                    if (map.put(readKey(key, arguments[0], item), readAny(item, arguments[1])) != null) {
                        throw item.error("this key is there twice");
                    }
                });
                return map;
            }
            if (generic.getRawType() == Optional.class) {
                return node.value() == null ? Optional.empty() : Optional.of(readAny(node, arguments[0]));
            }
        }
        if (!(type instanceof Class<?> plain)) {
            throw new ConfigException("a configuration does not know " + type.getTypeName());
        }
        if (plain == ConfigNode.class) {
            return node;
        }
        if (plain == String.class) {
            if (node.value() instanceof String text) {
                return text;
            }
            boolean scalar = node.value() instanceof Number || node.value() instanceof Boolean;
            throw node.error("expected a text, found " + node.describe() + (scalar ? ": put it between quotes" : ""));
        }
        if (plain == boolean.class || plain == Boolean.class) {
            return switch (node.value()) {
                case Boolean flag -> flag;
                case String text when node.isLoose() && parseBoolean(text) != null -> parseBoolean(text);
                // what Config takes too
                case String text when text.equals("yes") || text.equals("on") -> true;
                case String text when text.equals("no") || text.equals("off") -> false;
                case null, default -> throw node.error("expected true or false, found " + node.describe());
            };
        }
        if (plain == double.class || plain == Double.class) {
            return number(node);
        }
        if (plain == float.class || plain == Float.class) {
            return (float) number(node);
        }
        if (plain == long.class || plain == Long.class) {
            return whole(node, Long.MIN_VALUE, Long.MAX_VALUE);
        }
        if (plain == int.class || plain == Integer.class) {
            return (int) whole(node, Integer.MIN_VALUE, Integer.MAX_VALUE);
        }
        if (plain == short.class || plain == Short.class) {
            return (short) whole(node, Short.MIN_VALUE, Short.MAX_VALUE);
        }
        if (plain == byte.class || plain == Byte.class) {
            return (byte) whole(node, Byte.MIN_VALUE, Byte.MAX_VALUE);
        }
        if (plain.isEnum()) {
            String text = (String) readAny(node, String.class);
            Object constant = constant(plain, text);
            if (constant == null) {
                throw node.error("expected " + namesOf(plain) + ", found " + node.describe());
            }
            return constant;
        }
        if (plain.isRecord()) {
            return readRecord(node, plain);
        }
        throw new ConfigException("a configuration does not know " + plain.getName());
    }

    static Boolean parseBoolean(String text) {
        return switch (text) {
            case "true", "yes", "on" -> true;
            case "false", "no", "off" -> false;
            default -> null;
        };
    }

    /** null when it is not a finite number. */
    static Double parseDouble(String text) {
        try {
            double value = Double.parseDouble(text);
            return Double.isFinite(value) ? value : null;
        } catch (NumberFormatException exception) {
            return null;
        }
    }

    private static double number(ConfigNode node) {
        if (node.isLoose() && node.value() instanceof String text && parseDouble(text) != null) {
            return parseDouble(text);
        }
        if (!(node.value() instanceof Number number)) {
            throw node.error("expected a number, found " + node.describe());
        }
        return number.doubleValue();
    }

    private static long whole(ConfigNode node, long lowest, long highest) {
        Object value = node.value();
        if (node.isLoose() && value instanceof String text) {
            try {
                value = Long.valueOf(text);
            } catch (NumberFormatException exception) {
                // said below
            }
        }
        if (!(value instanceof Long number)) {
            throw node.error("expected a whole number, found " + node.describe());
        }
        if (number < lowest || number > highest) {
            throw node.error(number + " is out of range");
        }
        return number;
    }

    private static Object readKey(String key, Type type, ConfigNode value) {
        if (type == String.class) {
            return key;
        }
        if (type instanceof Class<?> plain && plain.isEnum()) {
            Object constant = constant(plain, key);
            if (constant == null) {
                throw value.error("this key is not one of " + namesOf(plain));
            }
            return constant;
        }
        try {
            if (type == Integer.class) {
                return Integer.valueOf(key);
            }
            if (type == Long.class) {
                return Long.valueOf(key);
            }
        } catch (NumberFormatException exception) {
            throw value.error("this key is not a whole number in range");
        }
        throw new ConfigException("a configuration does not know " + type.getTypeName() + " as a key");
    }

    private static Object constant(Class<?> type, String name) {
        for (Object constant : type.getEnumConstants()) {
            if (nameOf((Enum<?>) constant).equals(name)) {
                return constant;
            }
        }
        return null;
    }

    private static String namesOf(Class<?> type) {
        return String.join(", ", Arrays.stream(type.getEnumConstants()).map(value -> nameOf((Enum<?>) value)).toList());
    }

    private static Object readRecord(ConfigNode node, Class<?> type) {
        RecordComponent[] components = type.getRecordComponents();
        List<String> keys = Arrays.stream(components).map(ConfigTypes::keyOf).toList();
        node.entries();
        refuseUnknown(node, "", keys);
        Object[] values = new Object[components.length];
        for (int index = 0; index < components.length; index++) {
            ConfigNode found = node.find(keys.get(index));
            if (found == null || found.value() == null) {
                String key = keys.get(index);
                values[index] = missing(components[index]).orElseThrow(() -> node.missing(key));
                continue;
            }
            values[index] = readAny(found, components[index].getGenericType());
            check(components[index], found);
        }
        return make(type, values, node);
    }

    // a label may go through maps, "objective.type": those are known, not the other keys they have
    private static void refuseUnknown(ConfigNode node, String prefix, List<String> keys) {
        node.entries().forEach((key, value) -> {
            String path = prefix + key;
            if (keys.contains(path)) {
                return;
            }
            if (keys.stream().noneMatch(known -> known.startsWith(path + "."))) {
                throw value.error("unknown key");
            }
            if (value.value() != null) {
                refuseUnknown(value, path + ".", keys);
            }
        });
    }

    /** What a component is without a value in the file, nothing when the file has to give it. */
    private static Optional<Object> missing(RecordComponent component) {
        Class<?> type = component.getType();
        if (type == Optional.class) {
            return Optional.of(Optional.empty());
        }
        ConfigKey label = component.getAnnotation(ConfigKey.class);
        if (label == null) {
            return Optional.empty();
        }
        String fallback = label.fallback();
        if (!fallback.isEmpty()) {
            if (type == String.class || type.isEnum()) {
                return Optional.of(readAny(ConfigNode.of(fallback), type));
            }
            if (type == boolean.class || type == Boolean.class) {
                return Optional.of(readAny(ConfigNode.of(fallback.equals("true") ? (Object) true : fallback), type));
            }
            boolean decimal = type == double.class || type == Double.class || type == float.class || type == Float.class;
            return Optional.of(readAny(ConfigNode.of(decimal ? (Object) Double.valueOf(fallback)
                    : Long.valueOf(fallback)), type));
        }
        return label.optional() ? Optional.of(empty(type)) : Optional.empty();
    }

    private static Object empty(Class<?> type) {
        if (type == List.class) {
            return new ArrayList<>();
        }
        if (type == Map.class) {
            return new LinkedHashMap<>();
        }
        if (type == Optional.class) {
            return Optional.empty();
        }
        if (type == ConfigNode.class) {
            return ConfigNode.map();
        }
        if (type == String.class) {
            return "";
        }
        if (type == boolean.class || type == Boolean.class) {
            return false;
        }
        if (type.isRecord()) {
            return defaults(type);
        }
        if (type.isEnum()) {
            return type.getEnumConstants()[0];
        }
        return type == double.class || type == Double.class || type == float.class || type == Float.class
                ? readAny(ConfigNode.of(0.0), type) : readAny(ConfigNode.of(0), type);
    }

    private static void check(RecordComponent component, ConfigNode node) {
        ConfigKey label = component.getAnnotation(ConfigKey.class);
        if (label == null) {
            return;
        }
        if (node.value() instanceof List<?>) {
            node.items().forEach(item -> check(component, item));
            return;
        }
        boolean ranged = label.min() != Double.NEGATIVE_INFINITY || label.max() != Double.POSITIVE_INFINITY;
        if (ranged && !(number(node) >= label.min() && number(node) <= label.max())) {
            throw node.error("expected a number from " + text(label.min()) + " to " + text(label.max()));
        }
        if (label.choices().length > 0 && !(node.value() instanceof String text
                && Arrays.asList(label.choices()).contains(text))) {
            throw node.error("expected " + String.join(", ", label.choices()) + ", found " + node.describe());
        }
    }

    private static String text(double value) {
        return value == Math.rint(value) && Math.abs(value) < 1e15 ? Long.toString((long) value) : Double.toString(value);
    }

    private static String keyOf(RecordComponent component) {
        ConfigKey label = component.getAnnotation(ConfigKey.class);
        return label == null || label.value().isEmpty() ? component.getName() : label.value();
    }

    private static String commentOf(RecordComponent component) {
        ConfigKey label = component.getAnnotation(ConfigKey.class);
        if (label == null) {
            return "";
        }
        String choices = component.getType().isEnum() ? namesOf(component.getType()) : String.join(", ", label.choices());
        return label.description() + (label.description().isEmpty() || choices.isEmpty() ? "" : ": ") + choices;
    }

    private static Object valueOf(RecordComponent component, Record fields) {
        try {
            component.getAccessor().setAccessible(true);
            return component.getAccessor().invoke(fields);
        } catch (ReflectiveOperationException exception) {
            throw new ConfigException("cannot read " + component.getName() + ": " + exception);
        }
    }

    private static <T> T make(Class<T> type, Object[] values, ConfigNode node) {
        try {
            Constructor<T> constructor = type.getDeclaredConstructor(
                    Arrays.stream(type.getRecordComponents()).map(RecordComponent::getType).toArray(Class<?>[]::new));
            constructor.setAccessible(true);
            return constructor.newInstance(values);
        } catch (InvocationTargetException exception) {
            // a record may check its own values
            String message = String.valueOf(exception.getCause().getMessage());
            throw node == null ? new ConfigException(message) : node.error(message);
        } catch (ReflectiveOperationException exception) {
            throw new ConfigException("cannot make a " + type.getName() + ": " + exception);
        }
    }
}
