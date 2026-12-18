#include "MarketDataInfoInstance.hpp"


Core::MarketDataInfoInstance &Core::MarketDataInfoInstance::instance()
{
    static MarketDataInfoInstance inst;
    return inst;
}

Core::MarketDataInfo Core::MarketDataInfoInstance::get() const
{
    QMutexLocker locker(&m_mutex);
    return m_info;
}

void Core::MarketDataInfoInstance::set(const MarketDataInfo &info)
{
    {
        QMutexLocker locker(&m_mutex);
        if (m_info == info)
            return;
        m_info = info;
    }
    emit changed(info);
}
