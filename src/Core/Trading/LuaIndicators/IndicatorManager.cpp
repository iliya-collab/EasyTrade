#include "IndicatorManager.hpp"
#include "LuaIndicator.hpp"
#include "LuaIndicatorSeries.hpp"
#include "Tools/Logging.hpp"
#include "Trading/Sandbox/LuaSandbox.hpp"
#include "Trading/Common/MathTrading.hpp"

namespace {

using namespace Core::Trading;

std::optional<Range> parseScale(const sol::table &display)
{
    sol::optional<sol::table> scaleOpt = display["scale"];
    if (!scaleOpt)
        return std::nullopt;

    Range range;
    range.from = scaleOpt->get_or("min", range.from);
    range.to   = scaleOpt->get_or("max", range.to);

    return range;
}

}

std::expected<Core::Trading::IndicatorDisplay, std::string>
Core::Trading::IndicatorManager::parseDisplay(const sol::table &display)
{
    IndicatorDisplay displayTable;

    displayTable.height     = display.get_or("height", displayTable.height);
    displayTable.precision  = display.get_or("precision", displayTable.precision);
    displayTable.symmetric  = display.get_or<bool>("symmetric", displayTable.symmetric);
    displayTable.baseline   = display.get_or("baseline", displayTable.baseline);
    displayTable.scale      = parseScale(display);

    if (displayTable.height <= 0)
        return std::unexpected("indicator display: 'height' must be > 0");
    if (displayTable.precision <= 0)
        return std::unexpected("indicator display: 'precision' must be > 0");

    return displayTable;
}

std::expected<Core::Trading::IndicatorMetadata, std::string>
Core::Trading::IndicatorManager::parseMetadata(const sol::table &meta)
{
    IndicatorMetadata metaTable;

    metaTable.apiVersion = meta.get_or("version", metaTable.apiVersion);
    metaTable.name       = meta.get_or<std::string>("name", "");
    metaTable.tf         = meta.get_or<std::string>("tf", "");
    metaTable.instrument = meta.get_or<std::string>("instrument", "");
    metaTable.target     = stringToIndicatorTarget(meta.get_or<std::string>("target", ""));
    metaTable.period     = meta.get_or("period", 0);
    metaTable.outputs    = meta.get_or("outputs", 0);
    metaTable.description = meta.get_or<std::string>("description", "");

    if (metaTable.apiVersion != API_VERSION_LUA_SCRIPTS)
        return std::unexpected("indicator meta: unsupported version");
    if (metaTable.name.empty())
        return std::unexpected("indicator meta: 'name' is required");
    if (metaTable.tf.empty())
        return std::unexpected("indicator meta: 'tf' is required");
    if (metaTable.instrument.empty())
        return std::unexpected("indicator meta: 'instrument' is required");
    if (metaTable.target == IndicatorTarget::None)
        return std::unexpected("indicator meta: 'target' is required");
    if (metaTable.period < 1)
        return std::unexpected("indicator meta: 'period' must be >= 1");
    if (metaTable.outputs < 1)
        return std::unexpected("indicator meta: 'outputs' must be >= 1");

    return metaTable;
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
    sol::optional<sol::table> metaOpt = info->script["meta"];
    if (!metaOpt)
        return std::unexpected(std::format("'{}': missing or invalid 'meta' table", info->path));

    auto res = parseMetadata(*metaOpt);
    if (!res)
        return std::unexpected(std::format("'{}': {}", info->path, res.error()));

    return *res;
}

std::expected<Core::Trading::IndicatorDisplay, std::string>
Core::Trading::IndicatorManager::loadDisplay(ModuleInfo *info)
{
    sol::optional<sol::table> displayOpt = info->script["display"];
    if (!displayOpt)
        return std::unexpected(std::format("'{}': missing or invalid 'display' table", info->path));

    auto res = parseDisplay(*displayOpt);
    if (!res)
        return std::unexpected(std::format("'{}': {}", info->path, res.error()));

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
    LuaSandbox::openSandbox(m_lua);
    LuaSandbox::registerTypeBar(m_lua);
    LuaSandbox::registerTypeIndicatorSeries(m_lua);
};

void Core::Trading::IndicatorManager::remove(const std::string &path)
{
    m_indicators.erase(path);
    m_loadedModules.erase(path);
}

void Core::Trading::IndicatorManager::onBar(const Bar &bar)
{
    for (auto& [path, comp] : m_indicators)
    {
        if (comp->isValid())
        {
            if (comp->indicator()->tf() == bar.tf)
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
Core::Trading::IndicatorManager::describe(const std::string &path)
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
