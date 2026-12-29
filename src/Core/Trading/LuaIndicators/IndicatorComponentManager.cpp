#include "IndicatorComponentManager.hpp"
#include "LuaIndicator.hpp"
#include "Tools/Logging.hpp"
#include "Trading/Lua/Sandbox.hpp"
#include "Trading/ModuleHash.hpp"
#include <unordered_set>

std::string Core::Trading::IndicatorComponentManager::makeId(const std::string &path, const IndicatorParams &params)
{
    ModuleHash hasher;

    hasher.filePrefix(QString::fromStdString(path));

    for (const auto& [name, value] : params)
        std::visit([&](const auto& v) { hasher.field(QByteArray::fromStdString(std::format("{}={}", name, v))); }, value);

    return hasher.hash().toStdString();
}

void Core::Trading::IndicatorComponentManager::recalculate(const std::string &id)
{
    const auto root = m_forest.rootOf(id);

    std::vector<Bar> history;
    m_forest.visit(root, [&](IndicatorComponent& c)
    {
        if (c.bars().all().size() > history.size())
            history = c.bars().all();
    });

    m_forest.visit(root, [](IndicatorComponent& c) { c.reset(); });

    for (const auto& bar : history)
        m_forest.visit(root, [&](IndicatorComponent& c) { c.onBar(bar); });
}

std::expected<sol::table, std::string>
Core::Trading::IndicatorComponentManager::createInstance(const IndicatorModuleInfo* info, const IndicatorParams& overrides)
{
    if (!info)
        return std::unexpected("The module was not loaded");

    sol::optional<sol::protected_function> newFnOpt = info->script["new"];
    if (!newFnOpt)
        return std::unexpected(std::format("'{}': missing or invalid 'new' function", info->path));

    sol::table params = m_lua.create_table();
    params["period"]  = info->meta.period;
    params["tf"]      = info->meta.tf;
    params["instrument"] = info->meta.instrument;

    for (const auto& [name, value] : overrides)
        std::visit([&](const auto& v) { params[name] = v; }, value);

    auto instRes = Lua::Sandbox::call(*newFnOpt, params);
    if (!instRes.valid())
    {
        sol::error err = instRes;
        return std::unexpected(std::format("'{}': {}", info->path, err.what()));
    }

    if (instRes.get_type() != sol::type::table)
        return std::unexpected(std::format("'{}': 'new' must return an instance table", info->path));

    return instRes;
}

std::expected<std::unique_ptr<Core::Trading::IndicatorComponent>, std::string>
Core::Trading::IndicatorComponentManager::createIndicatorComponent(const std::string& id, const IndicatorModuleInfo* info, const IndicatorParams& overrides)
{
    if (m_frames.size() >= 8)
        return std::unexpected("Too deep nesting of indicators");

    m_frames.push(IndicatorComponentPool());
    const auto guard = qScopeGuard([this] { m_frames.pop(); });

    auto instance = createInstance(info, overrides);
    if (!instance)
        return std::unexpected(instance.error());

    auto comp = std::make_unique<IndicatorComponent>(
        IndicatorComponent::create<LuaIndicator>(id, *instance, info->meta));

    comp->indicator()->attach(&comp->series(), &comp->bars());
    comp->children() = std::move(m_frames.top());

    return comp;
}

Core::Trading::IndicatorComponentManager::IndicatorComponentManager()
    : m_lua(Lua::Sandbox::luaState(Lua::Sandbox::IndicatorState)) {}

bool Core::Trading::IndicatorComponentManager::wasCreated(const std::string &path, const IndicatorParams &params) const
{
    const auto id = makeId(path, params);
    return m_forest.contains(id);
}

std::vector<std::string> Core::Trading::IndicatorComponentManager::removeComponent(const std::string &id)
{
    return m_forest.removeDependents(id);
}

std::expected<Core::Trading::IndicatorComponent*, std::string>
Core::Trading::IndicatorComponentManager::createInPool(const IndicatorModuleInfo *info, const IndicatorParams &params)
{
    if (!info)
        return std::unexpected("The module was not loaded");

    if (m_frames.empty())
        return std::unexpected("indicator() is allowed only inside M.new");

    const auto id = makeId(info->path, params);
    if (auto* existing = m_frames.top().get(id))
        return existing;

    auto comp = createIndicatorComponent(id, info, params);
    if (!comp)
        return std::unexpected(comp.error());

    auto* ptr = comp->get();
    m_frames.top().add(id, std::move(*comp));

    return ptr;
}

std::expected<void, std::string> Core::Trading::IndicatorComponentManager::link(const std::string &id, const std::string &sourceId)
{
    if (!m_forest.contains(id) || !m_forest.contains(sourceId))
        return std::unexpected("Indicator not found");

    auto& cur = *m_forest.get(id);
    auto& src = *m_forest.get(sourceId);
    const auto tf = src.indicator()->tf();
    const auto instrument = src.indicator()->instrument();

    if (cur.indicator()->tf() != tf ||
        cur.indicator()->instrument() != instrument)
        return std::unexpected("Different tf or instrument");

    if (!m_forest.canLink(id, sourceId))
        return std::unexpected("Indicators can not be linked");

    if (!cur.indicator()->attachSource(&src.series()))
        return std::unexpected("Script does not support a source");

    m_forest.link(id, sourceId);
    recalculate(sourceId);
    return {};
}

std::expected<void, std::string> Core::Trading::IndicatorComponentManager::unlink(const std::string &id)
{
    if (!m_forest.contains(id))
        return std::unexpected("Indicator not found");

    if (!m_forest.source(id))
        return std::unexpected("Indicator has no source");

    if (!m_forest.get(id)->indicator()->attachSource(nullptr))
        return std::unexpected("Failed to detach source");

    m_forest.unlink(id);
    recalculate(id);
    return {};
}

void Core::Trading::IndicatorComponentManager::onBar(const Bar &bar)
{
    m_forest.visitAll([&](IndicatorComponent& c) { c.onBar(bar); });
}

void Core::Trading::IndicatorComponentManager::onBars(const std::vector<Bar> &bars)
{
    for (const auto& bar : bars)
        onBar(bar);
}

Core::Trading::IndicatorComponentManager &Core::Trading::IndicatorComponentManager::instance()
{
    static IndicatorComponentManager inst;
    return inst;
}

std::expected<Core::Trading::IndicatorComponent*, std::string>
Core::Trading::IndicatorComponentManager::create(const IndicatorModuleInfo* info, const IndicatorParams& params)
{
    if (!info)
        return std::unexpected("The module was not loaded");

    const auto id = makeId(info->path, params);
    if (auto* existing = m_forest.get(id))
        return existing;

    auto comp = createIndicatorComponent(id, info, params);
    if (!comp)
        return std::unexpected(comp.error());

    auto* ptr = comp->get();
    m_forest.add(id, std::move(*comp));

    return ptr;
}
