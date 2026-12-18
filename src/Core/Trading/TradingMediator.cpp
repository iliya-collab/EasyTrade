#include "TradingMediator.hpp"
#include "ScriptProvider.hpp"
#include "LuaIndicators/IndicatorManager.hpp"
#include "Common/StdTypesConvertors.hpp"
#include "Tools/Logging.hpp"

Core::TradingMediator::TradingMediator(QObject* parent)
    : BaseMediatorSignals{parent}
{}

void Core::TradingMediator::refreshIndicatorScripts()
{
    auto& provider = ScriptProvider::instance();
    provider.readScripts();

    Tools::Types::Indicators indicators;
    const QStringList inds = provider.indicators();
    for (const QString& rel : inds)
    {
        const std::string abs = (ScriptProvider::indicatorsPath() + rel).toStdString();
        auto meta = Trading::IndicatorManager::instance().describe(abs);
        if (!meta)
            continue;

        IndicatorInfo info;
        info.path = QString::fromStdString(abs);
        info.name = QString::fromStdString(meta->name);
        info.description = QString::fromStdString(meta->description);

        indicators.push_back(info);
    }

    emit indicatorsLoaded(std::move(indicators));
}

void Core::TradingMediator::createIndicator(const QString& path)
{
    auto comp = Trading::IndicatorManager::instance().create(path.toStdString());
    if (!comp)
        emit errorOccurred(QString::fromStdString(comp.error()));
}

void Core::TradingMediator::onKline(const Tools::Types::KlineInfo &kline)
{
    // tradingWarn() << Q_FUNC_INFO << EnumHelpers::intervalToString(kline.m_interval);

    auto bar = Trading::toBar(kline);
    Trading::IndicatorManager::instance().onBar(bar);
}

void Core::TradingMediator::onKlines(const Tools::Types::Klines &klines)
{
    // tradingWarn() << Q_FUNC_INFO;

    std::vector<Trading::Bar> bars;
    const auto sz = klines.size();
    bars.resize(sz);

    for (int i = 0; i < sz; ++i)
        bars[i] = Trading::toBar(klines[i]);

    Trading::IndicatorManager::instance().onBars(bars);
}