#ifndef LUAINDTYPES_HPP
#define LUAINDTYPES_HPP
#include <sol/sol.hpp>
#include <string>
#include <format>
#include <charconv>
#include "Trading/Version.hpp"

namespace Core::Trading
{

enum class IndicatorTarget
{
    None,
    Price,
    Volume,
    Panel
};

inline IndicatorTarget stringToIndicatorTarget(std::string_view view)
{
    if (view == "price")
        return IndicatorTarget::Price;
    else if (view == "volume")
        return IndicatorTarget::Volume;
    else if (view == "panel")
        return IndicatorTarget::Panel;
    else
        return IndicatorTarget::None;
}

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

struct Rgba
{
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint8_t a = 255;

    std::optional<Rgba> from(std::string_view view)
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

    std::string to()
    {
        return std::format("#{:02x}{:02x}{:02x}{:02x}",
                           unsigned(a), unsigned(r), unsigned(g), unsigned(b));
    }
};

struct Colorized
{
    Rgba color;
};

// Описание одного выхода индикатора
struct LineDisplay : Colorized
{
    std::string name;
    Rgba colorNeg;
    double width = 1.5;
    LineStyle style = LineStyle::Line;
};

struct Range
{
    double from = 0;
    double to = 100;
};

// Закрашенная зона
struct BandDisplay : Colorized
{
    Range range;
};

struct IndicatorDisplay
{
    int  height = 120;
    int  precision = 2;
    bool symmetric = false;

    std::optional<double> baseline; // "нулевая" линия
    std::optional<Range> scale; // фиксированная шкала панели

    std::vector<double> levels; // горизонтальные пунктирные линии
    std::vector<BandDisplay> bands; // закрашенные зоны
    std::vector<LineDisplay> lines; // оформление выходов по индексам
};

struct IndicatorMetadata
{
    std::string name;
    std::string tf;
    std::string instrument;
    std::string description;
    IndicatorTarget target = IndicatorTarget::None;
    int apiVersion = API_VERSION_LUA_SCRIPTS;
    int period;
    int outputs;
};

struct ModuleInfo
{
    std::string path;
    sol::table script;
    sol::table instance;
    IndicatorMetadata meta;
    IndicatorDisplay display;
};

}

#endif // LUAINDTYPES_HPP
