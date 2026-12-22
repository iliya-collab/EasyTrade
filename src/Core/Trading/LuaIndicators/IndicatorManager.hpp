#ifndef INDICATORMANAGER_HPP
#define INDICATORMANAGER_HPP
#include <expected>
#include "LuaIndicatorTypes.hpp"
#include "Trading/Common/IndicatorComponent.hpp"

namespace Core::Trading
{

class IndicatorManager
{
private:

    std::unordered_map<std::string, std::unique_ptr<IndicatorComponent>> m_indicators;
    std::unordered_map<std::string, std::unique_ptr<ModuleInfo>> m_loadedModules;
    sol::state m_lua;

    std::expected<IndicatorDisplay, std::string> parseDisplay(const sol::table &display);
    std::expected<IndicatorMetadata, std::string> parseMetadata(const sol::table &meta);

    std::expected<void, std::string> loadModule(const std::string& path);
    std::expected<IndicatorMetadata, std::string> loadMetadata(ModuleInfo* info);
    std::expected<IndicatorDisplay, std::string> loadDisplay(ModuleInfo* info);
    std::expected<void, std::string> createInstance(ModuleInfo* info);

    std::expected<ModuleInfo*, std::string> ensureLoaded(const std::string& path);
    std::expected<ModuleInfo*, std::string> ensureModuleInfo(const std::string& path);
    std::expected<IndicatorComponent*, std::string> ensureIndicatorComponent(ModuleInfo* info);

    explicit IndicatorManager();

public:

    IndicatorManager(const IndicatorManager&) = delete;
    IndicatorManager& operator=(const IndicatorManager&) = delete;

    static IndicatorManager& instance();

    std::expected<IndicatorComponent*, std::string> create(const std::string& path);
    void remove(const std::string& path);

    std::expected<IndicatorMetadata, std::string> meta(const std::string& path);
    std::expected<IndicatorDisplay, std::string> display(const std::string& path);

    void onBar(const Bar& bar);
    void onBars(const std::vector<Bar>& bars);

};

}

#endif // INDICATORMANAGER_HPP
