#ifndef INDICATORMODEL_HPP
#define INDICATORMODEL_HPP
#include <QAbstractListModel>
#include <qqmlintegration.h>
#include <qqmlregistration.h>
#include "Tools/Types/IndicatorInfo.hpp"

namespace Core::Tools
{

class IndicatorModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("IndicatorModel is created only on the side of C++")

public:

    enum Role {
        PathRole = Qt::UserRole + 1,
        NameRole,
        TfRole,
        PeriodRole,
        OutputsRole,
        DescriptionRole
    };

    explicit IndicatorModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = {}) const override;

    QVariant data(const QModelIndex& idx, int role) const override;

    QHash<int, QByteArray> roleNames() const override;

    void setIndicators(Types::Indicators indicators);

    Q_INVOKABLE QVariantMap get(int index) const;

private:

    Types::Indicators m_indicators;

};

}

#endif // INDICATORLISTMODEL_HPP
