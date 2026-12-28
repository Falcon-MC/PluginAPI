#pragma once

#include "falcon/BlockPos.hpp"
#include "falcon/Commands.hpp"
#include "falcon/Entity.hpp"
#include "falcon/Item.hpp"
#include "falcon/Player.hpp"
#include "falcon/Plugin.hpp"
#include "falcon/Server.hpp"
#include "falcon/Translatable.hpp"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

// C++20 checks the text of a branch while compiling, C++17 when the command is registered
#if defined(__cpp_consteval)
#define FALCON_CHECKED consteval
#else
#define FALCON_CHECKED constexpr
#endif

namespace falcon {
    /** One piece of a branch: the word add, <name: string> or [amount: int]. */
    struct CommandPart {
        std::string_view name;
        /** Empty for a word. */
        std::string_view type;
        bool optional = false;

        constexpr bool isWord() const {
            return type.empty();
        }

        constexpr bool isChoice() const {
            return type.find('|') != std::string_view::npos;
        }
    };

    /** What was typed for one parameter of a branch. */
    struct CommandInput {
        const CommandContext &context;
        const CommandPart &part;
        /** Past the last argument for an optional parameter left out. */
        std::size_t first;

        const std::string &text() const {
            return context.arguments()[first];
        }

        /** The game's syntax error, pointing at this argument. */
        void refuse() const;
    };

    /**
     * A type a branch function can take. NAME is what the text of the branch says and TYPE what the client shows; a
     * static values() instead of TYPE shows a list of choices. read turns the text into the value, or answers the sender
     * and returns nothing. A plugin adds its own type with its own specialisation.
     */
    template<typename T, typename = void>
    struct CommandArgument;

    namespace detail {
        constexpr std::string_view trimmed(std::string_view text) {
            while (!text.empty() && text.front() == ' ')
                text.remove_prefix(1);
            while (!text.empty() && text.back() == ' ')
                text.remove_suffix(1);
            return text;
        }

        // the rest of the line as typed, a std::string for the function
        inline constexpr std::string_view MESSAGE = "message";

        // the next piece of the text, taken off its front; false at the end
        constexpr bool nextPart(std::string_view &text, CommandPart &out) {
            text = trimmed(text);
            if (text.empty())
                return false;

            const char open = text.front();
            if (open != '<' && open != '[') {
                const std::string_view word = text.substr(0, text.find(' '));
                if (word.find_first_of("<>[]:|") != std::string_view::npos)
                    throw std::logic_error("a word of the command holds one of < > [ ] : |");
                out = CommandPart{word, {}, false};
                text.remove_prefix(word.size());
                return true;
            }

            const std::size_t end = text.find(open == '<' ? '>' : ']');
            const std::size_t colon = text.find(':');
            if (end == std::string_view::npos || colon == std::string_view::npos || colon > end)
                throw std::logic_error("a parameter is written <name: type> or [name: type]");
            out = CommandPart{trimmed(text.substr(1, colon - 1)), trimmed(text.substr(colon + 1, end - colon - 1)),
                              open == '['};
            if (out.name.empty() || out.type.empty())
                throw std::logic_error("a parameter needs a name and a type");
            text.remove_prefix(end + 1);
            return true;
        }

        template<typename T>
        struct IsOptional : std::false_type {};

        template<typename T>
        struct IsOptional<std::optional<T>> : std::true_type {};

        template<typename T, typename = void>
        struct HasValues : std::false_type {};

        template<typename T>
        struct HasValues<T, std::void_t<decltype(CommandArgument<T>::values())>> : std::true_type {};

        template<typename T>
        constexpr bool acceptsType(std::string_view type) {
            if (type.find('|') != std::string_view::npos || type == MESSAGE)
                return std::is_same_v<T, std::string> || std::is_same_v<T, std::optional<std::string>>;
            return type == CommandArgument<T>::NAME;
        }

        inline std::string lowered(std::string value) {
            std::transform(value.begin(), value.end(), value.begin(),
                           [](unsigned char character) { return (char) std::tolower(character); });
            return value;
        }

