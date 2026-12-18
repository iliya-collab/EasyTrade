#include "PublicTradesModel.hpp"

namespace Core::Tools {

    int PublicTradesModel::rowCount(const QModelIndex &parent) const
    {
        return parent.isValid() ? 0 : int(m_trades.size());
    }

    QVariant PublicTradesModel::data(const QModelIndex &index, int role) const
    {

        if (!index.isValid() || index.row() >= m_trades.size())
            return QVariant();

        const auto& trade = m_trades.at(index.row());

        switch (role) {
            case TimeRole:
                return trade.m_tradeTime;
            case PriceRole:
                return trade.m_price.toDouble();
            case VolumeRole:
                return trade.m_volume.toDouble();
            case TurnoverRole:
                return trade.m_turnover.toDouble();
            case SideRole:
                return EnumHelpers::orderSideToString(trade.m_side);
            default:
                return QVariant();
        };

    }

    QHash<int, QByteArray> PublicTradesModel::roleNames() const
    {
        return {
            {TimeRole,      "tradeTime"},
            {PriceRole,     "tradePrice"},
            {VolumeRole,    "tradeVolume"},
            {TurnoverRole,  "tradeTurnover"},
            {SideRole,      "tradeSide"}
        };
    }

    void PublicTradesModel::addTrade(const PublicTradeInfo &item)
    {
        addTradeBatch({item});
    }

    void PublicTradesModel::addTradeBatch(const PublicTrades& items)
    {
        if (items.isEmpty())
            return;

        const int take = qMin(int(items.size()), m_maxTradesInMemory);

        beginInsertRows({}, 0, take - 1);
        for (int i = 0; i < take; ++i)
            m_trades.prepend(items[items.size() - take + i]);
        endInsertRows();

        clip();
    }

    void PublicTradesModel::setMaxTradesInMemory(int n)
    {
        m_maxTradesInMemory = n;
        clip();
    }

    void PublicTradesModel::clip()
    {
        const int excess = int(m_trades.size()) - m_maxTradesInMemory;
        if (excess <= 0)
            return;

        const int first = int(m_trades.size()) - excess;
        beginRemoveRows({}, first, m_trades.size() - 1);
        m_trades.remove(first, excess);
        endRemoveRows();
    }

}