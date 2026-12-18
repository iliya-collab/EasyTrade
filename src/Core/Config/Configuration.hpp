#ifndef CONFIGURATION_HPP
#define CONFIGURATION_HPP
#include <QHash>
#include <QString>
#include "Tools/StdTypes.hpp"

namespace Core
{

constexpr int clampOrderbookDepth(int v)    { return qBound(1, v, 1000); }
constexpr int clampKlineHistoryLimit(int v) { return qBound(1, v, 1000); }
constexpr int clampMaxTrades(int v)         { return qBound(100, v, 100000); }
constexpr int clampMaxKlinesPerTf(int v)    { return qBound(100, v, 100000); }

// Приватные данные
struct AccountParams
{
    // Выбранный ключ для работы
    QString activeApi = "";
    // Набор ключей
    QMap<QString, Api> apis{};
};

struct MarketDataParams
{
    int orderbookDepth    = 50;
    int klineHistoryLimit = 200;
    int maxTradesInMemory = 5000;
    int maxKlinesPerTf    = 5000;

    MarketDataParams sanitized() const
    {
        MarketDataParams r  = *this;
        r.orderbookDepth    = clampOrderbookDepth(r.orderbookDepth);
        r.klineHistoryLimit = clampKlineHistoryLimit(r.klineHistoryLimit);
        r.maxTradesInMemory = clampMaxTrades(r.maxTradesInMemory);
        r.maxKlinesPerTf    = clampMaxKlinesPerTf(r.maxKlinesPerTf);
        return r;
    }

    bool operator==(const MarketDataParams&) const = default;
};

// Общее параметры для приложения
struct EngineParams
{
    // Авто подключение к бирже
    bool autoConnection = true;
    // Включение/отключение торговли
    bool enableTrades = false;
    // Тип сети
    bool testnet = true;
    // Открыть инструменты при запуске
    QSet<QString> instruments{};
    // Игнорировать инструменты, которыx нет в списке доступных
    bool ignoreUnknownInstruments = false;
    // Если true, то гарантирует, что currentInstrument присутствует в instruments
    bool ensureCurrentInstrument = false;
    // Какой инструмент будет использоваться при старте
    QString currentInstrument{};
};

// Параметры конфигурации
struct ConfigurationParams
{
    MarketDataParams marketData;
    AccountParams account;
    EngineParams engine;

};

}

#endif