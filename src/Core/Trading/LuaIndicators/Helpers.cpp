#include "Helpers.hpp"
#include "Trading/Lua/Parser.hpp"

std::expected<Core::Trading::IndicatorDisplay, std::string> Core::Trading::Helpers::parseDisplay(const sol::table &display)
{
    using namespace Lua;
    constexpr std::size_t kMaxEntries = 16;

    IndicatorDisplay d;

    // ---- height, precision, symmetric, baseline ----
    auto height = readOptional<int>(display, "height");
    if (!height)
        return std::unexpected(height.error());
    if (*height)
    {
        if (**height < 60 || **height > 600)
            return std::unexpected("height: must be in [60, 600]");
        d.height = **height;
    }

    auto precision = readOptional<int>(display, "precision");
    if (!precision)
        return std::unexpected(precision.error());
    if (*precision)
    {
        if (**precision < 0 || **precision > 8)
            return std::unexpected("precision: must be in [0, 8]");
        d.precision = **precision;
    }

    auto symmetric = readOptional<bool>(display, "symmetric");
    if (!symmetric)
        return std::unexpected(symmetric.error());
    if (*symmetric)
        d.symmetric = **symmetric;

    auto baseline = readOptional<double>(display, "baseline");
    if (!baseline)
        return std::unexpected(baseline.error());
    d.baseline = *baseline;

    // ---- levels ----
    auto levels = readArray<double>(display, "levels", kMaxEntries);
    if (!levels)
        return std::unexpected(levels.error());
    d.levels = std::move(*levels);

    // ---- scale ----
    auto scale = readTable(display, "scale");
    if (!scale)
        return std::unexpected(scale.error());
    if (*scale)
    {
        auto lo = readRequired<double>(**scale, "min");
        if (!lo)
            return std::unexpected(std::format("scale.{}", lo.error()));
        auto hi = readRequired<double>(**scale, "max");
        if (!hi)
            return std::unexpected(std::format("scale.{}", hi.error()));
        if (*lo >= *hi)
            return std::unexpected("scale: 'min' must be less than 'max'");

        d.scale = Range{ *lo, *hi };
    }

    // ---- bands ----
    auto bands = readTables(display, "bands", kMaxEntries);
    if (!bands)
        return std::unexpected(bands.error());

    for (std::size_t i = 0; i < bands->size(); ++i)
    {
        const sol::table& b = (*bands)[i];
        const std::string at = std::format("bands[{}]", i + 1);

        auto from = readRequired<double>(b, "from");
        if (!from)
            return std::unexpected(std::format("{}.{}", at, from.error()));
        auto to = readRequired<double>(b, "to");
        if (!to)
            return std::unexpected(std::format("{}.{}", at, to.error()));
        if (*from >= *to)
            return std::unexpected(std::format("{}: 'from' must be less than 'to'", at));

        BandDisplay band;
        band.range = Range{ *from, *to };
        band.color = Rgba{ 120, 120, 120, 40 };      // без color: бледно-серая зона, а не белая

        auto color = readOptional<std::string>(b, "color");
        if (!color)
            return std::unexpected(std::format("{}.{}", at, color.error()));
        if (*color)
        {
            auto c = fromString(**color);
            if (!c)
                return std::unexpected(std::format("{}.color: expected '#rrggbb' or '#aarrggbb'", at));
            band.color = *c;
        }

        d.bands.push_back(std::move(band));
    }

    // ---- lines ----
    auto lines = readTables(display, "lines", kMaxEntries);
    if (!lines)
        return std::unexpected(lines.error());

    for (std::size_t i = 0; i < lines->size(); ++i)
    {
        const sol::table& l = (*lines)[i];
        const std::string at = std::format("lines[{}]", i + 1);

        LineDisplay line;

        auto name = readOptional<std::string>(l, "name");
        if (!name)
            return std::unexpected(std::format("{}.{}", at, name.error()));
        if (*name)
            line.name = std::move(**name);

        auto color = readOptional<std::string>(l, "color");
        if (!color)
            return std::unexpected(std::format("{}.{}", at, color.error()));
        if (*color)
        {
            auto c = fromString(**color);
            if (!c)
                return std::unexpected(std::format("{}.color: expected '#rrggbb' or '#aarrggbb'", at));
            line.color = *c;
        }

        auto colorNeg = readOptional<std::string>(l, "colorNeg");
        if (!colorNeg)
            return std::unexpected(std::format("{}.{}", at, colorNeg.error()));
        if (*colorNeg)
        {
            auto c = fromString(**colorNeg);
            if (!c)
                return std::unexpected(std::format("{}.colorNeg: expected '#rrggbb' or '#aarrggbb'", at));
            line.colorNeg = *c;
        }

        auto width = readOptional<double>(l, "width");
        if (!width)
            return std::unexpected(std::format("{}.{}", at, width.error()));
        if (*width)
        {
            if (**width < 0.5 || **width > 6.0)
                return std::unexpected(std::format("{}.width: must be in [0.5, 6]", at));
            line.width = **width;
        }

        auto style = readOptional<std::string>(l, "style");
        if (!style)
            return std::unexpected(std::format("{}.{}", at, style.error()));
        if (*style)
        {
            line.style = stringToLineStyle(**style);
            if (line.style == LineStyle::None)
                return std::unexpected(std::format(
                    "{}.style: unknown value '{}' (line, histogram, area, step, dots)", at, **style));
        }

        d.lines.push_back(std::move(line));
    }

    return d;
}

