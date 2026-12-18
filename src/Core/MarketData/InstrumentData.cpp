#include "InstrumentData.hpp"
#include "MarketDataInfoInstance.hpp"

Core::InstrumentData::InstrumentData(const InstrumentInfo &info, QObject *parent)
    : QObject(parent), m_info{info}
{
    auto& cfg = MarketDataInfoInstance::instance();
    auto mdInfo = cfg.get();
    applyLimits(mdInfo);
    connect(&cfg, &MarketDataInfoInstance::changed,
            this, &InstrumentData::applyLimits);
}

void Core::InstrumentData::updateKline(const KlineInfo &kline)
{
    m_klineStore.updateKline(kline);
    emit klineStoreChanged();
}

void Core::InstrumentData::addHistoricalKlines(const Klines& klines)
{
    if (klines.isEmpty())
        return;
    m_klineStore.addHistoricalKlines(klines);
    emit klineStoreChanged();
}

void Core::InstrumentData::applyLimits(const MarketDataInfo &l)
{
    m_asks.setMaxDepth(l.orderbookDepth);
    m_bids.setMaxDepth(l.orderbookDepth);
    m_trades.setMaxTradesInMemory(l.maxTradesInMemory);
    m_klineStore.setMaxKlinesPerTf(l.maxKlinesPerTf);
}

void Core::InstrumentData::updateTicker(const TickerInfo& ticker)
{
    m_ticker = ticker;
    emit tickerChanged();
}

void Core::InstrumentData::snapshotOrderbook(const OrderbookInfo& orderbook)
{
    m_asks.snapshot(orderbook.m_asks);
    m_bids.snapshot(orderbook.m_bids);
    emit asksChanged();
    emit bidsChanged();
}

void Core::InstrumentData::deltaUpdateOrderbook(const OrderbookInfo& orderbook)
{
    m_asks.deltaUpdate(orderbook.m_asks);
    m_bids.deltaUpdate(orderbook.m_bids);
    emit asksChanged();
    emit bidsChanged();
}

void Core::InstrumentData::updateTrades(const PublicTrades& trades)
{
    if (trades.isEmpty())
        return;
    m_trades.addTradeBatch(trades);
    emit tradesChanged();
}