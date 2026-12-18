#pragma once
#include "Tools/Types/EnumHelpers.hpp"
#include <QSortFilterProxyModel>
#include <qqmlregistration.h>

namespace Core::Tools {

    class InstrumentFilterProxyModel : public QSortFilterProxyModel {
        Q_OBJECT
        QML_ELEMENT

        Q_PROPERTY(QString symbolFilter READ getSymbolFilter WRITE setSymbolFilter NOTIFY symbolFilterChanged FINAL)
        Q_PROPERTY(Types::EnumHelpers::MarketType categoryFilter READ getCategoryFilter WRITE setCategoryFilter NOTIFY categoryFilterChanged FINAL)
        Q_PROPERTY(bool hideOpened READ getHideOpened WRITE setHideOpened NOTIFY hideOpenedChanged FINAL)
        Q_PROPERTY(QStringList openedIds READ getOpenedIds WRITE setOpenedIds NOTIFY openedIdsChanged FINAL)

    public:

        explicit InstrumentFilterProxyModel(QObject* parent = nullptr);

        QString getSymbolFilter() const;
        Types::EnumHelpers::MarketType getCategoryFilter() const;
        bool getHideOpened() const;
        QStringList getOpenedIds() const;

        void setSymbolFilter(const QString &text);
        void setCategoryFilter(Types::EnumHelpers::MarketType category);
        void setHideOpened(bool v);
        void setOpenedIds(const QStringList& ids);

    signals:
        void symbolFilterChanged();
        void categoryFilterChanged();
        void hideOpenedChanged();
        void openedIdsChanged();

    protected:
        bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

    private:

        QString m_symbolFilter = "";
        Types::EnumHelpers::MarketType m_categoryFilter = Types::EnumHelpers::MarketType::Unknown;
        bool m_hideOpened;
        QStringList m_openedIds;

    };

}


