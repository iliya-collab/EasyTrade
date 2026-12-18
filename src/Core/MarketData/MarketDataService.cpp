#include "MarketDataService.hpp"
#include "MarketDataInfoInstance.hpp"
#include "ThreadsPool.hpp"
#include "Tools/RequestBuilders.hpp"
#include "Tools/ExportBuilders.hpp"
#include "Tools/Logging.hpp"

namespace Core
{

MarketDataService::MarketDataService(MarketDataState* state,
                                 MarketDataMediator* mediator,
                                 QObject *parent) :
    m_state(state), m_mediator(mediator), BaseService(parent)
{
    connect(mediator, &MarketDataMediator::tickerReady,
            state, &MarketDataState::updateTicker);

    connect(mediator, &MarketDataMediator::snapshotOrderbookReady,
            state, &MarketDataState::snapshotOrderbook);

    connect(mediator, &MarketDataMediator::deltaUpdateOrderbookReady,
            state, &MarketDataState::deltaUpdateOrderbook);

    connect(mediator, &MarketDataMediator::klineUpdated,
            state, &MarketDataState::updateKline);

    connect(mediator, &MarketDataMediator::historicalKlinesReady,
            state, &MarketDataState::addHistoricalKlines);

    connect(mediator, &MarketDataMediator::tradesReady,
            state, &MarketDataState::updateTrades);

    // --------------------------------------------------------------------------------------

    connect(mediator, &MarketDataMediator::instrumentsReady,
            state, &MarketDataState::uploadInstruments);

    connect(mediator, &MarketDataMediator::pingMeasured,
            state, &MarketDataState::updatePingMs);

    // --------------------------------------------------------------------------------------

    connect(mediator, &MarketDataMediator::messageSent,
            this, &MarketDataService::messageReceived);

    connect(mediator, &MarketDataMediator::streamerStarted,
            this, &MarketDataService::onStreamerStarted);

    connect(mediator, &MarketDataMediator::streamerStopped,
            this, &MarketDataService::onStreamerStopped);

    connect(mediator, &MarketDataMediator::downloadProgress,
            this, &MarketDataService::downloadProgress);

    connect(mediator, &MarketDataMediator::errorOccurredWithId,
            this, &MarketDataService::onErrorOccurredWithId);

    connect(mediator, &MarketDataMediator::errorOccurred,
            this, &MarketDataService::onErrorOccurred);

    connect(state, &MarketDataState::instrumentsLoaded,
            this, &MarketDataService::onInstrumentsLoaded);

}

void MarketDataService::run()
{
    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator]() { m->runAllStreams(); });
}

void MarketDataService::restart()
{
    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator]() { m->restartAllStreams(); });
}

void MarketDataService::shutdown()
{
    QEventLoop loop;
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);

    connect(m_mediator, &Core::MarketDataMediator::streamerStopped,
            &loop, &QEventLoop::quit, Qt::SingleShotConnection);

    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator]() { m->stopAllStreams(); });

    loop.exec();

}

void MarketDataService::openInstrument(const InstrumentInfo &inst)
{
    if (m_state->isOpened(inst))
    {
        emit messageReceived(QLatin1String("Instrument %1 was already opened").arg(inst.id()));
        return;
    }

    m_state->openInstrument(inst);

    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, inst] {
        m->subscribe(inst.m_category, inst.m_symbol); });

    emit messageReceived(QLatin1String("Instrument %1 was opened").arg(inst.id()));
}

void MarketDataService::closeInstrument(const InstrumentInfo& inst)
{
    if (!m_state->isOpened(inst))
    {
        emit messageReceived(QLatin1String("Instrument %1 was already closed").arg(inst.id()));
        return;
    }

    auto* opened = m_state->getOpenedInstruments();
    const bool wasCurrent = m_state->current()->getInfo().id() == inst.id();
    const int row = opened->indexOf(inst.id());

    m_state->closeInstrument(inst);
    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, inst] {
        m->unsubscribe(inst.m_category, inst.m_symbol); });

    if (wasCurrent && opened->rowCount() > 0)
        m_state->setCurrent(opened->at(qMin(row, opened->rowCount() - 1)));

    emit messageReceived(QLatin1String("Instrument %1 was closed").arg(inst.id()));
}

void MarketDataService::selectCurrentInstrument(const InstrumentInfo &inst)
{
    if (!m_state->isOpened(inst))
        openInstrument(inst);

    m_state->setCurrent(inst);
}

void MarketDataService::loadInstruments(EnumHelpers::MarketType type)
{   
    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, type]() {
        m->loadInstruments(type);
    });
}

