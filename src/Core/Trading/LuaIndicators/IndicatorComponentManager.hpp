#ifndef INDICATORCOMPONENTMANAGER_HPP
#define INDICATORCOMPONENTMANAGER_HPP

#include <expected>
#include <stack>
#include <sol/sol.hpp>
#include "IndicatorParams.hpp"
#include "IndicatorModuleInfo.hpp"
#include "Trading/Common/IndicatorComponent.hpp"
#include "Trading/OwningPool.hpp"

namespace Core::Trading
{

class IndicatorComponentManager
{
private:

    // Порядок обхода
    std::vector<std::string> m_order;
    // Свянные пользователем
    std::unordered_map<std::string, std::string> m_sources;
    // Созданные пользователем
    std::unordered_map<std::string, std::unique_ptr<IndicatorComponent>> m_indicators;

    sol::state& m_lua;

    std::expected<sol::table, std::string> createInstance(const IndicatorModuleInfo* info, const IndicatorParams& overrides);
    std::expected<std::unique_ptr<Core::Trading::IndicatorComponent>, std::string> createIndicatorComponent(const std::string& id, const IndicatorModuleInfo* info, const IndicatorParams& overrides);

    static std::string makeId(const std::string& path, const IndicatorParams& params);

    // По пулу на каждый компонент, который сейчас создается
    std::stack<OwningPool<IndicatorComponent>> m_frames;

    explicit IndicatorComponentManager();

public:

    using IndicatorComponentPool = OwningPool<IndicatorComponent>;

    IndicatorComponentManager(const IndicatorComponentManager&) = delete;
    IndicatorComponentManager& operator=(const IndicatorComponentManager&) = delete;

    static IndicatorComponentManager& instance();

    bool wasCreated(const std::string& path, const IndicatorParams& params = {}) const;
    std::vector<std::string> removeComponent(const std::string& id);

    // Создает IndicatorComponent и владеет IndicatorComponentManager
    std::expected<IndicatorComponent*, std::string> create(const IndicatorModuleInfo* info, const IndicatorParams& params = {});

    // Создает IndicatorComponent и владеет IndicatorComponentPool
    std::expected<IndicatorComponent*, std::string> createInPool(const IndicatorModuleInfo* info, const IndicatorParams& params = {});

    std::expected<void, std::string> attachSource(const std::string& id, const std::string& sourceId);

    void onBar(const Bar& bar);
    void onBars(const std::vector<Bar>& bars);

};

}

#endif // INDICATORCOMPONENTMANAGER_HPP
