#ifndef INDICATORMODULEINFO_HPP
#define INDICATORMODULEINFO_HPP

#include <sol/sol.hpp>
#include "Trading/Common/IndicatorMetadata.hpp"
#include "Trading/Common/IndicatorDisplay.hpp"

namespace Core::Trading
{

struct IndicatorModuleInfo
{
    std::string path;
    sol::table script;

    IndicatorMetadata meta;
    IndicatorDisplay display;
};

}

#endif // INDICATORMODULEINFO_HPP
