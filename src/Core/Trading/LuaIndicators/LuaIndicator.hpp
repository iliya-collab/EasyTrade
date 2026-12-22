#ifndef LUAINDICATOR_HPP
#define LUAINDICATOR_HPP
#include <sol/sol.hpp>
#include "Trading/Common/IIndicator.hpp"
#include "LuaIndicatorTypes.hpp"

namespace Core::Trading
{

class LuaIndicator final : public IIndicator
{

public:
    explicit LuaIndicator(sol::table instance, IndicatorMetadata meta);

    void    update(const Bar& bar) override;
    void    peek(const Bar& bar) override;
    bool    ready() const override;
    int     outputs() const override;
    double  value(int output = 0) const override;
    void    reset() override;
    int     period() const override;
    std::string tf() const override;
    std::string instId() const override;

private:

    mutable sol::table m_self;
    IndicatorMetadata m_meta;
    bool m_hasPeek = false;
    bool m_noPreview = false;

};

}

#endif // LUAINDICATOR_HPP
