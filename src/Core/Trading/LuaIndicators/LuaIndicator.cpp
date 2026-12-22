#include "LuaIndicator.hpp"
#include "Core/Tools/Logging.hpp"

Core::Trading::LuaIndicator::LuaIndicator(sol::table instance, IndicatorMetadata meta)
    : m_self(std::move(instance)), m_meta(std::move(meta))
{
    m_hasPeek = m_self["peek"].is<sol::function>();
}

void Core::Trading::LuaIndicator::update(const Bar &bar)
{
    // tradingWarn() << Q_FUNC_INFO;
    m_noPreview = false;

    sol::protected_function f = m_self["update"];
    auto r = f(m_self, bar);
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
    auto r = f(m_self, bar);
    if (!r.valid())
    {
        sol::error err = r;
        tradingWarn() << err.what();
        m_noPreview = true;
    }
}

bool Core::Trading::LuaIndicator::ready() const
{
    if (m_noPreview)
        return false;

    sol::protected_function f = m_self["ready"];
    auto r = f(m_self);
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
    auto r = f(m_self, output);
    if (!r.valid())
    {
        sol::error err = r;
        tradingWarn() << err.what();
        return 0.0;
    }
    return r.get<double>();
}

void Core::Trading::LuaIndicator::reset()
{
    m_noPreview = false;

    sol::protected_function f = m_self["reset"];
    auto r = f(m_self);
    if (!r.valid())
    {
        sol::error err = r;
        tradingWarn() << err.what();
    }
}

int Core::Trading::LuaIndicator::period() const
{
    return m_meta.period;
}

std::string Core::Trading::LuaIndicator::tf() const
{
    return m_meta.tf;
}

std::string Core::Trading::LuaIndicator::instId() const
{
    return m_meta.instrument;
}