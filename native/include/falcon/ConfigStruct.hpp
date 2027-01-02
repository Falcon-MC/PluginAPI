#pragma once

#include "falcon/ConfigNode.hpp"

#include <functional>
#include <initializer_list>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace falcon {
    /** The value of a field the file does not have. Default{} keeps the one the struct starts with. */
    template<typename T>
    struct Default {
        T value;
    };

    template<>
    struct Default<void> {
    };

    template<typename T>
    Default(T) -> Default<T>;

    Default() -> Default<void>;

    /** The numbers a field takes, both ends included. On a list, those of each item. */
    struct Range {
        double min;
        double max;

        void check(const ConfigNode &node) const {
            if (node.isList()) {
                for (const ConfigNode &item: node.items())
                    check(item);
                return;
            }
            const double value = node.get<double>();
            if (!(value >= min && value <= max))
                throw node.error("expected a number from " + text(min) + " to " + text(max));
        }

    private:
        static std::string text(double value) {
            std::string result = std::to_string(value);
            result.erase(result.find_last_not_of('0') + 1);
            if (result.back() == '.')
                result.pop_back();
            return result;
        }
    };

    /** The texts a field takes. On a list, those of each item. */
    struct Choices {
        std::vector<std::string> values;

        Choices(std::initializer_list<std::string> choices) : values(choices) {
        }

        explicit Choices(std::vector<std::string> choices) : values(std::move(choices)) {
        }

        void check(const ConfigNode &node) const {
            if (node.isList()) {
                for (const ConfigNode &item: node.items())
                    check(item);
                return;
            }
            const std::string value = node.get<std::string>();
            if (std::find(values.begin(), values.end(), value) == values.end())
                throw node.error("expected " + text() + ", found " + node.describe());
        }

        std::string text() const {
            std::string result;
            for (const std::string &value: values)
                result += (result.empty() ? "" : ", ") + value;
            return result;
        }
    };

    template<typename T>
    class ConfigStruct;

    namespace detail {
        template<typename T>
        constexpr bool isConfigStruct() {
            if constexpr (std::is_class_v<T>)
                return std::is_base_of_v<ConfigStruct<T>, T>;
            else
                return false;
        }
    }

    /** What the label of a field says, to describe the settings of a struct without one of its files. */
    struct ConfigLabel {
        std::string key;
        std::string description;
        ConfigNode::Type type = ConfigNode::Type::Null;
        /** What a file without the key gives; nothing when the file has to have it. */
        std::optional<ConfigNode> fallback;
        std::optional<Range> range;
        std::vector<std::string> choices;
    };

    /**
     * A struct whose fields carry their key as a label: struct Quest : falcon::ConfigStruct<Quest>. A field without a
     * Default has to be in the file, unless it is a std::optional, and a key no field has is refused. A field can be
     * another ConfigStruct, declared inside this one or not, alone, in a list or in a map.
     */
    template<typename T>
    class ConfigStruct {
    public:
        /** The struct with the Default of its fields. */
        static T defaults() {
            T value{};
            for (const Field &field: fields()) {
                if (field.mInitial)
                    field.mInitial(value);
                if (field.mReset)
                    field.mReset(value);
            }
            return value;
        }

        /** otherKeys ignores the keys no field has, for a file other programs read too. */
        static T read(const ConfigNode &node, bool otherKeys = false) {
            if (!node.isMap())
                throw node.error("expected a map, found " + node.describe());
            if (!otherKeys)
                refuseUnknown(node, "");
            T value{};
            for (const Field &field: fields())
                field.mRead(value, node);
            return value;
        }

        static ConfigNode write(const T &value) {
            ConfigNode node = ConfigNode::map();
            for (const Field &field: fields())
                field.mWrite(value, node);
            return node;
        }

        /** In the order of the fields. */
        static std::vector<ConfigLabel> labels() {
            std::vector<ConfigLabel> result;
            for (const Field &field: fields()) {
                result.push_back(field.mLabel);
                field.mDescribe(result.back());
            }
            return result;
        }

    protected:
        using Self = T;

        static bool label(void (*binder)()) {
            binder();
            return true;
        }

        template<typename Member, typename... Attributes>
        static void bindField(Member T::*member, const std::string &key, const char *description,
                              const Attributes &...attributes) {
            Field field;
            field.mLabel.key = key;
            field.mLabel.description = description == nullptr ? "" : description;
            if constexpr (detail::ConfigOptional<Member>::value)
                field.mReset = [member](T &value) { value.*member = Member(); };
            // a struct in this one has defaults of its own
            if constexpr (detail::isConfigStruct<Member>())
                field.mInitial = [member](T &value) { value.*member = Member::defaults(); };
            if constexpr (detail::isConfigEnum<Member>())
                field.mLabel.choices = detail::configEnumNames<Member>();
            (apply(field, member, attributes), ...);
            std::string comment = field.mLabel.description;
            if (!field.mLabel.choices.empty())
                comment += (comment.empty() ? "" : ": ") + Choices(field.mLabel.choices).text();

            // not now: this runs while the library loads, where an exception ends the server
            field.mDescribe = [member, reset = field.mReset](ConfigLabel &label) {
                if constexpr (detail::isConfigStruct<Member>()) {
                    static_cast<void>(member);
                    label.type = ConfigNode::Type::Map;
                    if (reset)
                        label.fallback = ConfigNode::map();
                } else {
                    // the zero of an enum may have no name
                    if constexpr (detail::isConfigEnum<Member>())
                        label.type = ConfigNode::Type::String;
                    else
                        label.type = ConfigType<Member>::write(Member()).type();
                    if (reset && !label.fallback) {
                        T value{};
                        reset(value);
                        label.fallback = ConfigType<Member>::write(value.*member);
                    }
                }
            };

            field.mRead = [member, key, reset = field.mReset, checks = field.mChecks](T &value, const ConfigNode &node) {
                const ConfigNode *found = node.find(key);
                if (reset && (found == nullptr || found->isNull()))
                    return reset(value);
                Member read = node.get<Member>(key);
                for (const auto &check: checks)
                    check(*found);
                value.*member = std::move(read);
            };
            field.mWrite = [member, key, comment, checks = field.mChecks](const T &value, ConfigNode &node) {
                ConfigNode written;
                try {
                    written = ConfigType<Member>::write(value.*member);
                    if (written.isNull())
                        return;
                    for (const auto &check: checks)
                        check(written);
                } catch (const ConfigError &error) {
                    throw ConfigError(error.what(), "", 0, key);
                }
                written.setComment(comment);
                node.set(key, written);
            };
            fields().push_back(std::move(field));
        }

    private:
        struct Field {
            ConfigLabel mLabel;
            std::function<void(ConfigLabel &)> mDescribe;
            std::function<void(T &)> mInitial;
            std::function<void(T &)> mReset;
            std::vector<std::function<void(const ConfigNode &)>> mChecks;
            std::function<void(T &, const ConfigNode &)> mRead;
            std::function<void(const T &, ConfigNode &)> mWrite;
        };

        static std::vector<Field> &fields() {
            static std::vector<Field> list;
            return list;
        }

        template<typename Member, typename Value>
        static void apply(Field &field, Member T::*member, const Default<Value> &fallback) {
            if constexpr (std::is_void_v<Value>) {
                field.mReset = field.mInitial ? field.mInitial : [](T &) {};
            } else {
                field.mReset = [member, value = static_cast<Member>(fallback.value)](T &target) {
                    target.*member = value;
                };
                // as it is written in the code: a float would change 0.85
                if constexpr (std::is_arithmetic_v<Value>)
                    field.mLabel.fallback = fallback.value;
            }
        }

        template<typename Member>
        static void apply(Field &field, Member T::*, const Range &range) {
            field.mLabel.range = range;
            field.mChecks.push_back([range](const ConfigNode &node) { range.check(node); });
        }

        template<typename Member>
        static void apply(Field &field, Member T::*, const Choices &choices) {
            field.mLabel.choices = choices.values;
            field.mChecks.push_back([choices](const ConfigNode &node) { choices.check(node); });
        }

        // a label may go through maps, "objective.type": those are known, not the other keys they have
        static void refuseUnknown(const ConfigNode &node, const std::string &prefix) {
            for (size_t index = 0; index < node.keys().size(); index++) {
                const std::string path = prefix + node.keys()[index];
                bool known = false;
                bool opens = false;
                for (const Field &field: fields()) {
                    known = known || field.mLabel.key == path;
                    opens = opens || field.mLabel.key.compare(0, path.size() + 1, path + ".") == 0;
                }
                if (known)
                    continue;
                const ConfigNode &value = node.items()[index];
                if (!opens)
                    throw value.error("unknown key");
                if (!value.isMap() && !value.isNull())
                    throw value.error("expected a map, found " + value.describe());
                refuseUnknown(value, path + ".");
            }
        }
    };

    template<typename T>
    struct ConfigType<T, std::enable_if_t<detail::isConfigStruct<T>()>> {
        static T read(const ConfigNode &node) {
            return ConfigStruct<T>::read(node);
        }

        static ConfigNode write(const T &value) {
            return ConfigStruct<T>::write(value);
        }
    };
}

// above a field of a ConfigStruct: its key, its description or nullptr for none, then Default, Range and Choices
#define FALCON_CONFIG(field, ...)                                                                                      \
    static void bindConfig_##field() {                                                                                 \
        bindField(&Self::field, __VA_ARGS__);                                                                          \
    }                                                                                                                  \
    inline static const bool configured_##field = label(&bindConfig_##field);
