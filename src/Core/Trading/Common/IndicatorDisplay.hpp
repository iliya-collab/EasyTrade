#ifndef INDICATORDISPLAY_HPP
#define INDICATORDISPLAY_HPP

#include <vector>
#include <string>
#include <format>
#include <charconv>
#include <optional>
#include "Trading/Version.hpp"

namespace Core::Trading
{

enum class LineStyle
{
    None,
    Line,
    Histogram,
    Area,
    Step,
    Dots
};

inline LineStyle stringToLineStyle(std::string_view view)
{
    if (view == "line")
        return LineStyle::Line;
    else if (view == "histogram")
        return LineStyle::Histogram;
    else if (view == "area")
        return LineStyle::Area;
    else if (view == "step")
        return LineStyle::Step;
    else if (view == "dots")
        return LineStyle::Dots;
    else
        return LineStyle::None;
}

inline std::string lineStyleToString(LineStyle style)
{
    switch (style)
    {
    case LineStyle::Line:
        return "line";
    case LineStyle::Histogram:
        return "histogram";
    case LineStyle::Area:
        return "area";
    case LineStyle::Step:
        return "step";
    case LineStyle::Dots:
        return "dots";
    default:
        return "";
    }
}

struct Rgba
{
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
    std::uint8_t a = 255;

    bool operator==(const Rgba&) const = default;
};

inline std::optional<Rgba> fromString(std::string_view view)
{
    if (view.size() != 7 && view.size() != 9 || view[0] != '#')
        return std::nullopt;

    std::uint32_t v = 0;
    const char* end = view.data() + view.size();
    auto [p, ec] = std::from_chars(view.data() + 1, end, v, 16);
    if (ec != std::errc{} || p != end)
        return std::nullopt;

    Rgba c;

    c.b = static_cast<std::uint8_t>(v & 0xFF);
    c.g = static_cast<std::uint8_t>((v >> 8) & 0xFF);
    c.r = static_cast<std::uint8_t>((v >> 16) & 0xFF);
    if (view.size() == 9)
        c.a = static_cast<std::uint8_t>((v >> 24) & 0xFF);

    return c;
}

inline std::string toString(Rgba color)
{
    return std::format("#{:02x}{:02x}{:02x}{:02x}",
                       unsigned(color.a), unsigned(color.r),
                       unsigned(color.g), unsigned(color.b));
}

struct Colorized
{
    Rgba color;

    bool operator==(const Colorized&) const = default;
};

// Описание одного выхода индикатора
struct LineDisplay : Colorized
{
    std::string name;
    Rgba colorNeg;
    double width = 1.5;
    LineStyle style = LineStyle::Line;

    bool operator==(const LineDisplay&) const = default;
};

struct Range
{
    double from = 0;
    double to = 100;

    bool operator==(const Range&) const = default;
};

// Закрашенная зона
struct BandDisplay : Colorized
{
    Range range;

    bool operator==(const BandDisplay&) const = default;
};

struct IndicatorDisplay
{
    int apiVersion = API_VERSION_LUA_SCRIPTS;
    int  height = 120;
    int  precision = 2;
    bool symmetric = false;

    std::optional<double> baseline; // "нулевая" линия
    std::optional<Range> scale; // фиксированная шкала панели

    std::vector<double> levels; // горизонтальные пунктирные линии
    std::vector<BandDisplay> bands; // закрашенные зоны
    std::vector<LineDisplay> lines; // оформление выходов по индексам

    bool operator==(const IndicatorDisplay&) const = default;
};

}

#endif // INDICATORDISPLAY_HPP
