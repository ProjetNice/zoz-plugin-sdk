#pragma once

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <span>
#include <string>
#include <vector>

namespace zoz::sdk::projection {

// "ZL2D" v1, little endian. Header words: magic, version, count, reserved zero.
// Record words: shape, RGBA, x0, y0, x1, y1, thickness; floats are IEEE binary32.
// Positions are fractions of the complete unrotated video. Width is in ImGui
// display pixels. Straight RGBA (red in the low byte) matches the host's alpha blend.
enum class LayerShape : std::uint32_t { Line = 1, Outline = 2, Fill = 3 };
struct LayerPrimitive {
    LayerShape shape{LayerShape::Line};
    std::uint32_t rgba{0xffffffffu};
    float x0{}, y0{}, x1{}, y1{}, thickness{1.f};
};

inline constexpr std::size_t MaxLayerPrimitives = 1024;
inline constexpr std::size_t LayerHeaderBytes = 16;
inline constexpr std::size_t LayerRecordBytes = 28;
inline constexpr std::size_t MaxLayerBytes = LayerHeaderBytes + MaxLayerPrimitives * LayerRecordBytes;

namespace layer_detail {
inline constexpr std::uint32_t Magic = 0x44324c5au; // Z L 2 D
static_assert(std::endian::native == std::endian::little);
static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559);

inline void Put(std::uint8_t* out, std::uint32_t word) { std::memcpy(out, &word, 4); }
inline std::uint32_t Get(const std::uint8_t* in) {
    std::uint32_t word;
    std::memcpy(&word, in, 4);
    return word;
}
inline bool Valid(const LayerPrimitive& p) {
    const auto unit = [](float v) { return v >= 0.f && v <= 1.f; };
    if (!unit(p.x0) || !unit(p.y0) || !unit(p.x1) || !unit(p.y1) ||
        !(p.thickness >= .25f && p.thickness <= 32.f)) return false;
    if (p.shape == LayerShape::Line) return true;
    return (p.shape == LayerShape::Fill || p.shape == LayerShape::Outline) &&
           p.x0 <= p.x1 && p.y0 <= p.y1;
}
} // namespace layer_detail

inline bool EncodeLayer(std::span<const LayerPrimitive> primitives, std::vector<std::uint8_t>& out) {
    if (primitives.size() > MaxLayerPrimitives) return false;
    for (const auto& p : primitives) if (!layer_detail::Valid(p)) return false;
    out.resize(LayerHeaderBytes + primitives.size() * LayerRecordBytes);
    auto* cursor = out.data();
    layer_detail::Put(cursor, layer_detail::Magic);
    layer_detail::Put(cursor + 4, 1);
    layer_detail::Put(cursor + 8, static_cast<std::uint32_t>(primitives.size()));
    layer_detail::Put(cursor + 12, 0);
    cursor += LayerHeaderBytes;
    for (const auto& p : primitives) {
        layer_detail::Put(cursor, static_cast<std::uint32_t>(p.shape));
        layer_detail::Put(cursor + 4, p.rgba);
        layer_detail::Put(cursor + 8, std::bit_cast<std::uint32_t>(p.x0));
        layer_detail::Put(cursor + 12, std::bit_cast<std::uint32_t>(p.y0));
        layer_detail::Put(cursor + 16, std::bit_cast<std::uint32_t>(p.x1));
        layer_detail::Put(cursor + 20, std::bit_cast<std::uint32_t>(p.y1));
        layer_detail::Put(cursor + 24, std::bit_cast<std::uint32_t>(p.thickness));
        cursor += LayerRecordBytes;
    }
    return true;
}

// Decode a private copy. On rejection, no partially decoded commands survive.
inline bool DecodeLayer(std::span<const std::uint8_t> bytes, std::vector<LayerPrimitive>& out) {
    out.clear();
    if (bytes.size() < LayerHeaderBytes || bytes.size() > MaxLayerBytes) return false;
    const auto* cursor = bytes.data();
    const auto count = layer_detail::Get(cursor + 8);
    if (layer_detail::Get(cursor) != layer_detail::Magic || layer_detail::Get(cursor + 4) != 1 ||
        layer_detail::Get(cursor + 12) != 0 || count > MaxLayerPrimitives ||
        bytes.size() != LayerHeaderBytes + count * LayerRecordBytes) return false;
    cursor += LayerHeaderBytes;
    out.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i, cursor += LayerRecordBytes) {
        LayerPrimitive p{static_cast<LayerShape>(layer_detail::Get(cursor)), layer_detail::Get(cursor + 4),
            std::bit_cast<float>(layer_detail::Get(cursor + 8)), std::bit_cast<float>(layer_detail::Get(cursor + 12)),
            std::bit_cast<float>(layer_detail::Get(cursor + 16)), std::bit_cast<float>(layer_detail::Get(cursor + 20)),
            std::bit_cast<float>(layer_detail::Get(cursor + 24))};
        if (!layer_detail::Valid(p)) { out.clear(); return false; }
        out.push_back(p);
    }
    return true;
}