        inline std::vector<std::string> choicesOf(std::string_view type) {
            std::vector<std::string> values;
            while (true) {
                const std::size_t end = type.find('|');
                values.emplace_back(trimmed(type.substr(0, end)));
                if (end == std::string_view::npos)
                    return values;
                type.remove_prefix(end + 1);
            }
        }

        inline bool readInteger(const std::string &text, int64_t &out) {
            // from_chars takes no plus sign, and would take the minus of +-5
            const bool plus = !text.empty() && text[0] == '+';
            if (plus && text.size() > 1 && text[1] == '-')
                return false;
            const char *begin = text.data() + (plus ? 1 : 0);
            const char *end = text.data() + text.size();
            const std::from_chars_result result = std::from_chars(begin, end, out);
            return result.ec == std::errc() && result.ptr == end;
        }

        inline bool readNumber(const std::string &text, double &out) {
            if (text.empty() || text.find_first_not_of("+-.0123456789") != std::string::npos)
                return false;
            char *end = nullptr;
            out = std::strtod(text.c_str(), &end);
            return end == text.c_str() + text.size() && std::isfinite(out);
        }

        inline void replyNoPermission(const CommandContext &context, const std::string &command) {
            if (!context.replyTranslated(Translatable::vanilla("commands.generic.error.permissions", {command})))
                context.reply("§cYou do not have permission to use /" + command);
        }

        // ~ counts from origin
        inline bool readCoordinate(const std::string &text, int32_t origin, int32_t &out) {
            const bool relative = !text.empty() && text[0] == '~';
            int64_t value = 0;
            if ((!relative || text.size() > 1) && !readInteger(relative ? text.substr(1) : text, value))
                return false;
            // before the origin: the sum of a huge offset would overflow
            if (value < -60000000 || value > 60000000)
                return false;
            value += relative ? origin : 0;
            if (value < -30000000 || value > 30000000)
                return false;
            out = (int32_t) value;
            return true;
        }

        // the game's syntax error: ten characters on each side of the argument, none when it is missing
        inline void replySyntaxError(const CommandContext &context, const std::string &command, std::size_t argument) {
            std::string before = "/" + command;
            std::string token, after;
            for (std::size_t index = 0; index < context.arguments().size(); ++index) {
                std::string &side = index < argument ? before : index == argument ? token : after;
                side += (index == argument ? "" : " ") + context.arguments()[index];
            }
            if (argument < context.arguments().size())
                before += " ";
            before = before.substr(before.size() > 10 ? before.size() - 10 : 0);
            if (!context.replyTranslated(Translatable::vanilla("commands.generic.syntax",
                                                               {before, token, after.substr(0, 10)})))
                context.reply("§cSyntax error: " + before + ">>" + token + "<<" + after.substr(0, 10));
        }

        // the command a handler runs for, for the error of an argument; commands run on the main thread
        inline std::string gRunningCommand;
    }

    inline void CommandInput::refuse() const {
        detail::replySyntaxError(context, detail::gRunningCommand, first);
    }

    template<typename T>
    struct CommandArgument<T, std::enable_if_t<std::is_same_v<T, int32_t> || std::is_same_v<T, int64_t>>> {
        static constexpr std::string_view NAME = "int";
        static constexpr CommandParamType TYPE = CommandParamType::Int;

        static std::optional<T> read(const CommandInput &input) {
            int64_t value = 0;
            if (detail::readInteger(input.text(), value) && value >= std::numeric_limits<T>::min()
                && value <= std::numeric_limits<T>::max())
                return static_cast<T>(value);
            input.refuse();
            return std::nullopt;
        }
    };

    template<typename T>
    struct CommandArgument<T, std::enable_if_t<std::is_floating_point_v<T>>> {
        static constexpr std::string_view NAME = "float";
        static constexpr CommandParamType TYPE = CommandParamType::Float;

