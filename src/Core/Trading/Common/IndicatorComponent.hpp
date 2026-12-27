#ifndef INDICATORCOMPONENT_HPP
#define INDICATORCOMPONENT_HPP

#include <memory>
#include <type_traits>
#include <utility>

#include "IIndicator.hpp"
#include "IndicatorSeries.hpp"
#include "BarSeries.hpp"
#include "Trading/OwningPool.hpp"

namespace Core::Trading
{

class IndicatorComponent
{
public:

    using ChildIndicatorComponent = OwningPool<IndicatorComponent>;

private:

    std::string m_id;
    std::unique_ptr<IIndicator> m_indicator;
    IndicatorSeries m_series;
    BarSeries m_bars;
    ChildIndicatorComponent m_children;

    bool   m_forming = false;
    qint64 m_lastClosedTime = std::numeric_limits<qint64>::min();

    explicit IndicatorComponent(const std::string& id, std::unique_ptr<IIndicator> indicator,
                                const IndicatorSeries& series, const BarSeries& bars);

public:

    ~IndicatorComponent() = default;

    IndicatorComponent(IndicatorComponent&&) noexcept = default;
    IndicatorComponent& operator=(IndicatorComponent&&) noexcept = default;

    IndicatorComponent(const IndicatorComponent&) = delete;
    IndicatorComponent& operator=(const IndicatorComponent&) = delete;

    template<typename TIndicator, typename... Args>
    static IndicatorComponent create(const std::string& id, Args&&... args)
    {
        static_assert(std::is_base_of_v<IIndicator, TIndicator>,
                      "TIndicator must inherit from IIndicator!");
        static_assert(!std::is_abstract_v<TIndicator>,
                      "TIndicator must not be abstract!");
        static_assert(std::is_convertible_v<TIndicator*, IIndicator*>,
                      "TIndicator must publicly inherit from IIndicator!");

        auto indicator = std::make_unique<TIndicator>(std::forward<Args>(args)...);
        auto outputs = indicator->outputs();

        return IndicatorComponent(id, std::move(indicator), IndicatorSeries(outputs), BarSeries());
    }

    IIndicator* indicator() noexcept;
    const IIndicator* cindicator() const;

    IndicatorSeries& series() noexcept;
    const IndicatorSeries& cseries() const;

    BarSeries& bars() noexcept;
    const BarSeries& cbars() const;

    std::string id() const;

    ChildIndicatorComponent& children();
    const ChildIndicatorComponent& cchildren() const;
    bool isValid() const;
    void reset();

    void onBar(const Bar& bar);

};

}

#endif // INDICATORCOMPONENT_HPP
