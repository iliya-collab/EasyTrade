#ifndef IINDICATOR_HPP
#define IINDICATOR_HPP
#include "Trading/Common/Types.hpp"

namespace Core::Trading
{

class IndicatorSeries;
class BarSeries;

class IIndicator
{
public:
    virtual ~IIndicator() = default;

    virtual void    update(const Bar& bar) = 0;
    virtual void    peek(const Bar&) { }
    virtual bool    ready() const = 0;
    virtual int     outputs() const { return 1; }
    virtual int     period() const = 0;
    virtual std::string tf() const = 0;
    virtual std::string instrument() const = 0;
    virtual double  value(int output = 0) const = 0;
    virtual void    reset() = 0;
    virtual bool attachSource(const IndicatorSeries*) { return false; }
    virtual bool attach(const IndicatorSeries*, const BarSeries*) { return false; }
};

}

#endif // IINDICATOR_HPP
