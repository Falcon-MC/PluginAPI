#pragma once

#include "falcon/Api.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <typeinfo>
#include <vector>

namespace falcon {
    /** Numbers where the caller has them: valid during the call only. */
    template<typename T>
    class ServiceArray {
    public:
        ServiceArray(const T *data, size_t size) : mData(data), mSize(size) {
        }

        const T *data() const {
            return mData;
        }

        size_t size() const {
            return mSize;
        }

        bool empty() const {
            return mSize == 0;
        }

        const T *begin() const {
            return mData;
        }

        const T *end() const {
            return mData + mSize;
        }

        const T &operator[](size_t index) const {
            return mData[index];
        }

    private:
        const T *mData;
        size_t mSize;
    };

    namespace detail {
        template<typename T>
        struct ServiceList {
            using Element = void;
        };

        template<typename T, typename Allocator>
        struct ServiceList<std::vector<T, Allocator>> {
            using Element = T;
        };

        template<typename T, size_t Size>
        struct ServiceList<std::array<T, Size>> {
            using Element = T;
        };

        template<typename T, size_t Size>
        struct ServiceList<T[Size]> {
            using Element = T;
        };

        template<typename T>
        struct ServiceView {
            using Element = void;
        };

        template<typename T>
        struct ServiceView<ServiceArray<T>> {
            using Element = T;
        };

        template<typename T>
        struct ServiceReference {
            using Target = void;
        };

        template<typename T>
        struct ServiceReference<std::reference_wrapper<T>> {
            using Target = T;
        };

        template<typename T>
        inline constexpr bool IS_OPTIONAL = false;

        template<typename T>
        inline constexpr bool IS_OPTIONAL<std::optional<T>> = true;

        template<typename T>
        inline constexpr bool IS_SERVICE_TEXT = std::is_convertible_v<const T &, std::string_view>;

        template<>
        inline constexpr bool IS_SERVICE_TEXT<void> = false;

        template<typename T>
        inline constexpr bool UNSUPPORTED = false;

        // NULL for what has no array type: bool, the other widths and everything that is no number
        template<typename T>
        constexpr FalconServiceValueType serviceArrayType() {
            if constexpr (std::is_same_v<T, uint8_t>)
                return FALCON_SERVICE_VALUE_BYTES;
            else if constexpr (std::is_same_v<T, float>)
                return FALCON_SERVICE_VALUE_FLOATS;
            else if constexpr (std::is_same_v<T, double>)
                return FALCON_SERVICE_VALUE_DOUBLES;
            else if constexpr (std::is_same_v<T, int> || std::is_same_v<T, long> || std::is_same_v<T, long long>)
                return sizeof(T) == sizeof(int32_t) ? FALCON_SERVICE_VALUE_INTS : FALCON_SERVICE_VALUE_LONGS;
            else
                return FALCON_SERVICE_VALUE_NULL;
        }

        template<typename T>
        int64_t serviceObjectType() {
            static const int64_t hash = [] {
                uint64_t value = 14695981039346656037u;
                for (const char *name = typeid(T).name(); *name != '\0'; ++name)
                    value = (value ^ (unsigned char) *name) * 1099511628211u;
                return (int64_t) value;
            }();
            return hash;
        }

        inline uint32_t serviceCount(size_t size) {
            if (size > std::numeric_limits<uint32_t>::max())
                throw std::length_error("A service value is too large");
            return (uint32_t) size;
        }

        template<typename T>
        FalconServiceValue serviceObject(const T &object, FalconServiceValueType type) {
            return {type, serviceCount(sizeof(T)), serviceObjectType<T>(), 0, std::addressof(object)};
        }

