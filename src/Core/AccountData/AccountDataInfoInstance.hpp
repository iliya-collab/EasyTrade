#ifndef ACCOUNTDATAINFOINSTANCE_HPP
#define ACCOUNTDATAINFOINSTANCE_HPP
#include <QObject>
#include <QMutex>
#include "AccountDataInfo.hpp"

namespace Core
{

class AccountDataInfoInstance : public QObject
{
    Q_OBJECT
public:

    static AccountDataInfoInstance& instance();

    AccountDataInfo get() const;
    void set(const AccountDataInfo& info);

private:

    explicit AccountDataInfoInstance() = default;
    AccountDataInfoInstance(const AccountDataInfoInstance&) = delete;
    AccountDataInfoInstance& operator=(const AccountDataInfoInstance&) = delete;

    mutable QMutex m_mutex;
    AccountDataInfo m_info{};

signals:
    void changed(const Core::AccountDataInfo& info);

};

}

#endif // ACCOUNTDATAINFOINSTANCE_HPP
