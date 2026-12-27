#include "TradingMediator.hpp"
#include "ScriptProvider.hpp"
#include "LuaIndicators/IndicatorModuleManager.hpp"
#include "LuaIndicators/IndicatorComponentManager.hpp"
#include "Common/StdTypesConvertors.hpp"
#include "Tools/Logging.hpp"

Core::TradingMediator::TradingMediator(QObject* parent)
    : BaseMediatorSignals{parent}
{}

void Core::TradingMediator::refreshIndicatorScripts()
{
    auto& provider = ScriptProvider::instance();
    auto& moduleManager = Trading::IndicatorModuleManager::instance();
    Tools::Types::Indicators indicators;

    provider.readScripts();
    const QStringList inds = provider.indicators();

    for (const QString& rel : inds)
    {
        const std::string abs = (ScriptProvider::indicatorsPath() + rel).toStdString();

        auto module = moduleManager.ensureLoaded(abs);
        if (!module)
            continue;

        IndicatorInfo info;
        info.path = QString::fromStdString(abs);
        info.meta = (*module)->meta;
        info.display = (*module)->display;

        indicators.push_back(info);
    }

    emit indicatorsLoaded(std::move(indicators));
}

void Core::TradingMediator::createIndicator(const QString& path, const Trading::IndicatorParams& params)
{
    auto& componentManager = Trading::IndicatorComponentManager::instance();
    auto& moduleManager = Trading::IndicatorModuleManager::instance();
    std::string stdPath = path.toStdString();

    if (componentManager.wasCreated(stdPath, params))
        return;

    auto* info = moduleManager.get(stdPath);

    if (!info)
        emit errorOccurred(QString("'%1': no such module is loaded").arg(stdPath));

    auto comp = componentManager.create(info, params);
    if (!comp)
        emit errorOccurred(QString::fromStdString(comp.error()));

    emit indicatorCreated(QString::fromStdString((*comp)->id()));
}

void Core::TradingMediator::removeIndicator(const QString &id)
{
    auto& componentManager = Trading::IndicatorComponentManager::instance();
    for (const auto& r : componentManager.removeComponent(id.toStdString()))
        emit indicatorRemoved(QString::fromStdString(r));
}

void Core::TradingMediator::onKline(const Tools::Types::KlineInfo &kline)
{
    // tradingWarn() << Q_FUNC_INFO << EnumHelpers::intervalToString(kline.m_interval);

    auto& componentManager = Trading::IndicatorComponentManager::instance();
    auto bar = Trading::toBar(kline);
    componentManager.onBar(bar);
}

void Core::TradingMediator::onKlines(const Tools::Types::Klines &klines)
{
    // tradingWarn() << Q_FUNC_INFO;

    auto& componentManager = Trading::IndicatorComponentManager::instance();
    std::vector<Trading::Bar> bars;
    const auto sz = klines.size();
    bars.resize(sz);

    for (int i = 0; i < sz; ++i)
        bars[i] = Trading::toBar(klines[i]);

    componentManager.onBars(bars);
}