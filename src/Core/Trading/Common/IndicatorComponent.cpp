#include "IndicatorComponent.hpp"

Core::Trading::IndicatorComponent::IndicatorComponent(const std::string& id, std::unique_ptr<IIndicator> indicator,
                                                      const IndicatorSeries& series, const BarSeries& bars)
    : m_id(id), m_indicator(std::move(indicator)), m_series(std::move(series)), m_bars(std::move(bars)) {}


void Core::Trading::IndicatorComponent::onBar(const Bar &bar)
{
    // Проходимся по детям этого компонента
    for (auto& [id, child] : m_children.pool())
        child->onBar(bar);

    if (m_indicator->tf() != bar.tf || m_indicator->instrument() != bar.instrument)
        return;

    if (bar.time <= m_lastClosedTime)
        return;

    // Бар закрылся занисим его в серию
    if (bar.closed)
    {
        m_indicator->update(bar);
        m_bars.append(bar);

        if (m_forming)
            m_series.updateLast(m_indicator.get());
        else
            m_series.append(m_indicator.get());

        m_forming = false;
        m_lastClosedTime = bar.time;
        return;
    }

    // Бар формируется: индикатор обновляет состояние и первый тик занисится в серию
    m_indicator->peek(bar);

    if (m_forming)
        m_series.updateLast(m_indicator.get());
    else
    {
        m_series.append(m_indicator.get());
        m_forming = true;
    }
}

void Core::Trading::IndicatorComponent::reset()
{
    for (auto& [id, child] : m_children.pool())
        child->reset();
    m_indicator->reset();
    m_series.clear();
    m_bars.clear();
    m_forming = false;
    m_lastClosedTime = std::numeric_limits<qint64>::min();
}

std::string Core::Trading::IndicatorComponent::id() const { return m_id; }

Core::Trading::IndicatorComponent::ChildIndicatorComponent& Core::Trading::IndicatorComponent::children() { return m_children; }

const Core::Trading::IndicatorComponent::ChildIndicatorComponent& Core::Trading::IndicatorComponent::cchildren() const { return m_children; }

const Core::Trading::BarSeries &Core::Trading::IndicatorComponent::cbars() const { return m_bars; }

Core::Trading::BarSeries &Core::Trading::IndicatorComponent::bars() noexcept { return m_bars; }

Core::Trading::IIndicator *Core::Trading::IndicatorComponent::indicator() noexcept { return m_indicator.get(); }

const Core::Trading::IIndicator *Core::Trading::IndicatorComponent::cindicator() const { return m_indicator.get(); }

Core::Trading::IndicatorSeries& Core::Trading::IndicatorComponent::series() noexcept { return m_series; }

const Core::Trading::IndicatorSeries& Core::Trading::IndicatorComponent::cseries() const { return m_series; }

bool Core::Trading::IndicatorComponent::isValid() const { return m_indicator != nullptr; }

