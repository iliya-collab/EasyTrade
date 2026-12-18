#include "MarketDataInfoInstance.hpp"
#include "MarketDataMediator.hpp"
#include "Markets/Bybit/BybitMarketDataService.hpp"
#include "Markets/Bybit/BybitMarketDataStreamer.hpp"

namespace Core {

static QSet<Streamer::PublicStreams> defaultStreams()
{
    static QSet<Streamer::PublicStreams> streams = {
        Streamer::PublicStreams::Ticker,
        Streamer::PublicStreams::Kline1m,
        Streamer::PublicStreams::Kline3m,
        Streamer::PublicStreams::Kline5m,
        Streamer::PublicStreams::Kline15m,
        Streamer::PublicStreams::Kline30m,
        Streamer::PublicStreams::Kline1h,
        Streamer::PublicStreams::Kline2h,
        Streamer::PublicStreams::Kline4h,
        Streamer::PublicStreams::Kline6h,
        Streamer::PublicStreams::Kline12h,
        Streamer::PublicStreams::Kline1D,
        Streamer::PublicStreams::Kline1W,
        Streamer::PublicStreams::Kline1M,
        Streamer::PublicStreams::PublicTrade
    };
    return streams;
}

MarketDataMediator::MarketDataMediator(QObject* parent)
    : MultiMediator(parent)
{
    m_publicService = new BybitMarketDataService(this);
    m_marketDataRep = new Repository::MarketDataRepository(this);

    m_pool.addStream(new BybitMarketDataStreamer(Eh::MarketType::Spot, this));
    m_pool.addStream(new BybitMarketDataStreamer(Eh::MarketType::Linear, this));

    connect(m_marketDataRep, &Repository::MarketDataRepository::errorOccurred,
            this, &MarketDataMediator::errorOccurred);

    // Связываем Сеть (REST)
    bindService(m_publicService->signaller());

    connect(m_publicService->signaller(), &Service::MarketDataServiceSignals::allInstrumentsInfoReceived,
            this, &MarketDataMediator::onInstrumentsReady);

    connect(m_publicService->signaller(), &Service::MarketDataServiceSignals::klinesReceived,
            this, &MarketDataMediator::onKlinesReady);

    // Связываем публичные стримы в пуле соединений
    for (auto* s : m_pool.streams())
    {
        auto* mds = dynamic_cast<Streamer::IMarketDataStreamer*>(s);
        if (!mds)
            continue;

        bindStreamer(mds->signaller());

        connect(mds->signaller(), &Streamer::MarketDataStreamerSignals::klineUpdated,
                this, &MarketDataMediator::onKlineReceived);

        connect(mds->signaller(), &Streamer::MarketDataStreamerSignals::tickerUpdated,
                this, &MarketDataMediator::tickerReady);

        connect(mds->signaller(), &Streamer::MarketDataStreamerSignals::orderbookSnapshot,
                this, &MarketDataMediator::snapshotOrderbookReady);

        connect(mds->signaller(), &Streamer::MarketDataStreamerSignals::orderbookDeltaUpdated,
                this, &MarketDataMediator::deltaUpdateOrderbookReady);

        connect(mds->signaller(), &Streamer::MarketDataStreamerSignals::publicTradeUpdated,
                this, &MarketDataMediator::onPublicTradesReceived);
    }


}

MarketDataMediator::~MarketDataMediator()
{
    forEachStreamer([](Streamer::IStreamer* s) {
        if (s && s->isRunning())
            s->stop();
    });
}

void MarketDataMediator::unsubscribe(EnumHelpers::MarketType market, const QString &symbol)
{
    auto* mds = dynamic_cast<Streamer::IMarketDataStreamer*>(streamerFor(market));
    if (!mds)
    {
        emit errorOccurred("[unsubscribe] No streamer for market: " + Eh::marketTypeToApiString(market));
        return;
    }

    auto streams = defaultStreams();
    auto orderbook = Streamer::nearestOrderbookDepth(
        MarketDataInfoInstance::instance().get().orderbookDepth);
    streams.insert(orderbook);
    mds->unsubscribeSymbol(symbol, streams);
}

void MarketDataMediator::subscribe(EnumHelpers::MarketType market, const QString &symbol)
{
    auto* mds = dynamic_cast<Streamer::IMarketDataStreamer*>(streamerFor(market));
    if (!mds)
    {
        emit errorOccurred("[subscribe] No streamer for market: " + Eh::marketTypeToApiString(market));
        return;
    }

    auto streams = defaultStreams();
    auto orderbook = Streamer::nearestOrderbookDepth(
        MarketDataInfoInstance::instance().get().orderbookDepth);
    streams.insert(orderbook);
    mds->subscribeSymbol(symbol, streams);
}

Klines MarketDataMediator::readKlinesFromRepository(const Tools::StdExport &std, const Tools::SpecialExportKlines &special)
{
    return m_marketDataRep->loadKlines(std.m_category,
                                       std.m_symbol,
                                       special.m_interval,
                                       special.m_start,
                                       special.m_end);
}

PublicTrades MarketDataMediator::readPublicTradesFromRepository(const Tools::StdExport& std)
{
    return m_marketDataRep->loadPublicTrades(std.m_category, std.m_symbol);
}

void MarketDataMediator::loadInstruments(EnumHelpers::MarketType type)
{
    emit messageSent(tr("Loading instruments for %1...").arg(Eh::marketTypeToApiString(type)));
    Tools::InstrumentsInfoRequest req;
    req.m_category = type;
    m_publicService->requestInstruments(req);
}

void MarketDataMediator::loadKlines(Tools::KlinesRequest req)
{
    emit messageSent(tr("Loading klines ( market: %1 symbol: %2 tf: %3 )...")
                     .arg(Eh::marketTypeToApiString(req.m_category),
                            req.m_symbol,
                            Eh::intervalToString(req.m_interval)));

    if (!req.m_limit.has_value())
        req.m_limit = MarketDataInfoInstance::instance().get().klineHistoryLimit;

    m_publicService->requestKlines(req);
}

void MarketDataMediator::init()
{
    auto info = MarketDataInfoInstance::instance().get();
    m_publicService->init(info.testnet);

    for (auto* s : m_pool.streams())
    {
        auto* mds = dynamic_cast<Streamer::IMarketDataStreamer*>(s);
        if (!mds)
            continue;
        mds->init(info.testnet);
    }

    try
    {
        m_marketDataRep->init(info.testnet);
    }
    catch (const std::exception& e)
    {
        qCritical() << e.what();
    }
}

ConnectionsPool &MarketDataMediator::pool() { return m_pool; }

const ConnectionsPool &MarketDataMediator::cpool() const { return m_pool; }

void MarketDataMediator::onInstrumentsReady(const Instruments &instruments)
{
    emit messageSent(tr("Instruments for %1 ready: %2")
                         .arg(Eh::marketTypeToApiString(instruments.first().m_category),
                              QString::number(instruments.size())));
    emit instrumentsReady(instruments);
}

void MarketDataMediator::onKlineReceived(const KlineInfo& kline)
{
    if (kline.m_confirm)
    {
        m_marketDataRep->saveKlines(kline);
    }
    emit klineUpdated(kline);
}

void MarketDataMediator::onKlinesReady(const Klines& klines)
{
    emit messageSent(tr("Klines ready ( market: %1 symbol: %2 tf: %3 ): %4")
                        .arg(Eh::marketTypeToApiString(klines.first().m_category),
                                klines.first().m_symbol,
                                Eh::intervalToString(klines.first().m_interval),
                                QString::number(klines.size())));

    m_marketDataRep->saveKlines(klines);

    emit historicalKlinesReady(klines);
}

void MarketDataMediator::onPublicTradesReceived(const PublicTrades& trades)
{
    m_marketDataRep->savePublicTrades(trades);
    emit tradesReady(trades);
}

}