package falcon.api;

import falcon.api.internal.Interop;
import falcon.api.internal.PluginContext;

import java.lang.foreign.Arena;

public final class Translations {
    private final PluginContext mContext;

    Translations(PluginContext context) {
        mContext = context;
    }

    /**
     * The texts of this plugin in one language, as the content of a .lang file: {@code key=text} lines, {@code %s} or
     * {@code %1$s} for the parameters. The same language again replaces them. A language without the text falls back to
     * its main variant, then to {@code en_US}.
     */
    public boolean add(String locale, String content) {
        try (Arena arena = Arena.ofConfined()) {
            return Interop.api().registerTranslations(mContext.handle(), Interop.text(arena, locale),
                    Interop.text(arena, content)) != 0;
        }
    }
}