// ============================================================================
// "ZL2D" v2: Rich 2D Vector + Typography + Sprite Primitives (backward-compatible)
// ============================================================================
enum class LayerShapeV2 : std::uint32_t {
    Line = 1,
    Outline = 2,
    Fill = 3,
    CircleOutline = 4,
    CircleFilled = 5,
    Arc = 6,
    SectorFilled = 7,
    PolygonOutline = 8,
    PolygonFilled = 9,
    TextLabel = 10,
    Sprite = 11,
};

enum class LayerSpriteKind : std::uint32_t {
    Crosshair = 1,
    WarningTriangle = 2,
    WaypointPin = 3,
    LockShield = 4,
};

struct LayerCommandV2 {
    LayerShapeV2 shape{LayerShapeV2::Line};
    std::uint32_t rgba{0xffffffffu};
    std::uint32_t rgba2{0x00000000u}; // Secondary color (e.g. TextLabel pill backdrop or fill)
    float x0{}, y0{}, x1{}, y1{};
    float param0{1.f};                // thickness (rects/lines), radius (circle/arc/sector), font_scale (text), sprite_id
    float param1{0.f};                // rounding (rects), thickness (circle/arc), padding (text), angle_rad (sprite)
    std::vector<float> polygon_xy;    // Interleaved [x0, y0, x1, y1, ...] in normalized [0,1] coords
    std::string text_utf8;            // UTF-8 string for TextLabel (up to 128 bytes)
};

inline constexpr std::size_t LayerV2HeaderBytes = 24;
inline constexpr std::size_t LayerV2RecordHeaderBytes = 40;
inline constexpr std::size_t MaxLayerV2PayloadBytes = 128u * 1024u;
inline constexpr std::size_t MaxLayerV2PolyVertices = 32;
inline constexpr std::size_t MaxLayerV2TextBytes = 128;

namespace layer_detail {

inline bool UnitCoord(float v) noexcept { return std::isfinite(v) && v >= 0.f && v <= 1.f; }
inline bool FiniteVal(float v) noexcept { return std::isfinite(v); }

inline bool ValidV2(const LayerCommandV2& c) noexcept {
    switch (c.shape) {
    case LayerShapeV2::Line:
        return UnitCoord(c.x0) && UnitCoord(c.y0) && UnitCoord(c.x1) && UnitCoord(c.y1) &&
               c.param0 >= 0.25f && c.param0 <= 32.f;
    case LayerShapeV2::Outline:
    case LayerShapeV2::Fill:
        return UnitCoord(c.x0) && UnitCoord(c.y0) && UnitCoord(c.x1) && UnitCoord(c.y1) &&
               c.x0 <= c.x1 && c.y0 <= c.y1 &&
               c.param0 >= 0.25f && c.param0 <= 32.f && c.param1 >= 0.f && c.param1 <= 64.f;
    case LayerShapeV2::CircleOutline:
    case LayerShapeV2::CircleFilled:
        return UnitCoord(c.x0) && UnitCoord(c.y0) &&
               FiniteVal(c.param0) && c.param0 > 0.f && c.param0 <= 1.f &&
               c.param1 >= 0.25f && c.param1 <= 32.f;
    case LayerShapeV2::Arc:
    case LayerShapeV2::SectorFilled:
        return UnitCoord(c.x0) && UnitCoord(c.y0) &&
               FiniteVal(c.x1) && FiniteVal(c.y1) &&
               FiniteVal(c.param0) && c.param0 > 0.f && c.param0 <= 1.f &&
               c.param1 >= 0.25f && c.param1 <= 32.f;
    case LayerShapeV2::PolygonOutline:
    case LayerShapeV2::PolygonFilled: {
        if (c.polygon_xy.size() < 6 || (c.polygon_xy.size() % 2) != 0 ||
            (c.polygon_xy.size() / 2) > MaxLayerV2PolyVertices) return false;
        if (!(c.param0 >= 0.25f && c.param0 <= 32.f)) return false;
        for (float v : c.polygon_xy) if (!UnitCoord(v)) return false;
        return true;
    }
    case LayerShapeV2::TextLabel:
        return UnitCoord(c.x0) && UnitCoord(c.y0) &&
               !c.text_utf8.empty() && c.text_utf8.size() <= MaxLayerV2TextBytes &&
               c.text_utf8.find('\0') == std::string::npos &&
               FiniteVal(c.param0) && c.param0 >= 0.5f && c.param0 <= 3.0f &&
               FiniteVal(c.param1) && c.param1 >= 0.f && c.param1 <= 24.f;
    case LayerShapeV2::Sprite:
        return UnitCoord(c.x0) && UnitCoord(c.y0) && UnitCoord(c.x1) && UnitCoord(c.y1) &&
               c.x0 <= c.x1 && c.y0 <= c.y1 &&
               c.param0 >= 1.f && c.param0 <= 16.f && FiniteVal(c.param1);
    }
    return false;
}

} // namespace layer_detail

