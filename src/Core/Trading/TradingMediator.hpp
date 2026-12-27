#ifndef TRADINGMEDIATOR_HPP
#define TRADINGMEDIATOR_HPP
#include "Tools/Types/KlineInfo.hpp"
#include "Tools/Types/IndicatorInfo.hpp"
#include "BaseMediatorSignals.hpp"
#include "Trading/LuaIndicators/IndicatorParams.hpp"

namespace Core
{

class TradingMediator : public BaseMediatorSignals
{
    Q_OBJECT

public:

    explicit TradingMediator(QObject* parent = nullptr);

    void refreshIndicatorScripts();
    void createIndicator(const QString& path, const Trading::IndicatorParams& params = {});
    void removeIndicator(const QString& id);

    void onKline(const Tools::Types::KlineInfo& kline);
    void onKlines(const Tools::Types::Klines& klines);

signals:

    void indicatorsLoaded(Tools::Types::Indicators indicators);

    void indicatorCreated(const QString& id);
    void indicatorRemoved(const QString& id);
};

}

#endif // TRADINGMEDIATOR_HPP
