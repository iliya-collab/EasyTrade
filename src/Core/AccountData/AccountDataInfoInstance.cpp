#include "AccountDataInfoInstance.hpp"

Core::AccountDataInfoInstance &Core::AccountDataInfoInstance::instance()
{
    static AccountDataInfoInstance inst;
    return inst;
}

Core::AccountDataInfo Core::AccountDataInfoInstance::get() const
{
    QMutexLocker locker(&m_mutex);
    return m_info;
}

void Core::AccountDataInfoInstance::set(const AccountDataInfo &info)
{
    {
        QMutexLocker locker(&m_mutex);
        if (m_info == info)
            return;
        m_info = info;
    }
    emit changed(info);
}
