#include "AccountService.hpp"
#include "ThreadsPool.hpp"
#include "Tools/RequestBuilders.hpp"
#include "Tools/ExportBuilders.hpp"

Core::AccountService::AccountService(AccountState* state, AccountMediator* mediator, QObject *parent)
    : m_state(state), m_mediator(mediator), BaseService(parent)
{

    connect(mediator, &AccountMediator::accountVerificationReady,
            state, &AccountState::setAccountVerified);

    connect(mediator, &AccountMediator::apiReady,
            state, &AccountState::setApi);

    connect(mediator, &AccountMediator::apiInfoReady,
            state, &AccountState::setApiInfo);

    connect(mediator, &AccountMediator::walletReady,
            state, &AccountState::upsertWallet);

    connect(mediator, &AccountMediator::walletSnapshotReady,
            state, &AccountState::upsertWallet);

    connect(mediator, &AccountMediator::orderReady,
            state, &AccountState::updateOrder);

    connect(mediator, &AccountMediator::executionReady,
            state, &AccountState::updateExecution);

    connect(mediator, &AccountMediator::positionReady,
            state, &AccountState::updatePosition);

    connect(mediator, &AccountMediator::orderHistoryReady,
            state, &AccountState::updateOrders);

    connect(mediator, &AccountMediator::openOrdersReady,
            state, &AccountState::updateOrders);

    connect(mediator, &AccountMediator::tradeHistoryReady,
            state, &AccountState::updateExecutions);

    connect(mediator, &AccountMediator::feeRatesReady,
            state, &AccountState::setFeeRates);

// ---------------------------------------------------------------------------------

    connect(mediator, &AccountMediator::messageSent,
            this, &AccountService::messageReceived);

    connect(mediator, &AccountMediator::streamerStarted,
            this, &AccountService::onStreamerStarted);

    connect(mediator, &AccountMediator::streamerStopped,
            this, &AccountService::onStreamerStopped);

    connect(mediator, &AccountMediator::downloadProgress,
            this, &AccountService::downloadProgress);

    connect(mediator, &AccountMediator::errorOccurredWithId,
            this, &AccountService::onErrorOccurredWithId);

    connect(mediator, &AccountMediator::errorOccurred,
            this, &AccountService::onErrorOccurred);
}

void Core::AccountService::init(const Api &api, bool isTestnet)
{
    m_mediator->init(api, isTestnet);
}

void Core::AccountService::run()
{
    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator]() { m->runStreamer(); });
}

void Core::AccountService::restart()
{
    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator]() { m->restartStreamer(); });
}

void Core::AccountService::shutdown()
{
    QEventLoop loop;
    QTimer::singleShot(5000, &loop, &QEventLoop::quit);

    connect(m_mediator, &Core::AccountMediator::streamerStopped,
            &loop, &QEventLoop::quit, Qt::SingleShotConnection);

    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator]() { m->stopStreamer(); });

    loop.exec();
}

void Core::AccountService::subscribe()
{
    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator]() { m->subscribe(); });
}

void Core::AccountService::requestWalletBalance()
{
    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator]() { m->requestWalletBalance(); });
}

void Core::AccountService::requestInfoAboutApi()
{
    ThreadsPool::instance().runTask(m_mediator, [m = m_mediator]() { m->requestInfoAboutApi(); });
}

void Core::AccountService::onErrorOccurredWithId(const QString& id, const QString &error)
{
    QString errMsg = id + " : " + error;
    emit errorOccurred(errMsg);
}

void Core::AccountService::onErrorOccurred(const QString &error)
{
    emit errorOccurred(error);
}

void Core::AccountService::onStreamerStarted(const QString& id)
{
    subscribe();
    emit messageReceived(QLatin1String("Streamer (id : %1) started").arg(id));
    emit streamerStarted(id);
}

void Core::AccountService::onStreamerStopped(const QString& id)
{
    emit messageReceived(QLatin1String("Streamer (id : %1) stopped").arg(id));
    emit streamerStopped(id);
}

