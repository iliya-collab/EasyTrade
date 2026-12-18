#ifndef MARKETDATAINFOINSTANCE_HPP
#define MARKETDATAINFOINSTANCE_HPP
#include <QObject>
#include <QMutex>
#include "MarketDataInfo.hpp"

namespace Core
{

class MarketDataInfoInstance : public QObject
{
    Q_OBJECT
public:

    static MarketDataInfoInstance& instance();

    MarketDataInfo get() const;
    void set(const MarketDataInfo& info);

private:

    explicit MarketDataInfoInstance() = default;
    MarketDataInfoInstance(const MarketDataInfoInstance&) = delete;
    MarketDataInfoInstance& operator=(const MarketDataInfoInstance&) = delete;

    mutable QMutex m_mutex;
    MarketDataInfo m_info{};

signals:
    void changed(const MarketDataInfo& info);

};

}

#endif // MARKETDATAINFOINSTANCE_HPP