        static std::optional<T> read(const CommandInput &input) {
            double value = 0;
            if (detail::readNumber(input.text(), value))
                return static_cast<T>(value);
            input.refuse();
            return std::nullopt;
        }
    };

    template<>
    struct CommandArgument<bool> {
        static constexpr std::string_view NAME = "bool";
        static constexpr CommandParamType TYPE = CommandParamType::Bool;

        static std::optional<bool> read(const CommandInput &input) {
            return detail::lowered(input.text()) == "true";
        }
    };

    /** Also the choices a|b|c, in lower case whatever was typed, and a message. */
    template<>
    struct CommandArgument<std::string> {
        static constexpr std::string_view NAME = "string";
        static constexpr CommandParamType TYPE = CommandParamType::String;

        static std::optional<std::string> read(const CommandInput &input) {
            if (input.part.type == detail::MESSAGE)
                return input.context.rest(input.first);
            return input.part.isChoice() ? detail::lowered(input.text()) : input.text();
        }
    };

    /** Never empty. A name, @s or @a: the server resolves no selector for a plugin. */
    template<>
    struct CommandArgument<std::vector<Player>> {
        static constexpr std::string_view NAME = "target";
        static constexpr CommandParamType TYPE = CommandParamType::Target;

        static std::optional<std::vector<Player>> read(const CommandInput &input) {
            std::vector<Player> targets;
            if (input.text() == "@a") {
                targets = Server::onlinePlayers();
            } else if (const std::optional<Player> one = input.text() == "@s" ? input.context.player()
                                                                              : Server::findPlayer(input.text())) {
                targets.push_back(*one);
            }
            if (!targets.empty())
                return targets;
            if (!input.context.replyTranslated(Translatable::vanilla("commands.generic.noTargetMatch")))
                input.context.reply("§cNo targets matched selector");
            return std::nullopt;
        }
    };

    template<>
    struct CommandArgument<BlockPos> {
        static constexpr std::string_view NAME = "block_pos";
        static constexpr CommandParamType TYPE = CommandParamType::BlockPosition;

        static std::optional<BlockPos> read(const CommandInput &input) {
            const std::optional<Player> player = input.context.player();
            const BlockPos origin = player ? BlockPos::floor(player->entity().position()) : BlockPos();
            const std::vector<std::string> &words = input.context.arguments();
            BlockPos position;
            if (detail::readCoordinate(words[input.first], origin.x, position.x)
                && detail::readCoordinate(words[input.first + 1], origin.y, position.y)
                && detail::readCoordinate(words[input.first + 2], origin.z, position.z))
                return position;
            input.refuse();
            return std::nullopt;
        }
    };

    /** One of the item; the client shows a plain text, a plugin has no way to name the game's item list. */
    template<>
    struct CommandArgument<Item> {
        static constexpr std::string_view NAME = "item";
        static constexpr CommandParamType TYPE = CommandParamType::String;

        static std::optional<Item> read(const CommandInput &input) {
            std::optional<Item> item = Item::create(input.text());
            if (!item && !input.context.replyTranslated(
                                 Translatable::vanilla("commands.give.item.notFound", {input.text()})))
                input.context.reply("§cNo such item: " + input.text());
            return item;
        }
    };

    template<typename T>
    struct CommandArgument<std::optional<T>> : CommandArgument<T> {
        static std::optional<std::optional<T>> read(const CommandInput &input) {
            if (input.first >= input.context.arguments().size())
                return std::optional<std::optional<T>>(std::in_place, std::nullopt);
            std::optional<T> value = CommandArgument<T>::read(input);
            if (!value)
                return std::nullopt;
            return std::optional<std::optional<T>>(std::in_place, std::move(value));
        }
    };

