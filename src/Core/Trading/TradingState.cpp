#include "TradingState.hpp"
#include "ScriptProvider.hpp"

Core::TradingState::TradingState(QObject* parent)
    : QObject{parent}
    , m_indicatorsPath(ScriptProvider::indicatorsPath())
    , m_indicatorModel(new Tools::IndicatorModel(this))
{}

void Core::TradingState::setIndicators(Tools::Types::Indicators indicators)
{
    m_indicatorModel->setIndicators(std::move(indicators));
    emit indicatorModelChanged();
}
