#ifndef TRADINGMEDIATOR_HPP
#define TRADINGMEDIATOR_HPP
#include "Tools/Types/KlineInfo.hpp"
#include "Tools/Types/IndicatorInfo.hpp"
#include "BaseMediatorSignals.hpp"

namespace Core
{

class TradingMediator : public BaseMediatorSignals
{
    Q_OBJECT

public:

    explicit TradingMediator(QObject* parent = nullptr);

    void refreshIndicatorScripts();
    void createIndicator(const QString& path);

    void onKline(const Tools::Types::KlineInfo& kline);
    void onKlines(const Tools::Types::Klines& klines);

signals:

    void indicatorsLoaded(Tools::Types::Indicators indicators);

};

}

#endif // TRADINGMEDIATOR_HPP