    /** The text of a branch, checked against the parameters of its function. */
    template<typename... Args>
    class CommandPattern {
    public:
        FALCON_CHECKED CommandPattern(const char *text) : mText(text) {
            using Accepts = bool (*)(std::string_view);
            const Accepts accepts[] = {&detail::acceptsType<Args>..., nullptr};
            const bool optional[] = {detail::IsOptional<Args>::value..., false};

            std::size_t count = 0;
            bool optionalSeen = false;
            bool messageSeen = false;
            CommandPart part;
            for (std::string_view rest = mText; detail::nextPart(rest, part);) {
                if (messageSeen)
                    throw std::logic_error("a message takes the rest of the line: nothing may follow it");
                if (optionalSeen && !part.optional)
                    throw std::logic_error("only optional parameters may follow an optional one");
                if (part.isWord())
                    continue;
                if (count >= sizeof...(Args))
                    throw std::logic_error("the text has more parameters than the function");
                if (!accepts[count](part.type))
                    throw std::logic_error("unknown type name, or not the one of this function parameter");
                if (optional[count] != part.optional)
                    throw std::logic_error("[x: type] goes with std::optional, <x: type> without");
                optionalSeen = part.optional;
                messageSeen = part.type == detail::MESSAGE;
                ++count;
            }
            if (count != sizeof...(Args))
                throw std::logic_error("the function has more parameters than the text");
        }

        constexpr std::string_view text() const {
            return mText;
        }

    private:
        std::string_view mText;
    };

    /**
     * A permission node, for a whole command in place of its CommandPermission or for one branch as an attribute.
     * Without it the client is not shown the command or the branch, and the line is refused. An operator holds a node
     * nobody gave another default with Plugin::permissions().
     */
    struct Permission {
        std::string node;
    };

    /**
     * A command written as the player types it, one function per branch: the first branch that fits the line runs. The
     * server keeps the branches, the builder itself may go away.
     *
     * After the function come the attributes of the branch: any object with bool allows(const CommandContext &), asked
     * once the arguments are read and before the function runs. It tells the sender why it refuses.
     */
    class BranchedCommand {
    private:
        template<typename Function>
        struct PatternOf : PatternOf<decltype(&Function::operator())> {};

        template<typename Function, typename... Args>
        struct PatternOf<bool (Function::*)(CommandContext &, Args...)> {
            using Type = CommandPattern<std::decay_t<Args>...>;
        };

        template<typename Function, typename... Args>
        struct PatternOf<bool (Function::*)(CommandContext &, Args...) const>
                : PatternOf<bool (Function::*)(CommandContext &, Args...)> {};

    public:
        BranchedCommand(const Plugin &plugin, const std::string &name, const std::string &description,
                        CommandPermission permission = CommandPermission::Operator)
                : mCommands(plugin.commands()), mName(name), mBranches(std::make_shared<std::vector<Branch>>()) {
            mCommands.add(name, description, "/" + name,
                          [name, branches = mBranches](CommandContext &context) {
                              return run(name, *branches, context);
                          },
                          permission);
        }

        BranchedCommand(const Plugin &plugin, const std::string &name, const std::string &description,
                        const Permission &permission)
                : mCommands(plugin.commands()), mName(name), mBranches(std::make_shared<std::vector<Branch>>()) {
            mCommands.add(name, description, "/" + name,
                          [name, node = permission.node, branches = mBranches](CommandContext &context) {
                              if (context.hasPermission(node))
                                  return run(name, *branches, context);
                              detail::replyNoPermission(context, name);
                              return false;
                          },
                          CommandPermission::Any);
            hide(permission.node, -1);
        }

        template<typename Function, typename... Attributes>
        BranchedCommand &branch(typename PatternOf<Function>::Type pattern, Function function,
                                Attributes... attributes) {
            addBranch(pattern.text(), std::function(std::move(function)), std::move(attributes)...);
            return *this;
        }

