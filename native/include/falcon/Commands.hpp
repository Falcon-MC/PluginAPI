#pragma once

#include "falcon/Player.hpp"
#include "falcon/Translatable.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace falcon {
    enum class CommandPermission : uint32_t {
        Any = FALCON_PERMISSION_ANY,
        Operator = FALCON_PERMISSION_OPERATOR
    };

    class CommandContext {
    public:
        CommandContext(FalconCommandSender *sender, std::vector<std::string> arguments)
                : mSender(sender), mArguments(std::move(arguments)) {
        }

        std::string senderName() const {
            return detail::api().senderName(mSender);
        }

        std::optional<Player> player() const {
            FalconPlayer *handle = detail::api().senderPlayer(mSender);
            if (handle == nullptr)
                return std::nullopt;
            return Player(handle);
        }

        const std::vector<std::string> &arguments() const {
            return mArguments;
        }

        bool hasPermission(const std::string &node) const {
            return detail::api().senderHasPermission(mSender, node.c_str()) != 0;
        }

        /** From that argument to the end of the line, as typed; its words with one space between on an older server. */
        std::string rest(std::size_t first) const {
            if (first < mArguments.size() && detail::offers(&FalconServerApi::senderArgumentText)) {
                if (const char *typed = detail::api().senderArgumentText(mSender, static_cast<uint32_t>(first)))
                    return typed;
            }
            std::string joined;
            for (std::size_t index = first; index < mArguments.size(); ++index)
                joined += (index == first ? "" : " ") + mArguments[index];
            return joined;
        }

        void reply(const std::string &message) const {
            detail::api().senderSendMessage(mSender, message.c_str());
        }

        /** In the sender's language. */
        bool replyTranslated(const Translatable &message) const {
            const std::vector<FalconMessagePart> parts = message.parts();
            return detail::offers(&FalconServerApi::senderSendTranslated)
                   && detail::api().senderSendTranslated(mSender, parts.data(), (uint32_t) parts.size()) != 0;
        }

    private:
        FalconCommandSender *mSender;
        std::vector<std::string> mArguments;
    };

    using CommandHandler = std::function<bool(CommandContext &)>;

    enum class CommandParamType : uint32_t {
        Int = FALCON_COMMAND_PARAM_INT,
        Float = FALCON_COMMAND_PARAM_FLOAT,
        String = FALCON_COMMAND_PARAM_STRING,
        Bool = FALCON_COMMAND_PARAM_BOOL,
        Target = FALCON_COMMAND_PARAM_TARGET,
        Position = FALCON_COMMAND_PARAM_POSITION,
        BlockPosition = FALCON_COMMAND_PARAM_BLOCK_POSITION,
        Message = FALCON_COMMAND_PARAM_MESSAGE,
        Json = FALCON_COMMAND_PARAM_JSON,
        Enum = FALCON_COMMAND_PARAM_ENUM,
        RawText = FALCON_COMMAND_PARAM_RAWTEXT
    };

    struct CommandParameter {
        std::string name;
        CommandParamType type = CommandParamType::String;
        bool optional = false;
        /** The choices of an enum parameter, offered by the client's completion. */
        std::vector<std::string> values;
    };

    class Commands {
    public:
        bool add(const std::string &name, const std::string &description, const std::string &usage,
                 CommandHandler handler, CommandPermission permission = CommandPermission::Operator) const {
            auto *stored = detail::keep(std::make_unique<CommandHandler>(std::move(handler)));

            FalconCommandDescriptor descriptor;
            descriptor.name = name.c_str();
            descriptor.description = description.c_str();
            descriptor.usage = usage.c_str();
            descriptor.permission = (FalconCommandPermission) permission;
            descriptor.handler = &dispatch;
            descriptor.userData = stored;
            return detail::api().registerCommand(detail::plugin(), &descriptor) != 0;
        }

        /**
         * Adds a typed signature to a command of this plugin; the client shows it and completes its arguments. The
         * handler still receives the arguments as text, one per word. The first overload replaces the default one.
         */
        bool addOverload(const std::string &command, const std::vector<CommandParameter> &parameters) const {
            std::vector<std::vector<const char *>> values;
            std::vector<FalconCommandParameter> raw;
            values.reserve(parameters.size());
            raw.reserve(parameters.size());
            for (const CommandParameter &parameter: parameters) {
                values.emplace_back();
                for (const std::string &value: parameter.values)
                    values.back().push_back(value.c_str());
                raw.push_back(FalconCommandParameter{parameter.name.c_str(),
                                                     static_cast<FalconCommandParamType>(parameter.type),
                                                     parameter.optional ? 1 : 0, values.back().data(),
                                                     static_cast<uint32_t>(values.back().size())});
            }
            return detail::api().commandAddOverload(detail::plugin(), command.c_str(), raw.data(),
                                                    static_cast<uint32_t>(raw.size())) != 0;
        }

        /**
         * The node a sender needs for a command of this plugin, or for its overload of that index: without it the
         * client is not shown it and the server refuses the line. False on a server older than API 1.2.0.
         */
        bool setPermission(const std::string &command, const std::string &node, int32_t overload = -1) const {
            return detail::offers(&FalconServerApi::commandSetPermission)
                   && detail::api().commandSetPermission(detail::plugin(), command.c_str(), overload, node.c_str()) != 0;
        }

        /** Sets the other names a command of this plugin answers to, in place of the ones set before. */
        bool setAliases(const std::string &command, const std::vector<std::string> &aliases) const {
            std::vector<const char *> names;
            names.reserve(aliases.size());
            for (const std::string &alias: aliases)
                names.push_back(alias.c_str());
            return detail::api().commandSetAliases(detail::plugin(), command.c_str(), names.data(),
                                                   static_cast<uint32_t>(names.size())) != 0;
        }

        /** Runs a command line, without the slash, as the server console. */
        bool execute(const std::string &commandLine) const {
            return detail::api().serverExecuteCommand(commandLine.c_str()) != 0;
        }

    private:
        static int dispatch(FalconCommandSender *sender, const char *const *arguments, uint32_t argumentCount,
                            void *userData) {
            int result = 0;
            detail::guarded("A command handler threw an exception", [&] {
                std::vector<std::string> values;
                values.reserve(argumentCount);
                for (uint32_t index = 0; index < argumentCount; index++)
                    values.emplace_back(arguments[index]);

                CommandContext context(sender, std::move(values));
                result = (*static_cast<CommandHandler *>(userData))(context) ? 1 : 0;
            });
            return result;
        }
    };
}