void MarketDataService::loadKlines(const QVariantMap& params)
{
    validateAndSend(params, Tools::buildKlinesRequest, [this](const Tools::KlinesRequest& req) {
        ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, req] { m->loadKlines(req); });
    });
}

void MarketDataService::exportKlines(const QString &path,
                                     Tools::Exporter::ExportFormat format,
                                     const QVariantMap &opts,
                                     const QVariantMap& params)
{
    auto reqStd = Tools::buildStdExport(params);
    if (!reqStd.has_value())
    {
        emit errorOccurred(reqStd.error());
        return;
    }

    auto reqSpecial = Tools::buildSpecialExportKlines(params);
    if (!reqSpecial.has_value())
    {
        emit errorOccurred(reqSpecial.error());
        return;
    }

    const QUrl url(path);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : path;

    ThreadsPool::instance().runTask(m_mediator, [=, this, self = QPointer(this), m = m_mediator] {
        auto klines = m->readKlinesFromRepository(*reqStd, *reqSpecial);

        QMetaObject::invokeMethod(self, [=, this] {
            if (klines.isEmpty())
            {
                emit warningOccurred("[export] no klines");
                return;
            }
            doExport(klines, format, localPath,[](const KlineInfo& k) {
                return Tools::Exporter::toField(k); }, opts);
        });
    });
}

void MarketDataService::exportTrades(const QString &path, Tools::Exporter::ExportFormat format, const QVariantMap &opts, const QVariantMap &params)
{
    auto reqStd = Tools::buildStdExport(params);
    if (!reqStd.has_value())
    {
        emit errorOccurred(reqStd.error());
        return;
    }

    const QUrl url(path);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : path;

    ThreadsPool::instance().runTask(m_mediator, [=, self = QPointer(this), m = m_mediator] {
        auto trades = m_mediator->readPublicTradesFromRepository(reqStd.value());

        QMetaObject::invokeMethod(self, [=] {
            if (trades.isEmpty())
            {
                emit warningOccurred("[export] no trades");
                return;
            }
            doExport(trades, format, localPath, [](const PublicTradeInfo& t) {
                return Tools::Exporter::toField(t); }, opts);
        });
    });
}

void MarketDataService::onErrorOccurredWithId(const QString& id, const QString &error)
{
    QString errMsg = id + " : " + error;
    emit errorOccurred(errMsg);
}

void MarketDataService::onStreamerStarted(const QString& id)
{
    emit messageReceived(QLatin1String("Streamer (id : %1) started").arg(id));
    emit streamerStarted(id);

    for (const auto& inst : m_state->collectOpened())
    {
        if (Eh::marketTypeToApiString(inst.m_category) == id)
            ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, inst] {
                m->subscribe(inst.m_category, inst.m_symbol);
            });
    }
}

void MarketDataService::onStreamerStopped(const QString& id)
{
    emit messageReceived(QLatin1String("Streamer (id : %1) stopped").arg(id));
    emit streamerStopped(id);

    for (const auto& inst : m_state->collectOpened())
    {
        if (Eh::marketTypeToApiString(inst.m_category) == id)
            ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, inst] {
                m->unsubscribe(inst.m_category, inst.m_symbol);
            });
    }
}

void MarketDataService::onErrorOccurred(const QString &error)
{
    emit errorOccurred(error);
}

void MarketDataService::onInstrumentsLoaded(const Instruments& loaded)
{
    if (loaded.isEmpty())
        return;

    const auto cfg = MarketDataInfoInstance::instance().get();

    if (!m_configRead)
    {
        m_configRead = true;
        m_pendingIds = QSet<QString>(cfg.instruments.begin(), cfg.instruments.end());
        if (cfg.ensureCurrentInstrument && !cfg.currentInstrument.isEmpty())
            m_pendingIds.insert(cfg.currentInstrument);
    }

    m_loadedMarkets.insert(int(loaded.first().m_category));

    auto* available = m_state->getAvailableInstruments();

    const auto pending = m_pendingIds;
    for (const QString& id : pending)
    {
        if (!available->contains(id))
            continue;

        const auto inst = available->getInstrument(id);

        if (id == cfg.currentInstrument)
            selectCurrentInstrument(inst);
        else
            openInstrument(inst);

        m_pendingIds.remove(id);
    }

    if (m_loadedMarkets.size() >= 2 && !cfg.ignoreUnknownInstruments)
    {
        for (const QString& id : std::as_const(m_pendingIds))
            marketWarn() << "Unknown instrument" << id;
        m_pendingIds.clear();
    }

}

}
