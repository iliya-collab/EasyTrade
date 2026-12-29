#ifndef MATHTRADING_HPP
#define MATHTRADING_HPP
#include <cmath>
#include <expected>
#include <string>
#include "StdTypesAdapters.hpp"

namespace Core::Trading::Math
{

constexpr double kEps = 1e-12;

constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

inline double roundDownToStep(double v, double step)
{
    if (step <= 0)
        return v;
    return std::floor(v / step + kEps) * step;
}

inline double roundToTick(double price, double tick)
{
    if (tick <= 0)
        return price;
    return std::round(price / tick) * tick;
}

}

#endif // MATHTRADING_HPP
