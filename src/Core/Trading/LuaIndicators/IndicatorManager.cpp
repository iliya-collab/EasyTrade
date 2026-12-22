#include "IndicatorManager.hpp"
#include "LuaIndicator.hpp"
#include "LuaIndicatorSeries.hpp"
#include "Tools/Logging.hpp"
#include "Trading/Lua/Sandbox.hpp"
#include "Trading/Lua/Rarser.hpp"
#include "Trading/Common/MathTrading.hpp"

std::expected<Core::Trading::IndicatorDisplay, std::string>
Core::Trading::IndicatorManager::parseDisplay(const sol::table& display)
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

std::expected<Core::Trading::IndicatorMetadata, std::string>
Core::Trading::IndicatorManager::parseMetadata(const sol::table& meta)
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

    return m;
}

std::expected<void, std::string>
Core::Trading::IndicatorManager::loadModule(const std::string &path)
{
    auto info = std::make_unique<ModuleInfo>();

    sol::protected_function_result scriptRes = m_lua.safe_script_file(path, sol::script_pass_on_error);
    if (!scriptRes.valid())
    {
        sol::error err = scriptRes;
        return std::unexpected(std::format("'{}': {}", path, err.what()));
    }

    if (scriptRes.get_type() != sol::type::table)
        return std::unexpected(std::format("'{}': script must return a table", path));

    info->path = path;
    info->script = scriptRes.get<sol::table>();

    m_loadedModules[path] = std::move(info);

    return {};
}

std::expected<Core::Trading::IndicatorMetadata, std::string>
Core::Trading::IndicatorManager::loadMetadata(ModuleInfo* info)
{
    auto tbl = Lua::readTable(info->script, "meta");
    if (!tbl)
        return std::unexpected(std::format("'{}': {}", info->path, tbl.error()));
    if (!*tbl)
        return IndicatorMetadata{};

    auto res = parseMetadata(**tbl);
    if (!res)
        return std::unexpected(std::format("'{}': meta: {}", info->path, res.error()));
    return *res;
}

std::expected<Core::Trading::IndicatorDisplay, std::string>
Core::Trading::IndicatorManager::loadDisplay(ModuleInfo* info)
{
    auto tbl = Lua::readTable(info->script, "display");
    if (!tbl)
        return std::unexpected(std::format("'{}': {}", info->path, tbl.error()));
    if (!*tbl)
        return IndicatorDisplay{};

    auto res = parseDisplay(**tbl);
    if (!res)
        return std::unexpected(std::format("'{}': display: {}", info->path, res.error()));
    return *res;
}

std::expected<void, std::string>
Core::Trading::IndicatorManager::createInstance(ModuleInfo *info)
{
    sol::optional<sol::protected_function> newFnOpt = info->script["new"];
    if (!newFnOpt)
        return std::unexpected(std::format("'{}': missing or invalid 'new' function", info->path));

    sol::table params = m_lua.create_table();
    params["period"]  = info->meta.period;
    params["tf"]      = info->meta.tf;

    sol::protected_function_result instRes = (*newFnOpt)(params);
    if (!instRes.valid())
    {
        sol::error err = instRes;
        return std::unexpected(std::format("'{}': {}", info->path, err.what()));
    }

    if (instRes.get_type() != sol::type::table)
        return std::unexpected(std::format("'{}': 'new' must return an instance table", info->path));

    info->instance = instRes;

    return {};
}

std::expected<Core::Trading::ModuleInfo*, std::string>
Core::Trading::IndicatorManager::ensureLoaded(const std::string& path)
{
    if (m_loadedModules.contains(path))
        return m_loadedModules.at(path).get();

    if (auto res = loadModule(path); !res)
        return std::unexpected(res.error());

    auto* info = m_loadedModules.at(path).get();

    auto meta = loadMetadata(info);
    if (!meta)
    {
        m_loadedModules.erase(path);
        return std::unexpected(meta.error());
    }
    info->meta = std::move(*meta);

    auto display = loadDisplay(info);
    if ( !display)
    {
        m_loadedModules.erase(path);
        return std::unexpected(display.error());
    }
    info->display = std::move(*display);

    if (info->display.scale && info->meta.target != IndicatorTarget::Panel)
    {
        auto message = std::format("'{}': display: scale is allowed only for target 'panel'", path);
        m_loadedModules.erase(path);
        return std::unexpected(std::move(message));
    }

    if (static_cast<int>(info->display.lines.size()) > info->meta.outputs)
    {
        auto message = std::format("'{}': display: lines has {} entries, but outputs = {}",
                                   path, info->display.lines.size(), info->meta.outputs);
        m_loadedModules.erase(path);
        return std::unexpected(std::move(message));
    }

    return info;
}

std::expected<Core::Trading::ModuleInfo*, std::string>
Core::Trading::IndicatorManager::ensureModuleInfo(const std::string &path)
{
    auto info = ensureLoaded(path);

    if (!info)
        return std::unexpected(info.error());

    if (!(*info)->instance.valid())
    {
        if (auto res = createInstance(*info); !res)
            return std::unexpected(res.error());
    }

    return info;
}

std::expected<Core::Trading::IndicatorComponent*, std::string>
Core::Trading::IndicatorManager::ensureIndicatorComponent(ModuleInfo *info)
{
    const auto path = info->path;
    if (m_indicators.contains(path))
        return m_indicators.at(path).get();

    auto comp = std::make_unique<IndicatorComponent>(
        IndicatorComponent::create<LuaIndicator, LuaIndicatorSeries>(std::move(info->instance), info->meta));

    auto* ptr = comp.get();
    m_indicators[path] = std::move(comp);

    return ptr;
}

Core::Trading::IndicatorManager::IndicatorManager()
{
    using namespace Lua;
    Sandbox::openSandbox(m_lua);
    Sandbox::registerTypeBar(m_lua);
    Sandbox::registerTypeIndicatorSeries(m_lua);
};

void Core::Trading::IndicatorManager::remove(const std::string &path)
{
    m_indicators.erase(path);
    m_loadedModules.erase(path);
}

std::expected<Core::Trading::IndicatorDisplay, std::string>
Core::Trading::IndicatorManager::display(const std::string &path)
{
    auto res = ensureLoaded(path);

    if (!res)
        return std::unexpected(res.error());

    return (*res)->display;
}

void Core::Trading::IndicatorManager::onBar(const Bar &bar)
{
    for (auto& [path, comp] : m_indicators)
    {
        if (comp->isValid())
        {
            if (comp->indicator()->tf() == bar.tf && comp->indicator()->instId() == bar.instId)
                comp->onBar(bar);
        }
    }
}

void Core::Trading::IndicatorManager::onBars(const std::vector<Bar> &bars)
{
    for (const auto& bar : bars)
        onBar(bar);
}

std::expected<Core::Trading::IndicatorMetadata, std::string>
Core::Trading::IndicatorManager::meta(const std::string &path)
{
    auto res = ensureLoaded(path);

    if (!res)
        return std::unexpected(res.error());

    return (*res)->meta;
}

Core::Trading::IndicatorManager &Core::Trading::IndicatorManager::instance()
{
    static IndicatorManager inst;
    return inst;
}

std::expected<Core::Trading::IndicatorComponent*, std::string>
Core::Trading::IndicatorManager::create(const std::string& path)
{
    auto info = ensureModuleInfo(path);
    if (!info)
        return std::unexpected(info.error());

    auto inst = ensureIndicatorComponent(*info);
    if (!inst)
        return std::unexpected(inst.error());

    return *inst;
}