    protected:
        template<typename... Args, typename... Attributes>
        void addBranch(std::string_view text, std::function<bool(CommandContext &, Args...)> function,
                       Attributes... attributes) {
            static_assert((static_cast<int>(std::is_same_v<Attributes, Permission>) + ... + 0) <= 1,
                          "a branch takes one Permission");
            using Shows = CommandParameter (*)(const CommandPart &);
            const Shows shows[] = {&show<std::decay_t<Args>>..., nullptr};

            Branch branch;
            branch.text = std::make_shared<const std::string>(text);
            (takeNode(attributes, branch.node), ...);
            const std::string node = branch.node;
            std::vector<CommandParameter> overload;
            std::size_t count = 0;
            CommandPart part;
            for (std::string_view rest = *branch.text; detail::nextPart(rest, part);) {
                const std::string name(part.name);
                overload.push_back(part.isWord() ? CommandParameter{name, CommandParamType::Enum, false, {name}}
                                                 : shows[count++](part));
                branch.parameters.push_back({part, overload.back()});
            }
            branch.run = [function = std::move(function), rules = std::tuple<Attributes...>(std::move(attributes)...)](
                    CommandContext &context, const std::vector<CommandInput> &inputs) mutable {
                std::tuple<std::optional<std::decay_t<Args>>...> values;
                std::size_t index = 0;
                const bool read = std::apply([&](auto &...value) { return (readInto(inputs[index++], value) && ...); },
                                             values);
                return read && std::apply([&](auto &...rule) { return (allows(rule, context) && ...); }, rules)
                       && std::apply([&](auto &...value) { return function(context, *std::move(value)...); }, values);
            };
            mBranches->push_back(std::move(branch));
            if (!mCommands.addOverload(mName, overload)) {
                Logger().error("The server refused the branch \"" + std::string(text) + "\" of /" + mName);
                return;
            }
            if (!node.empty())
                hide(node, mOverloads);
            ++mOverloads;
        }

    private:
        struct Parameter {
            CommandPart part;
            CommandParameter shown;
        };

        // an older server still refuses the line, through run
        void hide(const std::string &node, int32_t overload) const {
            if (!mCommands.setPermission(mName, node, overload))
                Logger().warning("This server cannot hide /" + mName + " from players without " + node);
        }

        template<typename T>
        static void takeNode(const T &attribute, std::string &node) {
            if constexpr (std::is_same_v<T, Permission>)
                node = attribute.node;
        }

        // the node was asked before the arguments were read
        template<typename T>
        static bool allows(T &attribute, CommandContext &context) {
            if constexpr (std::is_same_v<T, Permission>)
                return true;
            else
                return attribute.allows(context);
        }

        struct Branch {
            /** Its parts point into it, and a text built at run time does not outlive the registration. */
            std::shared_ptr<const std::string> text;
            /** Empty for everyone who may run the command. */
            std::string node;
            std::vector<Parameter> parameters;
            std::function<bool(CommandContext &, const std::vector<CommandInput> &)> run;
        };

        template<typename T>
        static CommandParameter show(const CommandPart &part) {
            const std::string name(part.name);
            if (part.type == detail::MESSAGE)
                return {name, CommandParamType::Message, part.optional, {}};
            if (part.isChoice())
                return {name, CommandParamType::Enum, part.optional, detail::choicesOf(part.type)};
            if constexpr (detail::HasValues<T>::value)
                return {name, CommandParamType::Enum, part.optional, CommandArgument<T>::values()};
            else
                return {name, CommandArgument<T>::TYPE, part.optional, {}};
        }

        template<typename T>
        static bool readInto(const CommandInput &input, std::optional<T> &out) {
            out = CommandArgument<T>::read(input);
            return out.has_value();
        }

        // arguments the parameter takes, 0 when they do not fit it
        static std::size_t taken(const CommandParameter &shown, const std::vector<std::string> &words,
                                 std::size_t first) {
            switch (shown.type) {
                case CommandParamType::Enum: {
                    const std::string word = detail::lowered(words[first]);
                    return std::any_of(shown.values.begin(), shown.values.end(),
                                       [&](const std::string &value) { return detail::lowered(value) == word; });
                }
                case CommandParamType::Int: {
                    int64_t ignored = 0;
                    return detail::readInteger(words[first], ignored);
                }
                case CommandParamType::Float: {
                    double ignored = 0;
                    return detail::readNumber(words[first], ignored);
                }
                case CommandParamType::Bool: {
                    const std::string word = detail::lowered(words[first]);
                    return word == "true" || word == "false";
                }
                case CommandParamType::Message:
                    return words.size() - first;
                case CommandParamType::Position:
                case CommandParamType::BlockPosition:
                    return first + 3 <= words.size() ? 3 : 0;
                default:
                    return 1;
            }
        }

