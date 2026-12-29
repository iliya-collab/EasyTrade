#ifndef INDICATORMETADATA_HPP
#define INDICATORMETADATA_HPP

#include <string>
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

inline std::string indicatorTargetToString(IndicatorTarget trg)
{
    switch (trg)
    {
    case IndicatorTarget::Price:
        return "price";
    case IndicatorTarget::Volume:
        return "volume";
    case IndicatorTarget::Panel:
        return "panel";
    default:
        return "";
    }
}

struct IndicatorMetadata
{
    std::string type;
    std::string author;
    std::string name;
    std::string tf;
    std::string instrument;
    std::string description;
    IndicatorTarget target = IndicatorTarget::None;
    int apiVersion = API_VERSION_LUA_SCRIPTS;
    int period;
    int outputs;

    bool operator==(const IndicatorMetadata&) const = default;
};

}

#endif // INDICATORMETADATA_HPP
