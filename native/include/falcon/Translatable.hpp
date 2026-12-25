#pragma once

#include "falcon/Api.hpp"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace falcon {
    /**
     * A message each player reads in their own language: a key with parameters, which are texts or messages themselves.
     * translations().add gives the server the texts of a plugin's keys.
     */
    class Translatable {
    public:
        /** A text shown as it is: a parameter, never the message itself. */
        Translatable(std::string text) : mText(std::move(text)) {
        }

        Translatable(const char *text) : mText(text) {
        }

        /** A key the server translates: one of a plugin, a pack or the server's languages folder. */
        static Translatable server(std::string key, std::vector<Translatable> parameters = {}) {
            return Translatable(FALCON_MESSAGE_PART_KEY, std::move(key), std::move(parameters));
        }

        /**
         * A key of the game, such as "multiplayer.player.joined", which the client translates. Inside another one it
         * loses its own parameters.
         */
        static Translatable vanilla(std::string key, std::vector<Translatable> parameters = {}) {
            return Translatable(FALCON_MESSAGE_PART_CLIENT_KEY, std::move(key), std::move(parameters));
        }

        static Translatable raw(std::string text) {
            return Translatable(std::move(text));
        }

        /** The message as text in one language, such as Player::language, for a form, a title or an item. */
        std::string translate(const std::string &locale) const {
            if (!detail::offers(&FalconServerApi::translate))
                return mText;
            const std::vector<FalconMessagePart> list = parts();
            return detail::text(detail::api().translate(locale.c_str(), list.data(), (uint32_t) list.size()));
        }

        /** What the C functions take; it points into this message. */
        std::vector<FalconMessagePart> parts() const {
            std::vector<FalconMessagePart> list;
            append(list);
            return list;
        }

    private:
        Translatable(FalconMessagePartKind kind, std::string text, std::vector<Translatable> parameters)
                : mKind(kind), mText(std::move(text)), mParameters(std::move(parameters)) {
        }

        void append(std::vector<FalconMessagePart> &list) const {
            list.push_back(FalconMessagePart{mKind, (uint32_t) mParameters.size(), mText.c_str()});
            for (const Translatable &parameter: mParameters)
                parameter.append(list);
        }

        FalconMessagePartKind mKind = FALCON_MESSAGE_PART_TEXT;
        std::string mText;
        std::vector<Translatable> mParameters;
    };

    class Translations {
    public:
        /**
         * The texts of this plugin in one language, as the content of a .lang file: "key=text" lines, %s or %1$s for the
         * parameters. The same language again replaces them. A language without the text falls back to its main variant,
         * then to en_US.
         */
        bool add(const std::string &locale, const std::string &content) const {
            return detail::offers(&FalconServerApi::registerTranslations)
                   && detail::api().registerTranslations(detail::plugin(), locale.c_str(), content.c_str()) != 0;
        }
    };
}
