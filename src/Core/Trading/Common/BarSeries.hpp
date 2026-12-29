#ifndef BARSERIES_HPP
#define BARSERIES_HPP

#include <limits>
#include <vector>
#include "StdTypesAdapters.hpp"

namespace Core::Trading
{

class BarSeries
{
public:

    explicit BarSeries() = default;

    void append(const Bar& bar);

    void clear();
    int  size() const;
    double close(int shift) const;
    const std::vector<Bar>& all() const;

private:

    std::vector<Bar> m_bars;
};

}

#endif // BARSERIES_HPP
