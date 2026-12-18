#ifndef MARKETDATAINFO_HPP
#define MARKETDATAINFO_HPP
#include <QString>
#include <QSet>

namespace Core
{

struct MarketDataInfo
{
    // --- Параметры из EngineObject ---
    bool testnet = true;
    QSet<QString> instruments{};
    QString currentInstrument{};
    bool ignoreUnknownInstruments = false;
    bool ensureCurrentInstrument = false;

    // --- Параметры из MarketDataObject ---
    int orderbookDepth    = 50;
    int klineHistoryLimit = 200;
    int maxTradesInMemory = 5000;
    int maxKlinesPerTf    = 5000;

    bool operator==(const MarketDataInfo&) const = default;
};

}

#endif // MARKETDATAINFO_HPP
