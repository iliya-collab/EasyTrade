#include "IndicatorComponent.hpp"

Core::Trading::IndicatorComponent::IndicatorComponent(std::unique_ptr<IIndicator> indicator, std::unique_ptr<IIndicatorSeries> series)
    : m_indicator(std::move(indicator)), m_series(std::move(series)) {}

Core::Trading::IndicatorComponent::~IndicatorComponent() = default;

Core::Trading::IndicatorComponent::IndicatorComponent(IndicatorComponent &&) noexcept = default;

void Core::Trading::IndicatorComponent::onBar(const Bar &bar)
{
    if (bar.time <= m_lastClosedTime)
        return;

    // Бар закрылся занисим его в серию
    if (bar.closed)
    {
        m_indicator->update(bar);

        if (m_forming)
            m_series->updateLast(m_indicator.get());
        else
            m_series->append(m_indicator.get());

        m_forming = false;
        m_lastClosedTime = bar.time;
        return;
    }

    // Бар формируется: индикатор обновляет состояние и первый тик занисится в серию
    m_indicator->peek(bar);

    if (m_forming)
        m_series->updateLast(m_indicator.get());
    else
    {
        m_series->append(m_indicator.get());
        m_forming = true;
    }
}

void Core::Trading::IndicatorComponent::reset()
{
    m_indicator->reset();
    m_series->clear();
    m_forming = false;
    m_lastClosedTime = std::numeric_limits<qint64>::min();
}

Core::Trading::IndicatorComponent &Core::Trading::IndicatorComponent::operator=(IndicatorComponent &&) noexcept = default;



Core::Trading::IIndicator *Core::Trading::IndicatorComponent::indicator() noexcept { return m_indicator.get(); }



const Core::Trading::IIndicator *Core::Trading::IndicatorComponent::indicator() const { return m_indicator.get(); }



Core::Trading::IIndicatorSeries *Core::Trading::IndicatorComponent::series() noexcept { return m_series.get(); }



const Core::Trading::IIndicatorSeries *Core::Trading::IndicatorComponent::series() const { return m_series.get(); }



bool Core::Trading::IndicatorComponent::isValid() const { return m_indicator != nullptr; }