inline bool EncodeLayerV2(std::span<const LayerCommandV2> commands, std::vector<std::uint8_t>& out) {
    out.clear();
    if (commands.size() > MaxLayerPrimitives) return false;
    std::size_t total = LayerV2HeaderBytes;
    for (const auto& c : commands) {
        if (!layer_detail::ValidV2(c)) return false;
        std::size_t extra = 0;
        if (c.shape == LayerShapeV2::PolygonOutline || c.shape == LayerShapeV2::PolygonFilled) {
            extra = c.polygon_xy.size() * 4u;
        } else if (c.shape == LayerShapeV2::TextLabel) {
            extra = (c.text_utf8.size() + 3u) & ~std::size_t{3};
        }
        total += LayerV2RecordHeaderBytes + extra;
        if (total > MaxLayerV2PayloadBytes) return false;
    }

    out.assign(total, 0);
    auto* cur = out.data();
    layer_detail::Put(cur + 0, layer_detail::Magic);
    layer_detail::Put(cur + 4, 2u);
    layer_detail::Put(cur + 8, static_cast<std::uint32_t>(commands.size()));
    layer_detail::Put(cur + 12, static_cast<std::uint32_t>(total));
    layer_detail::Put(cur + 16, 0u);
    layer_detail::Put(cur + 20, 0u);
    cur += LayerV2HeaderBytes;

    for (const auto& c : commands) {
        std::uint32_t raw_data_bytes = 0;
        std::uint32_t padded_bytes = 0;
        if (c.shape == LayerShapeV2::PolygonOutline || c.shape == LayerShapeV2::PolygonFilled) {
            raw_data_bytes = static_cast<std::uint32_t>(c.polygon_xy.size() * 4u);
            padded_bytes = raw_data_bytes;
        } else if (c.shape == LayerShapeV2::TextLabel) {
            raw_data_bytes = static_cast<std::uint32_t>(c.text_utf8.size());
            padded_bytes = (raw_data_bytes + 3u) & ~3u;
        }
        layer_detail::Put(cur + 0, static_cast<std::uint32_t>(c.shape));
        layer_detail::Put(cur + 4, c.rgba);
        layer_detail::Put(cur + 8, c.rgba2);
        layer_detail::Put(cur + 12, std::bit_cast<std::uint32_t>(c.x0));
        layer_detail::Put(cur + 16, std::bit_cast<std::uint32_t>(c.y0));
        layer_detail::Put(cur + 20, std::bit_cast<std::uint32_t>(c.x1));
        layer_detail::Put(cur + 24, std::bit_cast<std::uint32_t>(c.y1));
        layer_detail::Put(cur + 28, std::bit_cast<std::uint32_t>(c.param0));
        layer_detail::Put(cur + 32, std::bit_cast<std::uint32_t>(c.param1));
        layer_detail::Put(cur + 36, raw_data_bytes);
        cur += LayerV2RecordHeaderBytes;
        if (raw_data_bytes > 0) {
            if (c.shape == LayerShapeV2::TextLabel) {
                std::memcpy(cur, c.text_utf8.data(), raw_data_bytes);
            } else {
                for (std::size_t i = 0; i < c.polygon_xy.size(); ++i) {
                    layer_detail::Put(cur + i * 4u, std::bit_cast<std::uint32_t>(c.polygon_xy[i]));
                }
            }
            cur += padded_bytes;
        }
    }
    return true;
}

