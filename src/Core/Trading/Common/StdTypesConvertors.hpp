#ifndef STDTYPESCONVERTORS_HPP
#define STDTYPESCONVERTORS_HPP
#include "StdTypesAdapters.hpp"

namespace Core::Trading
{

inline Bar toBar(const KlineInfo& info)
{
    Bar bar;

    bar.time   = info.m_start;
    bar.closed = info.m_confirm;
    bar.tf     = Eh::intervalToString(info.m_interval).toStdString();
    bar.instrument = Tools::Types::InstrumentInfo::makeId(info.m_category, info.m_symbol).toStdString();
    bar.open   = info.m_open.toDouble();
    bar.close  = info.m_close.toDouble();
    bar.high   = info.m_high.toDouble();
    bar.low    = info.m_low.toDouble();
    bar.volume = info.m_volume.toDouble();

    return bar;
}

}

#endif // STDTYPESCONVERTORS_HPP