void Core::AccountService::createOrder(const QVariantMap& params)
{
    if (!m_enableTrades)
    {
        emit warningOccurred("[createOrder] Trading was disabled");
        return;
    }

    validateAndSend(params, Tools::buildOrderRequest, [this](const Tools::OrderRequest& req) {
        ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, req] { m->requestCreateOrder(req); });
    });
}

void Core::AccountService::amendOrder(const QVariantMap& params)
{
    if (!m_enableTrades)
    {
        emit warningOccurred("[amendOrder] Trading was disabled");
        return;
    }

    validateAndSend(params, Tools::buildOrderAmendRequest, [this](const Tools::OrderAmendRequest& req) {
        ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, req] { m->requestAmendOrder(req); });
    });
}

void Core::AccountService::cancelOrder(const QVariantMap& params)
{
    if (!m_enableTrades)
    {
        emit warningOccurred("[cancelOrder] Trading was disabled");
        return;
    }

    validateAndSend(params, Tools::buildOrderCancelRequest, [this](const Tools::OrderCancelRequest& req) {
        ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, req] { m->requestCancelOrder(req); });
    });
}

void Core::AccountService::cancelAllOrders(const QVariantMap& params)
{
    if (!m_enableTrades)
    {
        emit warningOccurred("[cancelAllOrders] Trading was disabled");
        return;
    }

    validateAndSend(params, Tools::buildOrderCancelAllRequest, [this](const Tools::OrderCancelAllRequest& req) {
        ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, req] { m->requestCancelAllOrders(req); });
    });
}

void Core::AccountService::requestOpenOrders(const QVariantMap& params)
{
    validateAndSend(params, Tools::buildOpenOrdersRequest, [this](const Tools::OpenOrdersRequest& req) {
        ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, req] { m->requestOpenOrders(req); });
    });
}

void Core::AccountService::requestOrderHistory(const QVariantMap& params)
{
    validateAndSend(params, Tools::buildOrderHistoryRequest, [this](const Tools::OrderHistoryRequest& req) {
        ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, req] { m->requestOrderHistory(req); });
    });
}

void Core::AccountService::requestTradeHistory(const QVariantMap &params)
{
    validateAndSend(params, Tools::buildTradeHistoryRequest, [this](const Tools::TradeHistoryRequest& req) {
        ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, req] { m->requestTradeHistory(req); });
    });
}

void Core::AccountService::requestFeeRates(const QVariantMap &params)
{
    validateAndSend(params, Tools::buildFeeRatesRequest, [this](const Tools::FeeRateRequest& req) {
        ThreadsPool::instance().runTask(m_mediator, [m = m_mediator, req] { m->requestFeeRates(req); });
    });
}

void Core::AccountService::exportOrders(const QString &path, Tools::Exporter::ExportFormat format, const QVariantMap &opts, const QVariantMap &params)
{
    auto req = Tools::buildStdExport(params);
    if (!req.has_value())
    {
        emit errorOccurred(req.error());
        return;
    }

    const QUrl url(path);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : path;

    ThreadsPool::instance().runTask(m_mediator, [=, this, self = QPointer(this), m = m_mediator] {
        auto orders = m_mediator->readOrdersFromRepository(req.value());

        QMetaObject::invokeMethod(self, [=, this] {
            if (orders.isEmpty())
            {
                emit warningOccurred("[export] no orders");
                return;
            }

            doExport(orders, format, localPath, [](const OrderInfo& o) { return Tools::Exporter::toField(o); }, opts);
        });
    });

}

void Core::AccountService::exportExecs(const QString &path, Tools::Exporter::ExportFormat format, const QVariantMap &opts, const QVariantMap &params)
{
    auto req = Tools::buildStdExport(params);
    if (!req.has_value())
    {
        emit errorOccurred(req.error());
        return;
    }

    const QUrl url(path);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : path;

    ThreadsPool::instance().runTask(m_mediator, [=, this, self = QPointer(this), m = m_mediator] {
        auto execs = m_mediator->readExecsFromRepository(req.value());

        QMetaObject::invokeMethod(self, [=, this] {
            if (execs.isEmpty())
            {
                emit warningOccurred("[export] No execs");
                return;
            }

            doExport(execs, format, localPath, [](const ExecutionInfo& e) { return Tools::Exporter::toField(e); }, opts);
        });
    });

}
