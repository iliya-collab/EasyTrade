#ifndef LUAINDICATOR_HPP
#define LUAINDICATOR_HPP
#include <sol/sol.hpp>
#include "Trading/Common/IIndicator.hpp"
#include "Trading/Common/IndicatorMetadata.hpp"

namespace Core::Trading
{

class LuaIndicator final : public IIndicator
{

public:
    explicit LuaIndicator(const sol::table& instance, const IndicatorMetadata& meta);

    // ОБЯЗАНЫ быть определены в скрипте и вызываются ТОЛЬКО из него
    void    update(const Bar& bar) override;
    bool    ready() const override;
    double  value(int output = 0) const override;
    void    reset() override;

    // вызывается, если есть в скрипте
    void peek(const Bar& bar) override;
    bool attachSource(const IndicatorSeries* source) override;
    bool attach(const IndicatorSeries* series, const BarSeries* bars) override;

    // данные ТОЛЬКО из meta
    int     outputs() const override;

    // данные ЛИБО из одноименной функции в скрипте, ЛИБО из meta
    int         period() const override;
    std::string tf() const override;
    std::string instrument() const override;

private:

    mutable sol::table m_self;
    IndicatorMetadata m_meta;
    int m_period = 0;
    std::string m_tf;
    std::string m_instrument;
    bool m_hasPeek = false;
    bool m_noPreview = false;

};

}

#endif // LUAINDICATOR_HPP
