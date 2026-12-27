#ifndef HELPERS_HPP
#define HELPERS_HPP

#include "Trading/Common/IndicatorMetadata.hpp"
#include "Trading/Common/IndicatorDisplay.hpp"
#include <sol/sol.hpp>
#include <expected>

namespace Core::Trading::Helpers
{

std::expected<IndicatorDisplay, std::string> parseDisplay(const sol::table &display);
std::expected<IndicatorMetadata, std::string> parseMetadata(const sol::table &meta);

}

#endif // HELPERS_HPP
