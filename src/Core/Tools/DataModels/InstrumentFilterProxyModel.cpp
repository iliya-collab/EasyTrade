#include "InstrumentFilterProxyModel.hpp"
#include "InstrumentModel.hpp"

namespace Core::Tools {

    InstrumentFilterProxyModel::InstrumentFilterProxyModel(QObject *parent)
        : QSortFilterProxyModel(parent)
    {
        setDynamicSortFilter(true);
        setFilterCaseSensitivity(Qt::CaseInsensitive);
    }

    QString InstrumentFilterProxyModel::getSymbolFilter() const { return m_symbolFilter; }

    Types::EnumHelpers::MarketType InstrumentFilterProxyModel::getCategoryFilter() const
    {
        return m_categoryFilter;
    }

    bool InstrumentFilterProxyModel::getHideOpened() const
    {
        return m_hideOpened;
    }

    QStringList InstrumentFilterProxyModel::getOpenedIds() const
    {
        return m_openedIds;
    }

    void InstrumentFilterProxyModel::setSymbolFilter(const QString &text)
    {
        if (m_symbolFilter == text)
            return;

        m_symbolFilter = text;

        emit symbolFilterChanged();

        invalidateFilter();
    }

    void InstrumentFilterProxyModel::setCategoryFilter(Types::EnumHelpers::MarketType category)
    {
        if (m_categoryFilter == category)
            return;

        m_categoryFilter = category;

        emit categoryFilterChanged();

        invalidateFilter();
    }

    void InstrumentFilterProxyModel::setHideOpened(bool v)
    {
        if (m_hideOpened == v)
            return;
        m_hideOpened = v;
        emit hideOpenedChanged();
        invalidateFilter();
    }

    void InstrumentFilterProxyModel::setOpenedIds(const QStringList &ids)
    {
        if (m_openedIds == ids)
            return;
        m_openedIds = ids;
        if (m_hideOpened)
            invalidateFilter();
    }

    bool InstrumentFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
    {
        const auto *model = sourceModel();
        if (!model)
            return true;

        const QModelIndex idx = model->index(sourceRow, 0, sourceParent);

        if (m_hideOpened)
        {
            const auto inst = model->data(idx, InstrumentModel::InstrumentRole).value<InstrumentInfo>();
            if (m_openedIds.contains(inst.id()))
                return false;
        }

        if (!m_symbolFilter.isEmpty())
        {
            const QString symbol = model->data(idx, InstrumentModel::SymbolRole).toString();
            if (!symbol.contains(m_symbolFilter, Qt::CaseInsensitive))
                return false;
        }

        if (m_categoryFilter != EnumHelpers::MarketType::Unknown)
        {
            EnumHelpers::MarketType category = model->data(idx, InstrumentModel::CategoryRole).value<EnumHelpers::MarketType>();
            if (category != m_categoryFilter)
                return false;
        }

        return true;
    }

}

