#pragma once

#include <json.hpp>
#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace zoz::sdk {

struct SettingCurvePoint {
    int x{}, y{};
    bool operator==(const SettingCurvePoint&) const = default;
};
using SettingCurve = std::vector<SettingCurvePoint>;
inline constexpr std::size_t MaxSettingCurvePoints = 32;

// The wire value remains a string. Its JSON array holds integer percentages.
inline std::optional<SettingCurve> ParseSettingCurve(std::string_view text) {
    if (text.size() > 4096) return std::nullopt;
    const auto json = nlohmann::json::parse(text.begin(), text.end(), nullptr, false);
    if (!json.is_array() || json.size() < 2 || json.size() > MaxSettingCurvePoints) return std::nullopt;
    SettingCurve points;
    points.reserve(json.size());
    for (const auto& pair : json) {
        if (!pair.is_array() || pair.size() != 2) return std::nullopt;
        for (const auto& n : pair)
            if (!n.is_number_integer() || n < 0 || n > 100) return std::nullopt;
        SettingCurvePoint p{pair[0].get<int>(), pair[1].get<int>()};
        if (!points.empty() && p.x <= points.back().x) return std::nullopt;
        points.push_back(p);
    }
    if (points.front().x != 0 || points.back().x != 100) return std::nullopt;
    return points;
}

inline std::string FormatSettingCurve(const SettingCurve& points) {
    auto json = nlohmann::json::array();
    for (auto p : points) json.push_back({p.x, p.y});
    return json.dump();
}

// Both the argument and the return value use [0, 1]. Pass points from ParseSettingCurve.
inline double EvaluateSettingCurve(const SettingCurve& points, double input) {
    const double x = std::clamp(input, 0., 1.) * 100.;
    const auto right = std::lower_bound(points.begin(), points.end(), x,
        [](SettingCurvePoint p, double at) { return p.x < at; });
    if (right == points.end()) return points.empty() ? input : points.back().y / 100.;
    if (right == points.begin()) return right->y / 100.;
    const auto left = *(right - 1);
    return (left.y + (right->y - left.y) * ((x - left.x) / (right->x - left.x))) / 100.;
}
} // namespace zoz::sdk