std::expected<Core::Trading::IndicatorMetadata, std::string> Core::Trading::Helpers::parseMetadata(const sol::table &meta)
{
    using namespace Lua;

    IndicatorMetadata m;

    // Версия первой: при несовпадении остальные поля могут иметь другой формат
    auto version = readOptional<int>(meta, "version");
    if (!version)
        return std::unexpected(std::format("indicator meta: {}", version.error()));
    if (*version)
        m.apiVersion = **version;
    if (m.apiVersion != API_VERSION_LUA_SCRIPTS)
        return std::unexpected(std::format("indicator meta: unsupported version {} (expected {})",
                                           m.apiVersion, API_VERSION_LUA_SCRIPTS));

    auto name = readRequired<std::string>(meta, "name");
    if (!name)
        return std::unexpected(std::format("indicator meta: {}", name.error()));
    if (name->empty())
        return std::unexpected("indicator meta: name: must not be empty");
    m.name = std::move(*name);

    auto tf = readRequired<std::string>(meta, "tf");
    if (!tf)
        return std::unexpected(std::format("indicator meta: {}", tf.error()));
    if (tf->empty())
        return std::unexpected("indicator meta: tf: must not be empty");
    m.tf = std::move(*tf);

    auto instrument = readRequired<std::string>(meta, "instrument");
    if (!instrument)
        return std::unexpected(std::format("indicator meta: {}", instrument.error()));
    if (instrument->empty())
        return std::unexpected("indicator meta: instrument: must not be empty");
    m.instrument = std::move(*instrument);

    auto target = readRequired<std::string>(meta, "target");
    if (!target)
        return std::unexpected(std::format("indicator meta: {}", target.error()));
    m.target = stringToIndicatorTarget(*target);
    if (m.target == IndicatorTarget::None)
        return std::unexpected(std::format(
            "indicator meta: target: unknown value '{}' (price, volume, panel)", *target));

    auto period = readRequired<int>(meta, "period");
    if (!period)
        return std::unexpected(std::format("indicator meta: {}", period.error()));
    if (*period < 1 || *period > 10000)
        return std::unexpected("indicator meta: period: must be in [1, 10000]");
    m.period = *period;

    auto outputs = readRequired<int>(meta, "outputs");
    if (!outputs)
        return std::unexpected(std::format("indicator meta: {}", outputs.error()));
    if (*outputs < 1 || *outputs > 16)
        return std::unexpected("indicator meta: outputs: must be in [1, 16]");
    m.outputs = *outputs;

    auto description = readOptional<std::string>(meta, "description");
    if (!description)
        return std::unexpected(std::format("indicator meta: {}", description.error()));
    if (*description)
        m.description = std::move(**description);

    auto author = readOptional<std::string>(meta, "author");
    if (!author)
        return std::unexpected(std::format("indicator meta: {}", author.error()));
    if (*author)
        m.author = std::move(**author);

    return m;
}
