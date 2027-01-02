#pragma once

#include "falcon/Api.hpp"
#include "falcon/ConfigNode.hpp"
#include "falcon/ConfigStruct.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

namespace falcon {
    namespace detail {
        // the JSON the server and this library give each other, never a file of a user
        class ConfigJson {
        public:
            static std::string quote(const std::string &value) {
                std::string text = "\"";
                for (const char character: value) {
                    if (character == '"' || character == '\\') {
                        text += '\\';
                        text += character;
                    } else if (static_cast<unsigned char>(character) < 0x20) {
                        char escaped[8];
                        std::snprintf(escaped, sizeof(escaped), "\\u%04x", static_cast<unsigned>(character));
                        text += escaped;
                    } else {
                        text += character;
                    }
                }
                return text + "\"";
            }

            static void write(const ConfigNode &node, std::string &value, std::string &comments) {
                comments += (comments.empty() ? "" : ",") + quote(node.comment());
                switch (node.type()) {
                    case ConfigNode::Type::Null:
                        value += "null";
                        break;
                    case ConfigNode::Type::Bool:
                        value += node.get<bool>() ? "true" : "false";
                        break;
                    case ConfigNode::Type::Integer:
                        value += std::to_string(node.get<int64_t>());
                        break;
                    case ConfigNode::Type::Double:
                        value += number(node.get<double>());
                        break;
                    case ConfigNode::Type::String:
                        value += quote(node.get<std::string>());
                        break;
                    default: {
                        value += node.isMap() ? '{' : '[';
                        for (size_t index = 0; index < node.items().size(); index++) {
                            if (index > 0)
                                value += ',';
                            if (node.isMap())
                                value += quote(node.keys()[index]) + ':';
                            write(node.items()[index], value, comments);
                        }
                        value += node.isMap() ? '}' : ']';
                    }
                }
            }

            explicit ConfigJson(const char *text) : mNext(text) {
            }

            ConfigNode read() {
                switch (*mNext) {
                    case '{': {
                        ConfigNode node = ConfigNode::map();
                        for (mNext++; !take('}'); take(',')) {
                            std::string key = string();
                            expect(':');
                            ConfigAccess::append(node, std::move(key), read());
                        }
                        return node;
                    }
                    case '[': {
                        ConfigNode node = ConfigNode::list();
                        for (mNext++; !take(']'); take(','))
                            node.add(read());
                        return node;
                    }
                    case '"':
                        return ConfigNode(string());
                    case 't':
                        mNext += 4;
                        return ConfigNode(true);
                    case 'f':
                        mNext += 5;
                        return ConfigNode(false);
                    case 'n':
                        mNext += 4;
                        return ConfigNode();
                    default:
                        return number();
                }
            }

        private:
            static std::string number(double value) {
                if (!std::isfinite(value))
                    throw ConfigError("a configuration only holds finite numbers");
                char text[32];
                std::snprintf(text, sizeof(text), "%.17g", value);
                std::string result = text;
                return result.find_first_of(".e") == std::string::npos ? result + ".0" : result;
            }

            [[noreturn]] static void broken() {
                throw ConfigError("the server gave a configuration this plugin cannot read");
            }

            bool take(char expected) {
                if (*mNext != expected)
                    return false;
                mNext++;
                return true;
            }

            void expect(char expected) {
                if (!take(expected))
                    broken();
            }

            std::string string() {
                expect('"');
                std::string value;
                while (*mNext != '"') {
                    if (*mNext == '\0')
                        broken();
                    if (*mNext != '\\') {
                        value += *mNext++;
                        continue;
                    }
                    const char escaped = mNext[1];
                    if (escaped == '\0')
                        broken();
                    mNext += 2;
                    if (escaped == 'u') {
                        // only control characters are written this way
                        const std::string digits(mNext, std::find(mNext, mNext + 4, '\0'));
                        if (digits.size() != 4)
                            broken();
                        value += static_cast<char>(std::strtol(digits.c_str(), nullptr, 16));
                        mNext += 4;
                    } else {
                        value += escaped == 'n' ? '\n' : escaped == 'r' ? '\r' : escaped == 't' ? '\t' : escaped;
                    }
                }
                mNext++;
                return value;
            }

            ConfigNode number() {
                const char *end = mNext;
                while (*end != '\0' && (std::isalnum(static_cast<unsigned char>(*end)) || *end == '-' || *end == '+'
                                        || *end == '.'))
                    end++;
                const std::string digits(mNext, end);
                if (digits.empty())
                    broken();
                mNext = end;
                if (digits.find_first_of(".e") == std::string::npos)
                    return ConfigNode(static_cast<int64_t>(std::strtoll(digits.c_str(), nullptr, 10)));
                return ConfigNode(std::strtod(digits.c_str(), nullptr));
            }

            const char *mNext;
        };

