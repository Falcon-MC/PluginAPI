package falcon.api.config;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/** The JSON the server and this library give each other, never a file of a user. */
final class ConfigJson {
    private final String mText;
    private int mNext;

    ConfigJson(String text) {
        mText = text;
    }

    static void write(ConfigNode node, StringBuilder value, StringBuilder comments) {
        if (!comments.isEmpty()) {
            comments.append(',');
        }
        quote(node.comment(), comments);
        switch (node.value()) {
            case null -> value.append("null");
            case String text -> quote(text, value);
            case Double number -> {
                if (!Double.isFinite(number)) {
                    throw new ConfigException("a configuration only holds finite numbers");
                }
                value.append(number.doubleValue());
            }
            case List<?> ignored -> {
                value.append('[');
                for (int index = 0; index < node.items().size(); index++) {
                    value.append(index == 0 ? "" : ",");
                    write(node.items().get(index), value, comments);
                }
                value.append(']');
            }
            case Map<?, ?> ignored -> {
                value.append('{');
                String separator = "";
                for (Map.Entry<String, ConfigNode> entry : node.entries().entrySet()) {
                    value.append(separator);
                    separator = ",";
                    quote(entry.getKey(), value);
                    value.append(':');
                    write(entry.getValue(), value, comments);
                }
                value.append('}');
            }
            default -> value.append(node.value());
        }
    }

    ConfigNode read() {
        return ConfigNode.of(readValue());
    }

    private Object readValue() {
        switch (peek()) {
            case '{' -> {
                Map<String, ConfigNode> map = new LinkedHashMap<>();
                for (mNext++; !take('}'); take(',')) {
                    String key = string();
                    expect(':');
                    map.put(key, read());
                }
                return map;
            }
            case '[' -> {
                List<ConfigNode> list = new ArrayList<>();
                for (mNext++; !take(']'); take(',')) {
                    list.add(read());
                }
                return list;
            }
            case '"' -> {
                return string();
            }
            default -> {
                return plain();
            }
        }
    }

    private Object plain() {
        int start = mNext;
        while (mNext < mText.length() && ",]}".indexOf(mText.charAt(mNext)) < 0) {
            mNext++;
        }
        String text = mText.substring(start, mNext);
        try {
            return switch (text) {
                case "true" -> true;
                case "false" -> false;
                case "null" -> null;
                default -> {
                    if (text.indexOf('.') >= 0 || text.indexOf('e') >= 0) {
                        yield Double.valueOf(text);
                    }
                    yield Long.valueOf(text);
                }
            };
        } catch (NumberFormatException exception) {
            throw broken();
        }
    }

    private String string() {
        expect('"');
        StringBuilder value = new StringBuilder();
        while (peek() != '"') {
            char character = mText.charAt(mNext++);
            if (character != '\\') {
                value.append(character);
                continue;
            }
            char escaped = peek();
            mNext++;
            switch (escaped) {
                case 'n' -> value.append('\n');
                case 'r' -> value.append('\r');
                case 't' -> value.append('\t');
                case 'u' -> {
                    if (mNext + 4 > mText.length()) {
                        throw broken();
                    }
                    value.append((char) Integer.parseInt(mText, mNext, mNext + 4, 16));
                    mNext += 4;
                }
                default -> value.append(escaped);
            }
        }
        mNext++;
        return value.toString();
    }

    private char peek() {
        if (mNext >= mText.length()) {
            throw broken();
        }
        return mText.charAt(mNext);
    }

    private boolean take(char expected) {
        if (peek() != expected) {
            return false;
        }
        mNext++;
        return true;
    }

    private void expect(char expected) {
        if (!take(expected)) {
            throw broken();
        }
    }

    private static ConfigException broken() {
        return new ConfigException("the server gave a configuration this plugin cannot read");
    }

    private static void quote(String text, StringBuilder output) {
        output.append('"');
        for (int index = 0; index < text.length(); index++) {
            char character = text.charAt(index);
            if (character == '"' || character == '\\') {
                output.append('\\').append(character);
            } else if (character < 0x20) {
                output.append(String.format("\\u%04x", (int) character));
            } else {
                output.append(character);
            }
        }
        output.append('"');
    }
}
