package falcon.api.command;

import java.util.ArrayList;
import java.util.List;
import java.util.regex.Pattern;

/** One piece of a branch: the word add, {@code <name: string>} or {@code [amount: int]}. A word has no type. */
record CommandPart(String name, String type, boolean optional) {
    static final String MESSAGE = "message";
    private static final Pattern RESERVED = Pattern.compile("[<>\\[\\]:|]");

    boolean isWord() {
        return type.isEmpty();
    }

    boolean isChoice() {
        return type.indexOf('|') >= 0;
    }

    boolean isMessage() {
        return type.equals(MESSAGE);
    }

    List<String> choices() {
        List<String> values = new ArrayList<>();
        for (String value : type.split("\\|", -1)) {
            values.add(value.strip());
        }
        return values;
    }

    static List<CommandPart> parse(String text) {
        List<CommandPart> parts = new ArrayList<>();
        for (String rest = text.strip(); !rest.isEmpty(); rest = rest.strip()) {
            char open = rest.charAt(0);
            if (open != '<' && open != '[') {
                int space = rest.indexOf(' ');
                String word = space < 0 ? rest : rest.substring(0, space);
                if (RESERVED.matcher(word).find()) {
                    throw new IllegalArgumentException("the word \"" + word + "\" holds one of < > [ ] : |");
                }
                parts.add(checked(parts, new CommandPart(word, "", false)));
                rest = rest.substring(word.length());
                continue;
            }

            int end = rest.indexOf(open == '<' ? '>' : ']');
            int colon = rest.indexOf(':');
            if (end < 0 || colon < 0 || colon > end) {
                throw new IllegalArgumentException("a parameter is written <name: type> or [name: type]");
            }
            String name = rest.substring(1, colon).strip();
            String type = rest.substring(colon + 1, end).strip();
            if (name.isEmpty() || type.isEmpty()) {
                throw new IllegalArgumentException("a parameter needs a name and a type");
            }
            parts.add(checked(parts, new CommandPart(name, type, open == '[')));
            rest = rest.substring(end + 1);
        }
        return parts;
    }

    private static CommandPart checked(List<CommandPart> before, CommandPart part) {
        if (!before.isEmpty() && before.getLast().isMessage()) {
            throw new IllegalArgumentException("the message \"" + before.getLast().name()
                                               + "\" takes the rest of the line: nothing may follow it");
        }
        if (!before.isEmpty() && before.getLast().optional() && !part.optional()) {
            throw new IllegalArgumentException("\"" + part.name() + "\" follows the optional \""
                                               + before.getLast().name() + "\": it must be optional too");
        }
        if (!part.isWord() && before.stream().anyMatch(other -> !other.isWord() && other.name().equals(part.name()))) {
            throw new IllegalArgumentException("two parameters are named \"" + part.name() + "\"");
        }
        return part;
    }
}