        // points into value, and into texts for a list of them
        template<typename T>
        FalconServiceValue lowerService(const T &value, std::vector<FalconServiceText> &texts) {
            using Target = typename ServiceReference<T>::Target;
            using Element = std::remove_cv_t<typename ServiceList<T>::Element>;
            if constexpr (std::is_null_pointer_v<T>) {
                return {FALCON_SERVICE_VALUE_NULL, 0, 0, 0, nullptr};
            } else if constexpr (IS_OPTIONAL<T>) {
                return value ? lowerService(*value, texts) : lowerService(nullptr, texts);
            } else if constexpr (!std::is_void_v<Target>) {
                return serviceObject<std::remove_const_t<Target>>(
                        value.get(), std::is_const_v<Target> ? FALCON_SERVICE_VALUE_OBJECT
                                                             : FALCON_SERVICE_VALUE_MUTABLE_OBJECT);
            } else if constexpr (std::is_same_v<T, bool>) {
                return {FALCON_SERVICE_VALUE_BOOL, 0, value ? 1 : 0, 0, nullptr};
            } else if constexpr (std::is_integral_v<T> || std::is_enum_v<T>) {
                return {FALCON_SERVICE_VALUE_INTEGER, 0, (int64_t) value, 0, nullptr};
            } else if constexpr (std::is_floating_point_v<T>) {
                return {FALCON_SERVICE_VALUE_NUMBER, 0, 0, (double) value, nullptr};
            } else if constexpr (IS_SERVICE_TEXT<T>) {
                const std::string_view text = value;
                return {FALCON_SERVICE_VALUE_TEXT, serviceCount(text.size()), 0, 0, text.data()};
            } else if constexpr (serviceArrayType<Element>() != FALCON_SERVICE_VALUE_NULL) {
                return {serviceArrayType<Element>(), serviceCount(std::size(value)), 0, 0, std::data(value)};
            } else if constexpr (IS_SERVICE_TEXT<Element>) {
                texts.reserve(std::size(value));
                for (const auto &element: value) {
                    const std::string_view text = element;
                    texts.push_back({text.data(), serviceCount(text.size())});
                }
                return {FALCON_SERVICE_VALUE_TEXTS, serviceCount(texts.size()), 0, 0, texts.data()};
            } else {
                static_assert(!std::is_pointer_v<T>, "Pass the object itself, std::ref of it or a smart pointer");
                return serviceObject(value, FALCON_SERVICE_VALUE_OBJECT);
            }
        }

        template<typename T>
        const T *readServiceObject(const FalconServiceValue &value) {
            if ((value.type != FALCON_SERVICE_VALUE_OBJECT && value.type != FALCON_SERVICE_VALUE_MUTABLE_OBJECT)
                || value.count != sizeof(T) || value.integer != serviceObjectType<T>())
                return nullptr;
            return static_cast<const T *>(value.data);
        }

