#pragma once
#include "Tools/Types/EnumHelpers.hpp"

namespace Core::Streamer
{

// Публичные потоки
enum class PublicStreams
{
    None,

    // Тикер
    Ticker,

    // Стакан - по одному значению на глубину
    Orderbook1,
    Orderbook50,
    Orderbook200,
    Orderbook1000,

    // Свечи - по одному значению на интервал
    Kline1m,
    Kline3m,
    Kline5m,
    Kline15m,
    Kline30m,
    Kline1h,
    Kline2h,
    Kline4h,
    Kline6h,
    Kline12h,
    Kline1D,
    Kline1W,
    Kline1M,

    // Публичные сделки
    PublicTrade
};

inline Core::Tools::Types::EnumHelpers::Interval klineInterval(PublicStreams s)
{
    using Core::Tools::Types::EnumHelpers;
    switch (s)
    {
    case PublicStreams::Kline1m:  return EnumHelpers::Interval::Min1;
    case PublicStreams::Kline3m:  return EnumHelpers::Interval::Min3;
    case PublicStreams::Kline5m:  return EnumHelpers::Interval::Min5;
    case PublicStreams::Kline15m: return EnumHelpers::Interval::Min15;
    case PublicStreams::Kline30m: return EnumHelpers::Interval::Min30;
    case PublicStreams::Kline1h:  return EnumHelpers::Interval::Hour1;
    case PublicStreams::Kline2h:  return EnumHelpers::Interval::Hour2;
    case PublicStreams::Kline4h:  return EnumHelpers::Interval::Hour4;
    case PublicStreams::Kline6h:  return EnumHelpers::Interval::Hour6;
    case PublicStreams::Kline12h: return EnumHelpers::Interval::Hour12;
    case PublicStreams::Kline1D:  return EnumHelpers::Interval::Day;
    case PublicStreams::Kline1W:  return EnumHelpers::Interval::Week;
    case PublicStreams::Kline1M:  return EnumHelpers::Interval::Month;
    default:                      return EnumHelpers::Interval::Unknown;
    }
}

inline bool isKlineStream(PublicStreams s) { return klineInterval(s) != Core::Tools::Types::EnumHelpers::Interval::Unknown; }

inline int publicStreamToOrderbookDepth(PublicStreams s)
{
    switch (s)
    {
    case PublicStreams::Orderbook1:    return 1;
    case PublicStreams::Orderbook50:   return 50;
    case PublicStreams::Orderbook200:  return 200;
    case PublicStreams::Orderbook1000: return 1000;
    default:                           return 0;
    }
}

inline PublicStreams orderbookDepthToPublicStream(int depth)
{
    switch (depth)
    {
    case 1:     return PublicStreams::Orderbook1;
    case 50:    return PublicStreams::Orderbook50;
    case 200:   return PublicStreams::Orderbook200;
    case 1000:  return PublicStreams::Orderbook1000;
    default:    return PublicStreams::None;
    }
}

inline bool isOrderbookStream(PublicStreams s) { return publicStreamToOrderbookDepth(s) > 0; }

inline PublicStreams nearestOrderbookDepth(int requiredDepth)
{
    static constexpr std::array kLevels{1, 50, 200, 1000};

    for (auto lvl : kLevels)
        if (lvl >= requiredDepth)
            return orderbookDepthToPublicStream(lvl);

    return PublicStreams::None;
}

// Приватные потокм
enum class PrivateStreams
{
    None,
    Wallet,             // Баланс кошелек
    Order,              // Отслеживание ордеров
    Position,           // Контроль позиции
    Execution           // История сделок
};

}