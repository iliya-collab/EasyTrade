#ifndef INDICATORINFO_HPP
#define INDICATORINFO_HPP
#include "RegistrationToolsTypes.hpp"

namespace Core::Tools::Types
{

// Объединяет информацию из meta и display таблиц для работы из UI
struct IndicatorInfo
{
    Q_GADGET
    QML_VALUE_TYPE(tIndicatorInfo)

    Q_PROPERTY(QString path MEMBER path)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString description MEMBER description)

public:

    QString path;
    QString name;
    QString description;

    bool operator==(const IndicatorInfo &other) const = default;

};

using Indicators = QList<IndicatorInfo>;

}

#endif // INDICATORINFO_HPP
