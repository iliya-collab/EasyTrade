#include "IndicatorModuleManager.hpp"
#include "Helpers.hpp"
#include "Trading/Lua/Parser.hpp"
#include "Trading/Lua/Sandbox.hpp"

std::expected<Core::Trading::IndicatorDisplay, std::string>
Core::Trading::IndicatorModuleManager::parseDisplay(const sol::table &display)
{
    return Helpers::parseDisplay(display);
}

std::expected<Core::Trading::IndicatorMetadata, std::string>
Core::Trading::IndicatorModuleManager::parseMetadata(const sol::table &meta)
{
    return Helpers::parseMetadata(meta);
}

std::expected<Core::Trading::IndicatorMetadata, std::string>
Core::Trading::IndicatorModuleManager::loadMetadata(IndicatorModuleInfo *info)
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
Core::Trading::IndicatorModuleManager::loadDisplay(IndicatorModuleInfo *info)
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

Core::Trading::IndicatorModuleManager::IndicatorModuleManager()
    : m_lua(Lua::Sandbox::luaState(Lua::Sandbox::IndicatorState)) {}

std::expected<Core::Trading::IndicatorModuleInfo*, std::string>
Core::Trading::IndicatorModuleManager::ensureLoaded(const std::string &path)
{
    if (m_loadedModules.contains(path))
        return m_loadedModules.at(path).get();

    auto module = loadModule(path);
    if (!module)
        return std::unexpected(module.error());

    auto [it, inserted] = m_loadedModules.insert_or_assign(path, std::unique_ptr<IndicatorModuleInfo>(*module));
    IndicatorModuleInfo* info = it->second.get();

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

Core::Trading::IndicatorModuleManager &Core::Trading::IndicatorModuleManager::instance()
{
    static IndicatorModuleManager manager;
    return manager;
}

bool Core::Trading::IndicatorModuleManager::wasLoaded(const std::string &path) const
{
    return m_loadedModules.contains(path);
}

std::expected<Core::Trading::IndicatorModuleInfo *, std::string>
Core::Trading::IndicatorModuleManager::loadModule(const std::string &path)
{
    sol::environment env = Lua::Sandbox::makeEnvironment(m_lua);
    auto scriptRes = Lua::Sandbox::runFile(m_lua, path, env);
    if (!scriptRes.valid())
    {
        sol::error err = scriptRes;
        return std::unexpected(std::format("'{}': {}", path, err.what()));
    }

    if (scriptRes.get_type() != sol::type::table)
        return std::unexpected(std::format("'{}': script must return a table", path));

    IndicatorModuleInfo* info = new IndicatorModuleInfo();
    info->path = path;
    info->script = scriptRes.get<sol::table>();
    return info;
}

bool Core::Trading::IndicatorModuleManager::releaseModule(const std::string &path)
{
    return m_loadedModules.erase(path) > 0;
}

Core::Trading::IndicatorModuleInfo *Core::Trading::IndicatorModuleManager::get(const std::string &path) const
{
    return m_loadedModules.contains(path) ? m_loadedModules.at(path).get() : nullptr;
}

std::expected<Core::Trading::IndicatorMetadata, std::string>
Core::Trading::IndicatorModuleManager::meta(const std::string &path)
{
    auto res = ensureLoaded(path);

    if (!res)
        return std::unexpected(res.error());

    return (*res)->meta;
}

std::expected<Core::Trading::IndicatorDisplay, std::string>
Core::Trading::IndicatorModuleManager::display(const std::string &path)
{
    auto res = ensureLoaded(path);

    if (!res)
        return std::unexpected(res.error());

    return (*res)->display;
}
