#pragma once

#include <array>
#include <charconv>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace zoz::sdk {

// Declarative string settings with format "color" use #RRGGBBAA on disk and on the wire.
using SettingRgba = std::array<std::uint8_t, 4>;

inline std::optional<SettingRgba> ParseSettingColor(std::string_view text) {
    if (text.size() != 9 || text.front() != '#') return std::nullopt;
    std::uint32_t packed{};
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data() + 1, end, packed, 16);
    if (result.ec != std::errc{} || result.ptr != end) return std::nullopt;
    return SettingRgba{static_cast<std::uint8_t>(packed >> 24), static_cast<std::uint8_t>(packed >> 16),
                       static_cast<std::uint8_t>(packed >> 8), static_cast<std::uint8_t>(packed)};
}

inline std::string FormatSettingColor(const SettingRgba& color) {
    constexpr char hex[] = "0123456789ABCDEF";
    std::string text = "#00000000";
    for (std::size_t channel = 0; channel < color.size(); ++channel) {
        text[1 + 2 * channel] = hex[color[channel] >> 4];
        text[2 + 2 * channel] = hex[color[channel] & 15];
    }
    return text;
}

} // namespace zoz::sdk
