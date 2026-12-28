#include "KitPlugin/Duration.h"

std::optional<Duration> falcon::CommandArgument<Duration>::read(const CommandInput &input) {
    const std::string &text = input.text();
    const char unit = text.empty() ? '\0' : text.back();
    const int64_t scale = unit == 's' ? 1 : unit == 'm' ? 60 : unit == 'h' ? 3600 : 0;

    int32_t count = 0;
    const char *end = text.data() + text.size() - (text.empty() ? 0 : 1);
    const std::from_chars_result result = std::from_chars(text.data(), end, count);
    if (scale == 0 || result.ec != std::errc() || result.ptr != end || count <= 0) {
        input.context.reply("\"" + text + "\" is not a duration: write 30s, 5m or 2h");
        return std::nullopt;
    }
    return Duration{count * scale};
}
