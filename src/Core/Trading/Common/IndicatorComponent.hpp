#ifndef INDICATORCOMPONENT_HPP
#define INDICATORCOMPONENT_HPP

#include <memory>
#include <type_traits>
#include <utility>

#include "IIndicator.hpp"
#include "IIndicatorSeries.hpp"

namespace Core::Trading
{

class IndicatorComponent
{
private:

    std::unique_ptr<IIndicator> m_indicator;
    std::unique_ptr<IIndicatorSeries> m_series;
    bool   m_forming = false;
    qint64 m_lastClosedTime = std::numeric_limits<qint64>::min();

    explicit IndicatorComponent(std::unique_ptr<IIndicator> indicator, std::unique_ptr<IIndicatorSeries> series);

public:

    ~IndicatorComponent();

    IndicatorComponent(IndicatorComponent&&) noexcept;
    IndicatorComponent& operator=(IndicatorComponent&&) noexcept;

    IndicatorComponent(const IndicatorComponent&) = delete;
    IndicatorComponent& operator=(const IndicatorComponent&) = delete;

    template<typename TIndicator, typename TIndicatorSeries, typename... Args>
    static IndicatorComponent create(Args&&... args)
    {
        static_assert(std::is_base_of_v<IIndicator, TIndicator>,
                      "TIndicator must inherit from IIndicator!");

        auto indicator = std::make_unique<TIndicator>(std::forward<Args>(args)...);
        auto outputs = indicator->outputs();
        auto series = std::make_unique<TIndicatorSeries>(outputs);

        return IndicatorComponent(std::move(indicator), std::move(series));
    }

    IIndicator* indicator() noexcept;
    const IIndicator* indicator() const;

    IIndicatorSeries* series() noexcept;
    const IIndicatorSeries* series() const;

    bool isValid() const;

    void onBar(const Bar& bar);
    void reset();

};

}

#endif // INDICATORCOMPONENT_HPP
