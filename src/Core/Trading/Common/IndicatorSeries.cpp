#include <algorithm>
#include <cmath>
#include "Trading/Common/MathTrading.hpp"
#include "IndicatorSeries.hpp"

namespace Core::Trading
{

IndicatorSeries::IndicatorSeries(int outputs)
    : m_data(static_cast<std::size_t>(std::max(outputs, 0)))
{}

bool IndicatorSeries::hasOutput(int output) const
{
    return output >= 0 && output < static_cast<int>(m_data.size());
}

void IndicatorSeries::append(const IIndicator* indicator)
{
    const int count = indicator->outputs();
    if (static_cast<int>(m_data.size()) < count)
        m_data.resize(count);

    const bool ready = indicator->ready();
    for (int i = 0; i < count; ++i)
        m_data[i].push_back(ready ? indicator->value(i) : Math::kNaN);
}

void IndicatorSeries::updateLast(const IIndicator* indicator)
{
    const int count = std::min(indicator->outputs(), static_cast<int>(m_data.size()));

    const bool ready = indicator->ready();
    for (int i = 0; i < count; ++i)
    {
        if (m_data[i].empty())
            continue;
        m_data[i].back() = ready ? indicator->value(i) : Math::kNaN;
    }
}

void IndicatorSeries::clear()
{
    for (auto& line : m_data)
        line.clear();
}

int IndicatorSeries::outputs() const
{
    return static_cast<int>(m_data.size());
}

int IndicatorSeries::size(int output) const
{
    return hasOutput(output) ? static_cast<int>(m_data[output].size()) : 0;
}

double IndicatorSeries::get(int output, int shift) const
{
    if (!hasOutput(output))
        return Math::kNaN;

    const auto& line = m_data[output];
    if (shift < 0 || shift >= static_cast<int>(line.size()))
        return Math::kNaN;

    return line[line.size() - 1 - shift];
}

bool IndicatorSeries::valid(int output, int shift) const
{
    return !std::isnan(get(output, shift));
}

const std::vector<double>& IndicatorSeries::line(int output) const
{
    static const std::vector<double> empty;
    return hasOutput(output) ? m_data[output] : empty;

}

}