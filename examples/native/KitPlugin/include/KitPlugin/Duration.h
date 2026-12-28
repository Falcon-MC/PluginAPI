#pragma once

#include <falcon/Falcon.hpp>

#include <cstdint>
#include <optional>

/** A time typed as 30s, 5m or 2h. */
struct Duration {
    int64_t seconds;
};

/** A parameter type of this plugin: <wait: duration> in the text of a branch. */
template<>
struct falcon::CommandArgument<Duration> {
    static constexpr std::string_view NAME = "duration";
    static constexpr CommandParamType TYPE = CommandParamType::String;

    static std::optional<Duration> read(const CommandInput &input);
};
