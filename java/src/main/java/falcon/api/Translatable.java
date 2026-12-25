package falcon.api;

import falcon.api.internal.FalconAbi;
import falcon.api.internal.Interop;

import java.lang.foreign.Arena;
import java.util.ArrayList;
import java.util.List;

/**
 * A message each player reads in their own language: a key with parameters, which are texts or messages themselves.
 * {@link Translations#add} gives the server the texts of a plugin's keys.
 */
public final class Translatable {
    private final int mKind;
    private final String mText;
    private final List<Translatable> mParameters;

    private Translatable(int kind, String text, Object... parameters) {
        mKind = kind;
        mText = text;
        List<Translatable> list = new ArrayList<>(parameters.length);
        for (Object parameter : parameters) {
            list.add(parameter instanceof Translatable message ? message : raw(String.valueOf(parameter)));
        }
        mParameters = List.copyOf(list);
    }

    /**
     * A key the server translates: one of a plugin, a pack or the server's languages folder. A parameter that is not a
     * message is shown as text.
     */
    public static Translatable server(String key, Object... parameters) {
        return new Translatable(FalconAbi.MESSAGE_PART_KEY, key, parameters);
    }

    /**
     * A key of the game, such as {@code multiplayer.player.joined}, which the client translates. Inside another one it
     * loses its own parameters.
     */
    public static Translatable vanilla(String key, Object... parameters) {
        return new Translatable(FalconAbi.MESSAGE_PART_CLIENT_KEY, key, parameters);
    }

    /** A text shown as it is: a parameter, never the message itself. */
    public static Translatable raw(String text) {
        return new Translatable(FalconAbi.MESSAGE_PART_TEXT, text);
    }

    /** The message as text in one language, such as {@link Player#language}, for a form, a title or an item. */
    public String translate(String locale) {
        try (Arena arena = Arena.ofConfined()) {
            List<Translatable> parts = parts();
            return Interop.string(Interop.api().translate(Interop.text(arena, locale),
                    Interop.messageParts(arena, parts), parts.size()));
        }
    }

    public int kind() {
        return mKind;
    }

    /** The key, or the text of a raw one. */
    public String text() {
        return mText;
    }

    public List<Translatable> parameters() {
        return mParameters;
    }

    /** The message, then its parameters in order, each followed by its own. */
    public List<Translatable> parts() {
        List<Translatable> parts = new ArrayList<>();
        append(parts);
        return parts;
    }

    private void append(List<Translatable> parts) {
        parts.add(this);
        for (Translatable parameter : mParameters) {
            parameter.append(parts);
        }
    }
}