// Decodes both ZL2D v1 and ZL2D v2 frames into a unified LayerCommandV2 vector.
inline bool DecodeLayerV2(std::span<const std::uint8_t> bytes, std::vector<LayerCommandV2>& out) {
    out.clear();
    if (bytes.size() < LayerHeaderBytes || bytes.size() > MaxLayerV2PayloadBytes) return false;
    const std::uint32_t magic = layer_detail::Get(bytes.data());
    const std::uint32_t version = layer_detail::Get(bytes.data() + 4);
    if (magic != layer_detail::Magic) return false;

    if (version == 1u) {
        std::vector<LayerPrimitive> v1;
        if (!DecodeLayer(bytes, v1)) return false;
        out.reserve(v1.size());
        for (const auto& p : v1) {
            LayerCommandV2 c;
            c.shape = static_cast<LayerShapeV2>(p.shape);
            c.rgba = p.rgba;
            c.x0 = p.x0;
            c.y0 = p.y0;
            c.x1 = p.x1;
            c.y1 = p.y1;
            c.param0 = p.thickness;
            c.param1 = 0.f;
            out.push_back(std::move(c));
        }
        return true;
    }

    if (version != 2u || bytes.size() < LayerV2HeaderBytes) return false;
    const auto* cur = bytes.data();
    const std::uint32_t count = layer_detail::Get(cur + 8);
    const std::uint32_t declared_bytes = layer_detail::Get(cur + 12);
    if (count > MaxLayerPrimitives || declared_bytes != bytes.size()) return false;
    cur += LayerV2HeaderBytes;
    std::size_t remaining = bytes.size() - LayerV2HeaderBytes;

    out.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        if (remaining < LayerV2RecordHeaderBytes) { out.clear(); return false; }
        LayerCommandV2 c;
        c.shape = static_cast<LayerShapeV2>(layer_detail::Get(cur + 0));
        c.rgba = layer_detail::Get(cur + 4);
        c.rgba2 = layer_detail::Get(cur + 8);
        c.x0 = std::bit_cast<float>(layer_detail::Get(cur + 12));
        c.y0 = std::bit_cast<float>(layer_detail::Get(cur + 16));
        c.x1 = std::bit_cast<float>(layer_detail::Get(cur + 20));
        c.y1 = std::bit_cast<float>(layer_detail::Get(cur + 24));
        c.param0 = std::bit_cast<float>(layer_detail::Get(cur + 28));
        c.param1 = std::bit_cast<float>(layer_detail::Get(cur + 32));
        const std::uint32_t raw_data_bytes = layer_detail::Get(cur + 36);
        cur += LayerV2RecordHeaderBytes;
        remaining -= LayerV2RecordHeaderBytes;

        std::uint32_t padded = 0;
        if (c.shape == LayerShapeV2::TextLabel) {
            if (raw_data_bytes == 0 || raw_data_bytes > MaxLayerV2TextBytes) { out.clear(); return false; }
            padded = (raw_data_bytes + 3u) & ~3u;
            if (remaining < padded) { out.clear(); return false; }
            c.text_utf8.assign(reinterpret_cast<const char*>(cur), raw_data_bytes);
        } else if (c.shape == LayerShapeV2::PolygonOutline || c.shape == LayerShapeV2::PolygonFilled) {
            if (raw_data_bytes < 24 || (raw_data_bytes % 8u) != 0 ||
                (raw_data_bytes / 8u) > MaxLayerV2PolyVertices) { out.clear(); return false; }
            padded = raw_data_bytes;
            if (remaining < padded) { out.clear(); return false; }
            const std::size_t nfloats = raw_data_bytes / 4u;
            c.polygon_xy.resize(nfloats);
            for (std::size_t k = 0; k < nfloats; ++k) {
                c.polygon_xy[k] = std::bit_cast<float>(layer_detail::Get(cur + k * 4u));
            }
        } else if (raw_data_bytes != 0) {
            out.clear();
            return false;
        }
        cur += padded;
        remaining -= padded;
        if (!layer_detail::ValidV2(c)) { out.clear(); return false; }
        out.push_back(std::move(c));
    }
    if (remaining != 0) { out.clear(); return false; }
    return true;
}

} // namespace zoz::sdk::projection
