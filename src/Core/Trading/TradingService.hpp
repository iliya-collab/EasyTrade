#ifndef TRADINGSERVICE_HPP
#define TRADINGSERVICE_HPP
#include "TradingState.hpp"
#include "TradingMediator.hpp"
#include "BaseServiceSignals.hpp"
#include <QPointer>

namespace Core
{

class TradingService : public BaseServiceSignals
{
    Q_OBJECT
public:

    explicit TradingService(TradingState* state, TradingMediator* mediator,
                            QObject* parent = nullptr);

    Q_INVOKABLE void refreshIndicatorScripts();
    Q_INVOKABLE void createIndicator(const QString& path, const QVariantList& params = {});
    Q_INVOKABLE void removeIndicator(const QString& id);

private:

    TradingState* m_state;
    QPointer<TradingMediator> m_mediator;

};

}

#endif // TRADINGSERVICE_HPP
