#include "BarSeries.hpp"

void Core::Trading::BarSeries::append(const Bar &bar) { m_bars.push_back(bar); }

void Core::Trading::BarSeries::clear()                { m_bars.clear(); }

int Core::Trading::BarSeries::size() const           { return static_cast<int>(m_bars.size()); }

double Core::Trading::BarSeries::close(int shift) const   // 0 = последний закрытый бар
{
    if (shift < 0 || shift >= size())
        return std::numeric_limits<double>::quiet_NaN();
    return m_bars[m_bars.size() - 1 - shift].close;
}

const std::vector<Core::Trading::Bar> &Core::Trading::BarSeries::all() const { return m_bars; }