        inline std::optional<FalconConfigFormat> configFormat(const std::string &path) {
            std::string extension = std::filesystem::path(path).extension().string();
            std::transform(extension.begin(), extension.end(), extension.begin(),
                           [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            if (extension == ".yml" || extension == ".yaml")
                return FALCON_CONFIG_YAML;
            if (extension == ".json")
                return FALCON_CONFIG_JSON;
            if (extension == ".toml")
                return FALCON_CONFIG_TOML;
            if (extension == ".ini")
                return FALCON_CONFIG_INI;
            return std::nullopt;
        }

        inline ConfigNode configAnswer(const char *answer, const std::string &path) {
            if (answer == nullptr)
                throw ConfigError("the server refused the text", path);
            ConfigNode node = ConfigJson(answer).read();
            if (const ConfigNode *error = node.find("error"))
                throw ConfigError(error->get<std::string>(), path, node.get("line", 0), node.get("path", ""));
            return node;
        }

        /** The values of an answer of configRead, each with its place in the file. */
        inline ConfigNode configValues(const char *answer, const std::string &path, bool loose = false) {
            const ConfigNode given = configAnswer(answer, path);
            ConfigNode node = given.get<ConfigNode>("value");
            size_t next = 0;
            ConfigAccess::place(node, std::make_shared<const std::string>(path), given.get<std::vector<int>>("lines"),
                                next, "", loose);
            return node;
        }
    }

    enum class ConfigFormat : uint32_t {
        Yaml = FALCON_CONFIG_YAML,
        Json = FALCON_CONFIG_JSON,
        Toml = FALCON_CONFIG_TOML,
        Ini = FALCON_CONFIG_INI,
        /**
         * The config.yml of Plugin::config(): everything after the first colon of a line is a text, "Hello: you" or
         * #ff0000, and becomes the number or the bool it is asked for. No list. Only when you ask for it: the same file
         * may mean something else in YAML.
         */
        Old = FALCON_CONFIG_OLD,
        /** By the extension: .yml, .yaml, .json, .toml or .ini. */
        Auto = 0xFFFFFFFFu,
    };

    /**
     * A file of settings. ConfigFile<Quest> reads it into a struct whose fields carry labels, ConfigFile<> keeps it as a
     * map: a ConfigNode. Everything that is wrong is a ConfigError. Any thread, one at a time.
     */
    template<typename T = ConfigNode>
    class ConfigFile {
    public:
        /** Does not read the file: call load(). */
        explicit ConfigFile(std::string path, std::string name = "", ConfigFormat kind = ConfigFormat::Auto)
                : mPath(std::move(path)), mName(name.empty() ? mPath : std::move(name)),
                  mFormat(static_cast<FalconConfigFormat>(kind)), mValue(initial()) {
            if (kind != ConfigFormat::Auto)
                return;
            const auto format = detail::configFormat(mPath);
            if (!format)
                throw ConfigError("expected a .yml, .yaml, .json, .toml or .ini file", mName);
            mFormat = *format;
        }

        /** False when there is no file: the value is then empty, or the defaults of the struct. */
        bool load() {
            requireServer();
            std::ifstream file(mPath, std::ios::binary);
            if (!file) {
                std::error_code error;
                if (std::filesystem::exists(mPath, error))
                    throw ConfigError("the file cannot be opened", mName);
                mValue = initial();
                mOnDisk.reset();
                return false;
            }
            const std::string text{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
            if (text.find('\0') != std::string::npos)
                throw ConfigError("the file is not a text", mName);

            ConfigNode node = detail::configValues(detail::api().configRead(mFormat, text.c_str()), mName,
                                                   mFormat == FALCON_CONFIG_OLD);
            mValue = node.get<T>();
            mOnDisk = std::move(node);
            return true;
        }

        /**
         * Writes the file when the value is not what it holds: one nobody changed keeps its comments and its layout.
         * Otherwise only the descriptions of the labels are written as comments.
         */
        void save() {
            requireServer();
            ConfigNode node;
            std::string value;
            std::string comments;
            try {
                node = ConfigType<T>::write(mValue);
                if (node.isNull())
                    node = ConfigNode::map();
                if (mOnDisk && *mOnDisk == node)
                    return;
                detail::ConfigJson::write(node, value, comments);
            } catch (const ConfigError &error) {
                throw ConfigError(error.what(), mName);
            }
            const std::string request = "{\"value\":" + value + ",\"comments\":[" + comments + "]}";
            const ConfigNode answer = detail::configAnswer(detail::api().configWrite(mFormat, request.c_str()), mName);
            const auto text = answer.get<std::string>("text");

            // in one step: a crash never leaves half a file
            const std::filesystem::path path(mPath);
            const std::filesystem::path pending(mPath + ".tmp");
            std::error_code error;
            if (path.has_parent_path())
                std::filesystem::create_directories(path.parent_path(), error);
            std::ofstream file(pending, std::ios::binary | std::ios::trunc);
            file << text;
            file.close();
            if (!file)
                throw ConfigError("the file cannot be written", mName);
            std::filesystem::rename(pending, path, error);
            if (error)
                throw ConfigError("the file cannot be written: " + error.message(), mName);
            mOnDisk = std::move(node);
        }

        const std::string &path() const {
            return mPath;
        }

        T &value() {
            return mValue;
        }

        const T &value() const {
            return mValue;
        }

        T *operator->() {
            return &mValue;
        }

        const T *operator->() const {
            return &mValue;
        }

        T &operator*() {
            return mValue;
        }

        const T &operator*() const {
            return mValue;
        }

    private:
        static T initial() {
            if constexpr (std::is_same_v<T, ConfigNode>)
                return ConfigNode::map();
            else if constexpr (detail::isConfigStruct<T>())
                return ConfigStruct<T>::defaults();
            else
                return T();
        }

        void requireServer() const {
            if (!detail::offers(&FalconServerApi::configRead) || !detail::offers(&FalconServerApi::configWrite))
                throw ConfigError("this server is too old to read configuration files", mName);
        }

        std::string mPath;
        // what the errors call it
        std::string mName;
        FalconConfigFormat mFormat;
        T mValue;
        std::optional<ConfigNode> mOnDisk;
    };
}
