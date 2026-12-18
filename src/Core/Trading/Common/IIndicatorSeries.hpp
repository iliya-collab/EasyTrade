#ifndef IINDICATORSERIES_HPP
#define IINDICATORSERIES_HPP
#include "IIndicator.hpp"

namespace Core::Trading
{

class IIndicatorSeries
{
public:

    virtual ~IIndicatorSeries() = default;

    // Запись
    virtual void append(const IIndicator* indicator) = 0;
    virtual void updateLast(const IIndicator* indicator) = 0;
    virtual void clear() = 0;

    // Чтение
    virtual int     outputs() const = 0;
    virtual int     size(int output = 0) const = 0;                 // число баров на линии
    virtual double  get(int output = 0, int shift = 0) const = 0;   // shift 0 = текущий бар
    virtual bool    valid(int output = 0, int shift = 0) const = 0; // не NaN и в границах

    virtual const std::vector<double>& line(int output = 0) const = 0;

};

}

#endif // IINDICATORSERIES_HPP