        static bool run(const std::string &name, std::vector<Branch> &branches, CommandContext &context) {
            const std::vector<std::string> &words = context.arguments();
            std::size_t furthest = 0;
            bool refused = false;
            for (Branch &branch: branches) {
                const bool held = branch.node.empty() || context.hasPermission(branch.node);
                std::vector<CommandInput> inputs;
                std::size_t next = 0;
                bool fits = true;
                for (const Parameter &parameter: branch.parameters) {
                    const std::size_t count = next < words.size() ? taken(parameter.shown, words, next) : 0;
                    if (count == 0 && !(parameter.part.optional && next >= words.size())) {
                        fits = false;
                        break;
                    }
                    if (!parameter.part.isWord())
                        inputs.push_back({context, parameter.part, next});
                    next += count;
                }
                if (!held) {
                    refused |= fits && next == words.size();
                    continue;
                }
                if (fits && next == words.size()) {
                    detail::gRunningCommand = name;
                    return branch.run(context, inputs);
                }
                furthest = std::max(furthest, next);
            }
            if (refused)
                detail::replyNoPermission(context, name);
            else
                detail::replySyntaxError(context, name, furthest);
            return false;
        }

        Commands mCommands;
        std::string mName;
        std::shared_ptr<std::vector<Branch>> mBranches;
        // branches the server was given
        int32_t mOverloads = 0;
    };

    /**
     * A command whose methods carry their branch as a label: class HomeCommand : public LabelledCommand<HomeCommand>.
     * The object must live as long as the plugin.
     */
    template<typename T>
    class LabelledCommand : public BranchedCommand {
    public:
        LabelledCommand(const LabelledCommand &) = delete;
        LabelledCommand &operator=(const LabelledCommand &) = delete;

    protected:
        using Self = T;
        using Binder = void (*)(T &);

        LabelledCommand(const Plugin &plugin, const std::string &name, const std::string &description,
                        CommandPermission permission = CommandPermission::Operator)
                : BranchedCommand(plugin, name, description, permission) {
            bindLabels();
        }

        LabelledCommand(const Plugin &plugin, const std::string &name, const std::string &description,
                        const Permission &permission)
                : BranchedCommand(plugin, name, description, permission) {
            bindLabels();
        }

        template<typename... Args, typename... Attributes>
        void bind(bool (T::*method)(CommandContext &, Args...), CommandPattern<std::decay_t<Args>...> pattern,
                  Attributes... attributes) {
            T &self = static_cast<T &>(*this);
            addBranch(pattern.text(), std::function<bool(CommandContext &, Args...)>(
                                              [&self, method](CommandContext &context, Args... arguments) {
                                                  return (self.*method)(context, std::forward<Args>(arguments)...);
                                              }),
                      std::move(attributes)...);
        }

        static bool label(Binder binder) {
            labels().push_back(binder);
            return true;
        }

    private:
        void bindLabels() {
            for (const Binder binder: labels())
                binder(static_cast<T &>(*this));
        }

        static std::vector<Binder> &labels() {
            static std::vector<Binder> list;
            return list;
        }
    };
}

/** Above a method of a LabelledCommand: the branch that runs it, then the attributes of that branch. */
#define FALCON_COMMAND(function, ...)                                                                                  \
    static void bindBranch_##function(Self &self) {                                                                    \
        self.bind(&Self::function, __VA_ARGS__);                                                                       \
    }                                                                                                                  \
    inline static const bool labelled_##function = label(&bindBranch_##function);
