#ifndef LUAINDICATORSERIES_HPP
#define LUAINDICATORSERIES_HPP
#include "Trading/Common/IIndicatorSeries.hpp"
#include <vector>

namespace Core::Trading
{

class LuaIndicatorSeries : public IIndicatorSeries
{
public:

    explicit LuaIndicatorSeries(int outputs = 1);

    void append(const IIndicator* indicator) override;
    void updateLast(const IIndicator* indicator) override;
    void clear() override;

    int     outputs() const override;
    int     size(int output = 0) const override;
    double  get(int output = 0, int shift = 0) const override;
    bool    valid(int output = 0, int shift = 0) const override;

    const std::vector<double>& line(int output = 0) const override;

private:

    bool hasOutput(int output) const;

    std::vector<std::vector<double>> m_data;

};

}

#endif // INDICATORSERIES_HPP
