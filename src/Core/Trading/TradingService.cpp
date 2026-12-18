#include "TradingService.hpp"
#include "Tools/Logging.hpp"

Core::TradingService::TradingService(TradingState* state, TradingMediator* mediator,
                                     QObject* parent)
    : BaseServiceSignals{parent}
    , m_state(state)
    , m_mediator(mediator)
{
    connect(m_mediator, &TradingMediator::indicatorsLoaded,
            m_state,    &TradingState::setIndicators);

    connect(m_mediator, &TradingMediator::errorOccurred,
            this, &TradingService::errorOccurred);

    connect(m_mediator, &TradingMediator::messageSent,
            this, &TradingService::messageReceived);
}

void Core::TradingService::refreshIndicatorScripts()
{
    QMetaObject::invokeMethod(m_mediator, &TradingMediator::refreshIndicatorScripts);
}

void Core::TradingService::createIndicator(const QString &path)
{
    tradingWarn() << Q_FUNC_INFO;
    QMetaObject::invokeMethod(m_mediator, [path, this]() {
        m_mediator->createIndicator(path);
    });
}