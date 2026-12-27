#ifndef INDICATORSERIES_H
#define INDICATORSERIES_H
#include "IIndicator.hpp"
#include <vector>

namespace Core::Trading
{

class IndicatorSeries
{
public:

    explicit IndicatorSeries(int outputs = 1);

    void append(const IIndicator* indicator);
    void updateLast(const IIndicator* indicator);
    void clear();

    int     outputs() const;
    int     size(int output = 0) const;
    double  get(int output = 0, int shift = 0) const;
    bool    valid(int output = 0, int shift = 0) const;

    const std::vector<double>& line(int output = 0) const;

private:

    bool hasOutput(int output) const;

    std::vector<std::vector<double>> m_data;

};

}

#endif // INDICATORSERIES_HPP
