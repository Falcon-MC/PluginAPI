#pragma once

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace falcon {
    /** What is wrong in a configuration file, and where: "quests/first.yml:12: objective.amount: ..." */
    class ConfigError : public std::runtime_error {
    public:
        explicit ConfigError(const std::string &message, std::string file = "", int line = 0, std::string path = "")
                : std::runtime_error(where(file, line, path) + message), mFile(std::move(file)), mLine(line),
                  mPath(std::move(path)) {
        }

        const std::string &file() const {
            return mFile;
        }

        /** From 1, 0 when it is not known. */
        int line() const {
            return mLine;
        }

        const std::string &path() const {
            return mPath;
        }

    private:
        static std::string where(const std::string &file, int line, const std::string &path) {
            std::string text = file;
            if (line > 0)
                text += (text.empty() ? "line " : ":") + std::to_string(line);
            if (!path.empty())
                text += (text.empty() ? "" : ": ") + path;
            return text.empty() ? text : text + ": ";
        }

        std::string mFile;
        int mLine;
        std::string mPath;
    };

    /** How a type is read from a configuration and written to it. Specialize it for your own types. */
    template<typename T, typename Enable = void>
    struct ConfigType;

    template<typename T, typename Enable = void>
    struct ConfigKey;

    namespace detail {
        struct ConfigAccess;

        template<typename T>
        using ConfigStored = std::conditional_t<std::is_convertible_v<T, const char *>, std::string, std::decay_t<T>>;
    }

    /**
     * A value of a configuration file: a text, a number, a list or a map, in the order of the file. A path goes through
     * the maps, "objective.amount"; a key that has dots itself is found first.
     */
    class ConfigNode {
    public:
        enum class Type { Null, Bool, Integer, Double, String, List, Map };

        ConfigNode() = default;

        ConfigNode(const char *value) : mType(Type::String), mText(value) {
        }

        ConfigNode(std::string value) : mType(Type::String), mText(std::move(value)) {
        }

        template<typename T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
        ConfigNode(T value) {
            if constexpr (std::is_same_v<T, bool>) {
                mType = Type::Bool;
                mBool = value;
            } else if constexpr (std::is_integral_v<T>) {
                if constexpr (std::is_unsigned_v<T> && sizeof(T) >= sizeof(int64_t)) {
                    if (value > static_cast<T>(std::numeric_limits<int64_t>::max()))
                        throw ConfigError("the number is too large");
                }
                mType = Type::Integer;
                mInteger = static_cast<int64_t>(value);
            } else {
                mType = Type::Double;
                mDouble = static_cast<double>(value);
            }
        }

        static ConfigNode list(std::vector<ConfigNode> items = {}) {
            ConfigNode node;
            node.mType = Type::List;
            node.mItems = std::move(items);
            return node;
        }

        static ConfigNode map() {
            ConfigNode node;
            node.mType = Type::Map;
            return node;
        }

        Type type() const {
            return mType;
        }

        bool isNull() const {
            return mType == Type::Null;
        }

        bool isList() const {
            return mType == Type::List;
        }

        bool isMap() const {
            return mType == Type::Map;
        }

        /** The line of the file, from 1; 0 for a value a plugin made. */
        int line() const {
            return mLine;
        }

        /** Written above the key. */
        const std::string &comment() const {
            return mComment;
        }

        void setComment(std::string comment) {
            mComment = std::move(comment);
        }

        /** This value as a T. Throws a ConfigError when it is something else. */
        template<typename T>
        T get() const {
            return ConfigType<T>::read(*this);
        }

        /** Throws a ConfigError when the value is missing or is not a T. */
        template<typename T>
        T get(const std::string &path) const {
            const ConfigNode *node = find(path);
            if (node == nullptr || node->isNull())
                throw ConfigError("missing", file(), mLine, join(path));
            return node->get<T>();
        }

        /** The fallback when the value is missing; a value that is not a T still throws. */
        template<typename T>
        T get(const std::string &path, T fallback) const {
            const ConfigNode *node = find(path);
            return node == nullptr || node->isNull() ? std::move(fallback) : node->get<T>();
        }

        std::string get(const std::string &path, const char *fallback) const {
            return get<std::string>(path, fallback);
        }

        /** nullptr when there is none. Valid until this value changes. */
        const ConfigNode *find(const std::string &path) const {
            return const_cast<ConfigNode *>(this)->locate(path);
        }

        bool has(const std::string &path) const {
            return find(path) != nullptr;
        }

        /** Makes the maps on the way. Throws a ConfigError when one of them is another value. */
        template<typename T>
        void set(const std::string &path, const T &value) {
            put(path, ConfigType<detail::ConfigStored<T>>::write(value));
        }

        template<typename T>
        void setDefault(const std::string &path, const T &value) {
            if (!has(path))
                set(path, value);
        }

        void remove(const std::string &path) {
            if (!isMap())
                return;
            for (size_t end = path.size(); end != std::string::npos; end = previousDot(path, end)) {
                const size_t index = indexOf(path.substr(0, end));
                if (index == mKeys.size())
                    continue;
                if (end == path.size()) {
                    mKeys.erase(mKeys.begin() + static_cast<std::ptrdiff_t>(index));
                    mItems.erase(mItems.begin() + static_cast<std::ptrdiff_t>(index));
                    return;
                }
                if (mItems[index].has(path.substr(end + 1)))
                    return mItems[index].remove(path.substr(end + 1));
            }
        }

        /** The keys of a map, in order. */
        const std::vector<std::string> &keys() const {
            return mKeys;
        }

        /** The values of a list or of a map, in order. */
        const std::vector<ConfigNode> &items() const {
            return mItems;
        }

        /** for (const auto &[key, value]: node.entries()) */
        std::vector<std::pair<std::string, ConfigNode>> entries() const {
            std::vector<std::pair<std::string, ConfigNode>> result;
            result.reserve(mKeys.size());
            for (size_t index = 0; index < mKeys.size(); index++)
                result.emplace_back(mKeys[index], mItems[index]);
            return result;
        }

        void add(ConfigNode item) {
            if (isNull())
                mType = Type::List;
            if (!isList())
                throw error("expected a list, found " + describe());
            mItems.push_back(std::move(item));
        }

        /** Throws a ConfigError for the first key that is not one of these: a key misspelled is not ignored. */
        void onlyKeys(const std::vector<std::string> &allowed) const {
            for (size_t index = 0; index < mKeys.size(); index++) {
                if (std::find(allowed.begin(), allowed.end(), mKeys[index]) == allowed.end())
                    throw mItems[index].error("unknown key");
            }
        }

        /** An error that names the file, the line and the path of this value. */
        ConfigError error(const std::string &message) const {
            return ConfigError(message, file(), mLine, mPath);
        }

        std::string describe() const {
            switch (mType) {
                case Type::Bool:
                    return mBool ? "true" : "false";
                case Type::Integer:
                    return "the number " + std::to_string(mInteger);
                case Type::Double:
                    return "a decimal number";
                case Type::String:
                    return "the text \"" + (mText.size() > 40 ? mText.substr(0, 40) + "..." : mText) + "\"";
                case Type::List:
                    return "a list";
                case Type::Map:
                    return "a map";
                default:
                    return "nothing";
            }
        }

        /** Neither the order of the keys nor the comments count, and 2 equals 2.0. */
        bool operator==(const ConfigNode &other) const {
            const bool numbers = (mType == Type::Integer || mType == Type::Double)
                                 && (other.mType == Type::Integer || other.mType == Type::Double);
            if (numbers && mType != other.mType)
                return (mType == Type::Integer ? static_cast<double>(mInteger) : mDouble)
                       == (other.mType == Type::Integer ? static_cast<double>(other.mInteger) : other.mDouble);
            if (mType != other.mType && (mLoose || other.mLoose))
                return mLoose ? looseEquals(other) : other.looseEquals(*this);
            if (mType != other.mType || mBool != other.mBool || mInteger != other.mInteger || mDouble != other.mDouble
                || mText != other.mText || mItems.size() != other.mItems.size())
                return false;
            for (size_t index = 0; index < mItems.size(); index++) {
                const size_t match = isMap() ? other.indexOf(mKeys[index]) : index;
                if (match == other.mItems.size() || !(mItems[index] == other.mItems[match]))
                    return false;
            }
            return true;
        }

        bool operator!=(const ConfigNode &other) const {
            return !(*this == other);
        }

    private:
        friend struct detail::ConfigAccess;

        // the number a text of the old format holds, nothing when it is not one
        std::optional<double> looseNumber() const {
            if (!mLoose || mText.empty())
                return std::nullopt;
            char *end = nullptr;
            const double value = std::strtod(mText.c_str(), &end);
            return *end == '\0' && std::isfinite(value) ? std::optional(value) : std::nullopt;
        }

        bool looseEquals(const ConfigNode &typed) const {
            if (typed.mType == Type::Bool)
                return typed.mBool ? mText == "true" || mText == "yes" || mText == "on"
                                   : mText == "false" || mText == "no" || mText == "off";
            if (typed.mType == Type::Integer)
                return mText == std::to_string(typed.mInteger);
            return typed.mType == Type::Double && looseNumber() == typed.mDouble;
        }

        static size_t previousDot(const std::string &path, size_t end) {
            return end == 0 ? std::string::npos : path.rfind('.', end - 1);
        }

        std::string file() const {
            return mFile == nullptr ? std::string() : *mFile;
        }

        std::string join(const std::string &path) const {
            return mPath.empty() ? path : mPath + "." + path;
        }

        size_t indexOf(const std::string &key) const {
            return static_cast<size_t>(std::find(mKeys.begin(), mKeys.end(), key) - mKeys.begin());
        }

        ConfigNode *locate(const std::string &path) {
            if (!isMap())
                return nullptr;
            // the longest key first: "a.b" may be a key of its own
            for (size_t end = path.size(); end != std::string::npos; end = previousDot(path, end)) {
                const size_t index = indexOf(path.substr(0, end));
                if (index == mKeys.size())
                    continue;
                if (end == path.size())
                    return &mItems[index];
                if (ConfigNode *found = mItems[index].locate(path.substr(end + 1)))
                    return found;
            }
            return nullptr;
        }

        void put(const std::string &path, ConfigNode value) {
            if (ConfigNode *existing = locate(path)) {
                if (value.mComment.empty())
                    value.mComment = existing->mComment;
                *existing = std::move(value);
                return;
            }
            if (isNull())
                mType = Type::Map;
            if (!isMap())
                throw error("expected a map, found " + describe());
            const size_t dot = path.find('.');
            const std::string key = path.substr(0, dot);
            size_t index = indexOf(key);
            if (index == mKeys.size()) {
                mKeys.push_back(key);
                mItems.emplace_back();
            }
            if (dot == std::string::npos)
                mItems[index] = std::move(value);
            else
                mItems[index].put(path.substr(dot + 1), std::move(value));
        }

        Type mType = Type::Null;
        bool mBool = false;
        bool mLoose = false;
        int mLine = 0;
        int64_t mInteger = 0;
        double mDouble = 0.0;
        std::string mText;
        std::string mComment;
        std::string mPath;
        std::shared_ptr<const std::string> mFile;
        std::vector<std::string> mKeys;
        std::vector<ConfigNode> mItems;
    };

    namespace detail {
        struct ConfigAccess {
            static bool boolean(const ConfigNode &node) {
                if (node.mType == ConfigNode::Type::Bool)
                    return node.mBool;
                if (node.mLoose && (node.mText == "true" || node.mText == "false"))
                    return node.mText == "true";
                // what Config takes too
                if (node.mText == "yes" || node.mText == "on")
                    return true;
                if (node.mText == "no" || node.mText == "off")
                    return false;
                throw node.error("expected true or false, found " + node.describe());
            }

            static int64_t integer(const ConfigNode &node) {
                int64_t value = 0;
                const char *end = node.mText.data() + node.mText.size();
                const auto parsed = std::from_chars(node.mText.data(), end, value);
                if (node.mLoose && !node.mText.empty() && parsed.ec == std::errc() && parsed.ptr == end)
                    return value;
                if (node.mType != ConfigNode::Type::Integer)
                    throw node.error("expected a whole number, found " + node.describe());
                return node.mInteger;
            }

            static double number(const ConfigNode &node) {
                if (node.mType == ConfigNode::Type::Integer)
                    return static_cast<double>(node.mInteger);
                if (const auto value = node.looseNumber())
                    return *value;
                if (node.mType != ConfigNode::Type::Double)
                    throw node.error("expected a number, found " + node.describe());
                return node.mDouble;
            }

            static const std::string &text(const ConfigNode &node) {
                if (node.mType == ConfigNode::Type::String)
                    return node.mText;
                const bool scalar = node.mType == ConfigNode::Type::Bool || node.mType == ConfigNode::Type::Integer
                                    || node.mType == ConfigNode::Type::Double;
                throw node.error("expected a text, found " + node.describe()
                                 + (scalar ? ": put it between quotes" : ""));
            }

            static void append(ConfigNode &map, std::string key, ConfigNode value) {
                map.mKeys.push_back(std::move(key));
                map.mItems.push_back(std::move(value));
            }

            /**
             * Gives the values of a file their name and line, in the order they are written. loose: every value is a
             * text, and becomes what it is asked for.
             */
            static void place(ConfigNode &node, const std::shared_ptr<const std::string> &file,
                              const std::vector<int> &lines, size_t &next, std::string path, bool loose) {
                node.mLoose = loose;
                node.mFile = file;
                node.mPath = std::move(path);
                node.mLine = next < lines.size() ? lines[next] : 0;
                next++;
                for (size_t index = 0; index < node.mItems.size(); index++) {
                    const std::string name = node.isMap() ? node.join(node.mKeys[index])
                                                          : node.mPath + "[" + std::to_string(index) + "]";
                    place(node.mItems[index], file, lines, next, name, loose);
                }
            }
        };

        template<typename T>
        struct ConfigUnknown : std::false_type {
        };

        template<typename T, typename = void>
        struct ConfigNamed : std::false_type {
        };

        // found in the namespace of the enum, where FALCON_CONFIG_ENUM puts it
        template<typename T>
        struct ConfigNamed<T, std::void_t<decltype(falconConfigNames(std::declval<T>()))>> : std::is_enum<T> {
        };

        template<typename T>
        constexpr bool isConfigEnum() {
            return ConfigNamed<T>::value;
        }

        template<typename T>
        std::vector<std::string> configEnumNames() {
            std::vector<std::string> names;
            for (const auto &entry: falconConfigNames(T()))
                names.push_back(entry.second);
            return names;
        }

        template<typename T>
        std::string configEnumText() {
            std::string text;
            for (const std::string &name: configEnumNames<T>())
                text += (text.empty() ? "" : ", ") + name;
            return text;
        }

        template<typename T>
        struct ConfigOptional : std::false_type {
        };

        template<typename T>
        struct ConfigOptional<std::optional<T>> : std::true_type {
        };

        template<typename Map>
        struct ConfigMapType {
            using Key = ConfigKey<typename Map::key_type>;

            static Map read(const ConfigNode &node) {
                if (!node.isMap())
                    throw node.error("expected a map, found " + node.describe());
                Map result;
                for (size_t index = 0; index < node.keys().size(); index++) {
                    const ConfigNode &value = node.items()[index];
                    const std::optional<typename Map::key_type> key = Key::read(node.keys()[index]);
                    if (!key)
                        throw value.error("this key is not " + std::string(Key::NAME));
                    if (!result.emplace(*key, value.get<typename Map::mapped_type>()).second)
                        throw value.error("this key is there twice");
                }
                return result;
            }

            static ConfigNode write(const Map &value) {
                ConfigNode node = ConfigNode::map();
                for (const auto &entry: value)
                    ConfigAccess::append(node, Key::write(entry.first),
                                         ConfigType<typename Map::mapped_type>::write(entry.second));
                return node;
            }
        };
    }

    /**
     * A type as the key of a std::map or std::unordered_map: a text, a whole number or an enum with names. Specialize it
     * for yours, with NAME, "a color" for example, for the error when read gives nothing.
     */
    template<typename T, typename Enable>
    struct ConfigKey {
        static_assert(detail::ConfigUnknown<T>::value,
                      "a configuration does not know this type of key: specialize falcon::ConfigKey for it");
    };

    template<>
    struct ConfigKey<std::string> {
        static constexpr const char *NAME = "a text";

        static std::optional<std::string> read(const std::string &text) {
            return text;
        }

        static std::string write(const std::string &key) {
            return key;
        }
    };

    template<typename T>
    struct ConfigKey<T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>>> {
        static constexpr const char *NAME = "a whole number in range";

        static std::optional<T> read(const std::string &text) {
            T value{};
            const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
            if (parsed.ec != std::errc() || parsed.ptr != text.data() + text.size())
                return std::nullopt;
            return value;
        }

        static std::string write(T key) {
            return std::to_string(key);
        }
    };

    template<typename T, typename Enable>
    struct ConfigType {
        static_assert(detail::ConfigUnknown<T>::value,
                      "a configuration does not know this type: derive it from falcon::ConfigStruct, or specialize "
                      "falcon::ConfigType for it");
    };

    template<>
    struct ConfigType<ConfigNode> {
        static ConfigNode read(const ConfigNode &node) {
            return node;
        }

        static ConfigNode write(const ConfigNode &value) {
            return value;
        }
    };

    template<>
    struct ConfigType<bool> {
        static bool read(const ConfigNode &node) {
            return detail::ConfigAccess::boolean(node);
        }

        static ConfigNode write(bool value) {
            return value;
        }
    };

    template<typename T>
    struct ConfigType<T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>>> {
        static T read(const ConfigNode &node) {
            const int64_t value = detail::ConfigAccess::integer(node);
            const bool fits = std::is_unsigned_v<T>
                                      ? value >= 0 && static_cast<uint64_t>(value) <= std::numeric_limits<T>::max()
                                      : value >= static_cast<int64_t>(std::numeric_limits<T>::min())
                                        && value <= static_cast<int64_t>(std::numeric_limits<T>::max());
            if (!fits)
                throw node.error(std::to_string(value) + " is out of range");
            return static_cast<T>(value);
        }

        static ConfigNode write(T value) {
            return value;
        }
    };

    template<typename T>
    struct ConfigType<T, std::enable_if_t<std::is_floating_point_v<T>>> {
        static T read(const ConfigNode &node) {
            return static_cast<T>(detail::ConfigAccess::number(node));
        }

        static ConfigNode write(T value) {
            return value;
        }
    };

    template<>
    struct ConfigType<std::string> {
        static std::string read(const ConfigNode &node) {
            return detail::ConfigAccess::text(node);
        }

        static ConfigNode write(std::string value) {
            return ConfigNode(std::move(value));
        }
    };

    /** An enum with names, FALCON_CONFIG_ENUM: a text in the file. */
    template<typename T>
    struct ConfigType<T, std::enable_if_t<detail::isConfigEnum<T>()>> {
        static T read(const ConfigNode &node) {
            const std::optional<T> value = ConfigKey<T>::read(detail::ConfigAccess::text(node));
            if (!value)
                throw node.error("expected " + detail::configEnumText<T>() + ", found " + node.describe());
            return *value;
        }

        static ConfigNode write(T value) {
            return ConfigNode(ConfigKey<T>::write(value));
        }
    };

    template<typename T>
    struct ConfigKey<T, std::enable_if_t<detail::isConfigEnum<T>()>> {
        inline static const std::string NAME = "one of " + detail::configEnumText<T>();

        static std::optional<T> read(const std::string &text) {
            for (const auto &entry: falconConfigNames(T())) {
                if (entry.second == text)
                    return entry.first;
            }
            return std::nullopt;
        }

        static std::string write(T value) {
            for (const auto &entry: falconConfigNames(T())) {
                if (entry.first == value)
                    return entry.second;
            }
            throw ConfigError("this value of the enum has no name in its FALCON_CONFIG_ENUM");
        }
    };

    template<typename T>
    struct ConfigType<std::optional<T>> {
        static std::optional<T> read(const ConfigNode &node) {
            return node.isNull() ? std::nullopt : std::optional<T>(node.get<T>());
        }

        static ConfigNode write(const std::optional<T> &value) {
            return value ? ConfigType<T>::write(*value) : ConfigNode();
        }
    };

    template<typename T>
    struct ConfigType<std::vector<T>> {
        static std::vector<T> read(const ConfigNode &node) {
            if (!node.isList())
                throw node.error("expected a list, found " + node.describe());
            std::vector<T> result;
            result.reserve(node.items().size());
            for (const ConfigNode &item: node.items())
                result.push_back(item.get<T>());
            return result;
        }

        static ConfigNode write(const std::vector<T> &value) {
            ConfigNode node = ConfigNode::list();
            for (const T &item: value)
                node.add(ConfigType<T>::write(item));
            return node;
        }
    };

    template<typename Key, typename T, typename Compare>
    struct ConfigType<std::map<Key, T, Compare>> : detail::ConfigMapType<std::map<Key, T, Compare>> {
    };

    template<typename Key, typename T, typename Hash, typename Equal>
    struct ConfigType<std::unordered_map<Key, T, Hash, Equal>>
            : detail::ConfigMapType<std::unordered_map<Key, T, Hash, Equal>> {
    };
}

// the names of an enum in the files, after the enum and in its namespace, not in a class:
// FALCON_CONFIG_ENUM(Goal, {Goal::Mine, "mine"}, {Goal::KillMob, "kill-mob"})
#define FALCON_CONFIG_ENUM(type, ...)                                                                                  \
    inline const std::vector<std::pair<type, std::string>> &falconConfigNames(type) {                                  \
        static const std::vector<std::pair<type, std::string>> names = {__VA_ARGS__};                                  \
        return names;                                                                                                  \
    }
