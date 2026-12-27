#include "IndicatorComponentManager.hpp"
#include "LuaIndicator.hpp"
#include "Tools/Logging.hpp"
#include "Trading/Lua/Sandbox.hpp"
#include "Trading/ModuleHash.hpp"

std::string Core::Trading::IndicatorComponentManager::makeId(const std::string &path, const IndicatorParams &params)
{
    ModuleHash hasher;

    hasher.filePrefix(QString::fromStdString(path));

    for (const auto& [name, value] : params)
        std::visit([&](const auto& v) { hasher.field(QByteArray::fromStdString(std::format("{}={}", name, v))); }, value);

    return hasher.hash().toStdString();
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
    auto it = m_indicators.find(id);
    return it != m_indicators.end();
}

std::vector<std::string> Core::Trading::IndicatorComponentManager::removeComponent(const std::string &id)
{
    std::vector<std::string> removed;
    if (!m_indicators.contains(id))
        return removed;

    IndicatorComponent* comp = m_indicators.at(id).get();

    comp->children().clear();

    std::vector<std::string> children;
    for (const auto& [child, source] : m_sources)
    {
        if (source == id)
            children.push_back(child);
    }

    for (const auto& child : children)
        for (auto& r : removeComponent(child))
            removed.push_back(std::move(r));

    removed.push_back(id);
    std::erase(m_order, removed.back());
    m_sources.erase(removed.back());
    m_indicators.erase(removed.back());
    return removed;
}

std::expected<Core::Trading::IndicatorComponent*, std::string>
Core::Trading::IndicatorComponentManager::createInPool(const IndicatorModuleInfo *info, const IndicatorParams &params)
{
    if (!info)
        return std::unexpected("The module was not loaded");

    if (m_frames.empty())
        return std::unexpected("indicator() is allowed only inside M.new");

    const auto id = makeId(info->path, params);
    if (auto it = m_indicators.find(id); it != m_indicators.end())
        return it->second.get();

    auto instance = createInstance(info, params);
    if (!instance)
        return std::unexpected(instance.error());

    auto comp = createIndicatorComponent(id, info, params);
    if (!comp)
        return std::unexpected(comp.error());

    auto* ptr = comp->get();
    m_frames.top().add(id, std::move(*comp));

    return ptr;
}

std::expected<void, std::string> Core::Trading::IndicatorComponentManager::attachSource(const std::string &id, const std::string &sourceId)
{
    if (!m_indicators.contains(id) || !m_indicators.contains(id))
        return std::unexpected("Indicator not found");

    if (std::ranges::find(m_order, sourceId) >= std::ranges::find(m_order, id))
        return std::unexpected("Source must be created before the dependent indicator");

    auto& dep = *m_indicators.at(id);
    auto& src = *m_indicators.at(sourceId);
    const auto tf = src.indicator()->tf();
    const auto instrument = src.indicator()->instrument();

    if (dep.indicator()->tf() != tf ||
        dep.indicator()->instrument() != instrument)
        return std::unexpected("Different tf or instrument");

    if (!dep.indicator()->attachSource(&src.series()))
        return std::unexpected("Script does not support a source");

    m_sources[id] = sourceId;
    const auto history = src.bars().all();
    for (const auto& key : m_order)
    {
        auto& comp = *m_indicators.at(id);
        if (comp.indicator()->tf() == tf && comp.indicator()->instrument() == instrument)
            comp.reset();
    }

    onBars(history);
    return {};
}

void Core::Trading::IndicatorComponentManager::onBar(const Bar &bar)
{
    for (auto& id : m_order)
    {
        auto& comp = *m_indicators.at(id);
        if (comp.isValid())
        {
            comp.onBar(bar);
        }
    }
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
    if (auto it = m_indicators.find(id); it != m_indicators.end())
        return it->second.get();

    auto comp = createIndicatorComponent(id, info, params);
    if (!comp)
        return std::unexpected(comp.error());

    auto* ptr = comp->get();
    m_indicators[id] = std::move(*comp);
    m_order.push_back(id);

    return ptr;
}
