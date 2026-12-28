package falcon.api.command;

import falcon.api.BlockPos;
import falcon.api.Item;
import falcon.api.Player;
import falcon.api.Server;
import falcon.api.Translatable;

import java.lang.invoke.MethodType;
import java.lang.reflect.ParameterizedType;
import java.lang.reflect.Type;
import java.util.HashMap;
import java.util.List;
import java.util.Locale;
import java.util.Map;
import java.util.Optional;
import java.util.regex.Pattern;

/** The parameter types a plugin can write in its branches: those of the API, then its own. */
final class CommandTypes {
    /**
     * accepted: the types of a method parameter that take the value, the first is what a branch without a method gets.
     * values: the choices the client lists, empty to show type.
     */
    record Entry(String name, List<Class<?>> accepted, CommandParamType type, List<String> values, Reader reader) {
        boolean accepts(Type wanted) {
            if (wanted instanceof ParameterizedType list) {
                return accepted.getFirst() == List.class && list.getRawType() == List.class
                       && list.getActualTypeArguments()[0] == Player.class;
            }
            return accepted.getFirst() != List.class && accepted.contains(wanted);
        }

        String acceptedNames() {
            if (accepted.getFirst() == List.class) {
                return "List<Player>";
            }
            return String.join(" or ", accepted.stream().map(Class::getSimpleName).toList());
        }
    }

    @FunctionalInterface
    interface Reader {
        Optional<?> read(CommandInput input, Type wanted);
    }

    private static final Pattern NAME = Pattern.compile("[^\\s<>\\[\\]|]+");
    private static final int WORLD_LIMIT = 30_000_000;

    private final Map<String, Entry> mEntries = new HashMap<>();

    CommandTypes(Server server) {
        put("int", List.of(Integer.class, Long.class), CommandParamType.INT, (input, wanted) -> {
            Optional<Long> value = integer(input.text());
            if (value.isEmpty()) {
                return input.refuse();
            }
            if (wanted == Long.class) {
                return value;
            }
            long exact = value.get();
            return exact == (int) exact ? Optional.of((int) exact) : input.refuse();
        });
        put("float", List.of(Double.class, Float.class), CommandParamType.FLOAT, (input, wanted) -> {
            Optional<Double> value = number(input.text());
            if (value.isEmpty()) {
                return input.refuse();
            }
            return wanted == Float.class ? Optional.of(value.get().floatValue()) : value;
        });
        put("bool", List.of(Boolean.class), CommandParamType.BOOL,
                (input, wanted) -> Optional.of(input.text().equalsIgnoreCase("true")));
        put("string", List.of(String.class), CommandParamType.STRING, (input, wanted) -> Optional.of(input.text()));
        put(CommandPart.MESSAGE, List.of(String.class), CommandParamType.MESSAGE,
                (input, wanted) -> Optional.of(input.context().rest(input.first())));
        // never empty: a name, @s or @a, the server resolves no selector for a plugin
        put("target", List.of(List.class), CommandParamType.TARGET, (input, wanted) -> {
            List<Player> targets = switch (input.text()) {
                case "@a" -> server.onlinePlayers();
                case "@s" -> input.context().player().stream().toList();
                default -> server.findPlayer(input.text()).stream().toList();
            };
            if (targets.isEmpty()) {
                input.context().replyTranslated(Translatable.vanilla("commands.generic.noTargetMatch"));
                return Optional.empty();
            }
            return Optional.of(targets);
        });
        put("item", List.of(Item.class), CommandParamType.STRING, (input, wanted) -> {
            Optional<Item> item = Item.create(input.text());
            if (item.isEmpty()) {
                input.context().replyTranslated(Translatable.vanilla("commands.give.item.notFound", input.text()));
            }
            return item;
        });
        put("block_pos", List.of(BlockPos.class), CommandParamType.BLOCK_POSITION, (input, wanted) -> {
            BlockPos origin = input.context().player().map(player -> BlockPos.floor(player.entity().position()))
                    .orElse(new BlockPos(0, 0, 0));
            List<String> words = input.context().arguments().subList(input.first(), input.first() + 3);
            Optional<Integer> x = coordinate(words.get(0), origin.x());
            Optional<Integer> y = coordinate(words.get(1), origin.y());
            Optional<Integer> z = coordinate(words.get(2), origin.z());
            if (x.isEmpty() || y.isEmpty() || z.isEmpty()) {
                return input.refuse();
            }
            return Optional.of(new BlockPos(x.get(), y.get(), z.get()));
        });
    }

    <T> void add(Class<T> valueType, String name, CommandParamType shown, List<String> values,
                 CommandReader<T> reader) {
        if (!NAME.matcher(name).matches()) {
            throw new IllegalArgumentException("\"" + name + "\" cannot name a command type: it is empty or holds a "
                                               + "space or one of < > [ ] |");
        }
        if (mEntries.containsKey(name)) {
            throw new IllegalArgumentException("There is already a command type named \"" + name + "\"");
        }
        mEntries.put(name, new Entry(name, List.of(boxed(valueType)), shown, List.copyOf(values),
                (input, wanted) -> reader.read(input)));
    }

    /** The type of a part that is not a word, null when nobody added it. */
    Entry of(CommandPart part) {
        if (part.isChoice()) {
            List<String> choices = part.choices();
            return new Entry(part.type(), List.of(String.class), CommandParamType.ENUM, choices,
                    (input, wanted) -> Optional.of(input.text().toLowerCase(Locale.ROOT)));
        }
        return mEntries.get(part.type());
    }

    static Class<?> boxed(Class<?> type) {
        return type.isPrimitive() ? MethodType.methodType(type).wrap().returnType() : type;
    }

    static Optional<Long> integer(String text) {
        try {
            return Optional.of(Long.parseLong(text));
        } catch (NumberFormatException exception) {
            return Optional.empty();
        }
    }

    static Optional<Double> number(String text) {
        // parseDouble also takes 1e5, 0x1p3, 10f and NaN: the client's parameter does not
        if (text.isEmpty() || !text.chars().allMatch(character -> "+-.0123456789".indexOf(character) >= 0)) {
            return Optional.empty();
        }
        try {
            return Optional.of(Double.parseDouble(text)).filter(Double::isFinite);
        } catch (NumberFormatException exception) {
            return Optional.empty();
        }
    }

    // ~ counts from origin
    private static Optional<Integer> coordinate(String text, int origin) {
        boolean relative = text.startsWith("~");
        Optional<Long> value = relative && text.length() == 1 ? Optional.of(0L)
                : integer(relative ? text.substring(1) : text);
        return value.filter(offset -> Math.abs(offset) <= 2L * WORLD_LIMIT)
                .map(offset -> offset + (relative ? origin : 0))
                .filter(position -> Math.abs(position) <= WORLD_LIMIT)
                .map(Long::intValue);
    }

    private void put(String name, List<Class<?>> accepted, CommandParamType shown, Reader reader) {
        mEntries.put(name, new Entry(name, accepted, shown, List.of(), reader));
    }
}
