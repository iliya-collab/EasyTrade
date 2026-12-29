#ifndef STDTYPESADAPTERS_HPP
#define STDTYPESADAPTERS_HPP
#include <string>
#include "Tools/StdTypes.hpp"

namespace Core::Trading
{

// Одна свеча в числовом виде. Конвертируется из Kline один раз на входе в стратегию.
struct Bar
{
    int64_t time = 0;    // время открытия свечи
    std::string tf{""};
    std::string instrument{""};
    double open = 0;     // цена первой сделки свечи
    double high = 0;     // максимальная цена за свечу
    double low = 0;      // минимальная цена за свечу
    double close = 0;    // цена последней сделки; у закрытой свечи не меняется
    double volume = 0;   // объём в базовой монете (для BTCUSDT это BTC)
    bool closed = true;
};

}

#endif // STDTYPESADAPTERS_HPP
