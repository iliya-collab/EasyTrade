#include "LuaIndicator.hpp"
#include "Core/Tools/Logging.hpp"
#include "Trading/Lua/Sandbox.hpp"
#include "Trading/Common/MathTrading.hpp"
#include "Trading/Common/IndicatorSeries.hpp"
#include "Trading/Common/BarSeries.hpp"

namespace {

using namespace Core::Trading;

template <typename T>
T readFromScript(sol::table &self, const char *name, const T &fallback)
{
    sol::object field = self[name];
    if (!field.is<sol::function>())
        return fallback;

    sol::protected_function f = field;
    auto r = Lua::Sandbox::call(f, self);
    if (!r.valid())
    {
        sol::error err = r;
        tradingWarn() << err.what();
        return fallback;
    }
    return r.template get<sol::optional<T>>().value_or(fallback);
}

}

Core::Trading::LuaIndicator::LuaIndicator(const sol::table& instance, const IndicatorMetadata& meta)
    : m_self(instance), m_meta(meta)
{
    m_hasPeek = m_self["peek"].is<sol::function>();
    m_period = readFromScript<int>(m_self, "period", m_meta.period);
    m_tf = readFromScript<std::string>(m_self, "tf", m_meta.tf);
    m_instrument = readFromScript<std::string>(m_self, "instrument", m_meta.instrument);
}

void Core::Trading::LuaIndicator::update(const Bar &bar)
{
    // tradingWarn() << Q_FUNC_INFO;
    m_noPreview = false;

    sol::protected_function f = m_self["update"];
    auto r = Lua::Sandbox::call(f, m_self, bar);
    if (!r.valid())
    {
        sol::error err = r;
        tradingWarn() << err.what();
    }
}

void Core::Trading::LuaIndicator::peek(const Bar &bar)
{
    // tradingWarn() << Q_FUNC_INFO;
    if (!m_hasPeek)
    {
        m_noPreview = true;
        return;
    }
    m_noPreview = false;

    sol::protected_function f = m_self["peek"];
    auto r = Lua::Sandbox::call(f, m_self, bar);
    if (!r.valid())
    {
        sol::error err = r;
        tradingWarn() << err.what();
        m_noPreview = true;
    }
}

bool LuaIndicator::attach(const IndicatorSeries *series, const BarSeries *bars)
{
    sol::object fn = m_self["attach"];
    if (!fn.is<sol::function>())
        return false;

    auto r = Lua::Sandbox::call(fn.as<sol::protected_function>(), m_self,
                                const_cast<IndicatorSeries*>(series), const_cast<BarSeries*>(bars));
    return r.valid();
}


bool LuaIndicator::attachSource(const IndicatorSeries *source)
{
    sol::object fn = m_self["attachSource"];
    if (!fn.is<sol::function>())
        return false;

    auto r = Lua::Sandbox::call(fn.as<sol::protected_function>(), m_self, const_cast<IndicatorSeries*>(source));
    return r.valid();
}

bool Core::Trading::LuaIndicator::ready() const
{
    if (m_noPreview)
        return false;

    sol::protected_function f = m_self["ready"];
    auto r = Lua::Sandbox::call(f, m_self);
    if (!r.valid())
    {
        sol::error err = r;
        tradingWarn() << err.what();
        return false;
    }

    return r.get<bool>();
}

int Core::Trading::LuaIndicator::outputs() const
{
    return m_meta.outputs;
}

double Core::Trading::LuaIndicator::value(int output) const
{
    sol::protected_function f = m_self["value"];
    auto r = Lua::Sandbox::call(f, m_self, output);
    if (!r.valid())
    {
        sol::error err = r;
        tradingWarn() << err.what();
        return 0.0;
    }
    return r.get<sol::optional<double>>().value_or(Math::kNaN);;
}

void Core::Trading::LuaIndicator::reset()
{
    m_noPreview = false;

    sol::protected_function f = m_self["reset"];
    auto r = Lua::Sandbox::call(f, m_self);
    if (!r.valid())
    {
        sol::error err = r;
        tradingWarn() << err.what();
    }
}

int Core::Trading::LuaIndicator::period() const
{
    return m_period;
}

std::string Core::Trading::LuaIndicator::tf() const
{
    return m_tf;
}

std::string Core::Trading::LuaIndicator::instrument() const
{
    return m_instrument;
}