        // empty when the value has another type, or does not fit
        template<typename T>
        std::optional<T> readService(const FalconServiceValue &value) {
            using View = typename ServiceView<T>::Element;
            using Element = typename ServiceList<T>::Element;
            if constexpr (std::is_same_v<T, bool>) {
                if (value.type != FALCON_SERVICE_VALUE_BOOL)
                    return std::nullopt;
                return value.integer != 0;
            } else if constexpr (std::is_enum_v<T>) {
                const auto number = readService<std::underlying_type_t<T>>(value);
                return number ? std::optional<T>((T) *number) : std::nullopt;
            } else if constexpr (std::is_integral_v<T>) {
                if (value.type != FALCON_SERVICE_VALUE_INTEGER || (int64_t) (T) value.integer != value.integer)
                    return std::nullopt;
                return (T) value.integer;
            } else if constexpr (std::is_floating_point_v<T>) {
                if (value.type == FALCON_SERVICE_VALUE_NUMBER)
                    return (T) value.number;
                if (value.type == FALCON_SERVICE_VALUE_INTEGER)
                    return (T) value.integer;
                return std::nullopt;
            } else if constexpr (std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view>) {
                if (value.type != FALCON_SERVICE_VALUE_TEXT)
                    return std::nullopt;
                return T(std::string_view(static_cast<const char *>(value.data), value.count));
            } else if constexpr (!std::is_void_v<View>) {
                static_assert(serviceArrayType<View>() != FALCON_SERVICE_VALUE_NULL, "No array of these");
                if (value.type != serviceArrayType<View>())
                    return std::nullopt;
                return T(static_cast<const View *>(value.data), value.count);
            } else if constexpr (std::is_same_v<T, std::vector<Element>>
                                 && serviceArrayType<Element>() != FALCON_SERVICE_VALUE_NULL) {
                const auto view = readService<ServiceArray<Element>>(value);
                return view ? std::optional<T>(std::in_place, view->begin(), view->end()) : std::nullopt;
            } else if constexpr (std::is_same_v<T, std::vector<std::string>>
                                 || std::is_same_v<T, std::vector<std::string_view>>) {
                if (value.type != FALCON_SERVICE_VALUE_TEXTS)
                    return std::nullopt;
                T texts;
                texts.reserve(value.count);
                const auto *entries = static_cast<const FalconServiceText *>(value.data);
                for (uint32_t index = 0; index < value.count; ++index)
                    texts.emplace_back(std::string_view(entries[index].data, entries[index].size));
                return texts;
            } else {
                static_assert(!std::is_pointer_v<T>, "Read an object with object() or mutableObject()");
                const T *object = readServiceObject<T>(value);
                return object == nullptr ? std::nullopt : std::optional<T>(*object);
            }
        }

        template<typename Result>
        struct ServiceAnswer {
            static_assert(!std::is_same_v<Result, std::string_view>
                                  && std::is_void_v<typename ServiceView<Result>::Element>,
                          "The answer is gone once the call returns: ask for a std::string or a std::vector");

            std::optional<Result> mValue;
            std::exception_ptr mFailure;

            static void receive(const FalconServiceValue *value, void *replyData) {
                auto &answer = *static_cast<ServiceAnswer *>(replyData);
                // not through the frames of the provider and the server
                try {
                    answer.mValue = readService<Result>(*value);
                } catch (...) {
                    answer.mFailure = std::current_exception();
                }
            }
        };

        // the name as the caller has it, without a std::string made for a literal
        class ServiceName {
        public:
            ServiceName(const char *name) : mName(name) {
            }

            ServiceName(const std::string &name) : mName(name.c_str()) {
            }

            const char *text() const {
                return mName;
            }

        private:
            const char *mName;
        };
    }

    /** What a caller passed to a service of provideValues, where the caller has it: valid during the call only. */
    class ServiceArguments {
    public:
        ServiceArguments(const FalconServiceValue *values, uint32_t count) : mValues(values), mCount(count) {
        }

        uint32_t size() const {
            return mCount;
        }

        /**
         * Empty without that argument, for another type, and for an integer T cannot hold. std::string_view and
         * ServiceArray read in place; std::string, std::vector and objects are copies.
         */
        template<typename T>
        std::optional<T> get(uint32_t index) const {
            return index < mCount ? detail::readService<T>(mValues[index]) : std::nullopt;
        }

        /**
         * The caller's own struct, class or container. Null without that argument and for another type. Both plugins
         * must be built with the same compiler, standard library and definition of T.
         */
        template<typename T>
        const T *object(uint32_t index) const {
            return index < mCount ? detail::readServiceObject<T>(mValues[index]) : nullptr;
        }

        /** The same one to change, null unless the caller passed it with std::ref. */
        template<typename T>
        T *mutableObject(uint32_t index) const {
            if (index >= mCount || mValues[index].type != FALCON_SERVICE_VALUE_MUTABLE_OBJECT)
                return nullptr;
            return const_cast<T *>(detail::readServiceObject<T>(mValues[index]));
        }

    private:
        const FalconServiceValue *mValues;
        uint32_t mCount;
    };
}
