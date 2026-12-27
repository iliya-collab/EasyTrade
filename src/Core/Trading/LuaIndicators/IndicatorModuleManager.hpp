#ifndef INDICATORMODULEMANAGER_HPP
#define INDICATORMODULEMANAGER_HPP

#include <expected>
#include "IndicatorModuleInfo.hpp"

namespace Core::Trading
{

class IndicatorModuleManager
{
private:

    std::unordered_map<std::string, std::unique_ptr<IndicatorModuleInfo>> m_loadedModules;
    sol::state& m_lua;

    std::expected<IndicatorDisplay, std::string> parseDisplay(const sol::table &display);
    std::expected<IndicatorMetadata, std::string> parseMetadata(const sol::table &meta);

    std::expected<IndicatorMetadata, std::string> loadMetadata(IndicatorModuleInfo* info);
    std::expected<IndicatorDisplay, std::string> loadDisplay(IndicatorModuleInfo* info);
    std::expected<IndicatorModuleInfo*, std::string> loadModule(const std::string& path);

    explicit IndicatorModuleManager();

public:

    IndicatorModuleManager(const IndicatorModuleManager&) = delete;
    IndicatorModuleManager& operator=(const IndicatorModuleManager&) = delete;

    static IndicatorModuleManager& instance();

    std::expected<IndicatorModuleInfo*, std::string> ensureLoaded(const std::string& path);
    bool wasLoaded(const std::string& path) const;
    bool releaseModule(const std::string& path);

    std::expected<IndicatorMetadata, std::string> meta(const std::string& path);
    std::expected<IndicatorDisplay, std::string> display(const std::string& path);
    IndicatorModuleInfo* get(const std::string& path) const;

};

}

#endif // INDICATORMODULEMANAGER_HPP
