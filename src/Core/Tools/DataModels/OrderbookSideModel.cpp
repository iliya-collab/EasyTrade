#include <algorithm>
#include <limits>
#include "OrderbookSideModel.hpp"

namespace Core::Tools {

namespace {

const QList<int> kRawRoles { OrderbookSideModel::PriceRole,
                           OrderbookSideModel::VolumeRole,
                           OrderbookSideModel::TurnoverRole };
const QList<int> kCumRoles { OrderbookSideModel::TotalVolumeRole,
                           OrderbookSideModel::TotalTurnoverRole,
                           OrderbookSideModel::AvgPriceRole };
}

OrderbookSideModel::OrderbookSideModel(QObject *parent)
    : QAbstractListModel(parent), m_side(Bid) {}

OrderbookSideModel::OrderbookSideModel(Side side, QObject *parent)
    : QAbstractListModel(parent), m_side(side) {}

int OrderbookSideModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : visibleCount();
}

QVariant OrderbookSideModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= visibleCount())
        return QVariant();

    const auto &level = m_orderbook.at(index.row());

    switch (role) {
        case PriceRole:
            return level.price;
        case VolumeRole:
            return level.volume;
        case TurnoverRole:
            return level.turnover;
        case TotalVolumeRole:
            return level.totalVolume;
        case TotalTurnoverRole:
            return level.totalTurnover;
        case AvgPriceRole:
            return level.avgPrice;
        default:
            return QVariant();
    }
}

QHash<int, QByteArray> OrderbookSideModel::roleNames() const
{
    QHash<int, QByteArray> roles;

    roles[PriceRole]            = "price";
    roles[VolumeRole]           = "volume";
    roles[TurnoverRole]         = "turnover";
    roles[TotalVolumeRole]      = "totalVolume";
    roles[TotalTurnoverRole]    = "totalTurnover";
    roles[AvgPriceRole]         = "avgPrice";

    return roles;
}

void OrderbookSideModel::setSide(Side side)
{
    if (m_side == side)
        return;

    m_side = side;
    clear();

    emit sideChanged();
}

void OrderbookSideModel::snapshot(const QMap<QString, QString> &data)
{
    BookLevels levels;
    levels.reserve(data.size());

    for (auto it = data.cbegin(); it != data.cend(); ++it)
    {
        BookLevel l;
        l.price = it.key().toDouble();
        l.volume = it.value().toDouble();
        if (isVolumeLiquidation(l.volume))
            continue;
        l.turnover = l.price * l.volume;
        levels.push_back(l);
    }

    std::sort(levels.begin(), levels.end(),
              [this](const BookLevel& a, const BookLevel& b) { return before(a.price, b.price); });

    beginResetModel();
    m_orderbook = std::move(levels);
    recalcCumulative(m_orderbook, 0);
    endResetModel();

    updateStats();
}

void OrderbookSideModel::deltaUpdate(const QMap<QString, QString>& data)
{
    BookLevels next = m_orderbook;
    int minChanged = std::numeric_limits<int>::max();

    for (auto it = data.constBegin(); it != data.constEnd(); ++it)
    {
        const double price  = it.key().toDouble();
        const double volume = it.value().toDouble();

        const int pos = findBookLevel(next, price);
        const bool exists = pos < next.size() && next[pos].price == price;

        if (exists && isVolumeLiquidation(volume))
        {
            next.removeAt(pos);
            minChanged = std::min(minChanged, pos);
        }
        else if (exists)
        {
            auto& l = next[pos];
            if (l.volume == volume)
                continue;
            l.volume   = volume;
            l.turnover = price * volume;
            minChanged = std::min(minChanged, pos);
        }
        else if (volume > 0)
        {
            BookLevel l;
            l.price = price; l.volume = volume; l.turnover = price * volume;
            next.insert(pos, l);
            minChanged = std::min(minChanged, pos);
        }
    }

    if (minChanged == std::numeric_limits<int>::max())
        return;

    recalcCumulative(next, minChanged);

    const int oldN = visibleCount();
    const int newN = qMin(int(next.size()), m_maxDepth);

    if (newN > oldN)
    {
        beginInsertRows({}, oldN, newN - 1);
        m_orderbook = std::move(next);
        endInsertRows();
    }
    else if (newN < oldN)
    {
        beginRemoveRows({}, newN, oldN - 1);
        m_orderbook = std::move(next);
        endRemoveRows();
    }
    else
    {
        m_orderbook = std::move(next);
    }

    const int last = qMin(oldN, newN) - 1;
    if (minChanged <= last)
        emit dataChanged(index(minChanged), index(last));

    updateStats();
}

void OrderbookSideModel::setMaxDepth(int depth)
{
    depth = qMax(1, depth);
    if (m_maxDepth == depth)
        return;

    const int oldN = visibleCount();
    const int newN = qMin(int(m_orderbook.size()), depth);

    if (newN < oldN)
    {
        beginRemoveRows({}, newN, oldN - 1);
        m_maxDepth = depth;
        endRemoveRows();
    }
    else if (newN > oldN)
    {
        beginInsertRows({}, oldN, newN - 1);
        m_maxDepth = depth;
        endInsertRows();
    }
    else
        m_maxDepth = depth;

    updateStats();
}

QVariantMap OrderbookSideModel::get(int index) const
{
    QVariantMap res;

    if (index < 0 || index >= visibleCount())
        return res;

    auto item = m_orderbook[index];

    res["price"] = item.price;
    res["volume"] = item.volume;
    res["turnover"] = item.turnover;
    res["totalVolume"] = item.totalVolume;
    res["totalTurnover"] = item.totalTurnover;
    res["avgPrice"] = item.avgPrice;

    return res;
}

bool OrderbookSideModel::before(double a, double b) const
{
    return m_side == Bid ? a > b : a < b;
}

bool OrderbookSideModel::isVolumeLiquidation(double v) const
{
    return qFuzzyIsNull(v) && v <= 0;
}

int OrderbookSideModel::visibleCount() const
{
    return qMin(static_cast<int>(m_orderbook.size()),
                m_maxDepth);
}

int OrderbookSideModel::findBookLevel(const BookLevels& book, double p) const
{
    auto it = std::lower_bound(book.cbegin(), book.cend(), p,
        [this](const BookLevel& lvl, double price) {
            return before(lvl.price, price);
        });

    return static_cast<int>(it - book.cbegin());
}

void OrderbookSideModel::recalcCumulative(BookLevels& book, int from)
{
    from = qMin(from, book.size());
    double tv = 0, tt = 0;

    if (from > 0)
    {
        tv = book[from - 1].totalVolume;
        tt = book[from - 1].totalTurnover;
    }

    for (int i = from; i < book.size(); i++)
    {
        auto& l = book[i];
        tv += l.volume;
        tt += l.turnover;

        l.totalVolume = tv;
        l.totalTurnover = tt;
        l.avgPrice = tv > 0 ? tt / tv : 0;
    }
}

void OrderbookSideModel::updateStats()
{
    const int n = visibleCount();
    double maxVol = 0;
    for (int i = 0; i < n; ++i)
        maxVol = std::max(maxVol, m_orderbook[i].volume);

    const double tv = n ? m_orderbook[n - 1].totalVolume   : 0.0;
    const double tt = n ? m_orderbook[n - 1].totalTurnover : 0.0;

    if (m_count != n)
    {
        m_count = n;
        emit countChanged();
    }
    if (m_maxVolume != maxVol)
    {
        m_maxVolume = maxVol;
        emit maxVolumeChanged();
    }
    if (m_totalVolume != tv)
    {
        m_totalVolume = tv;
        emit totalVolumeChanged();
    }
    if (m_totalTurnover != tt)
    {
        m_totalTurnover = tt;
        emit totalTurnoverChanged();
    }
}

void OrderbookSideModel::clear()
{
    beginResetModel();
    m_orderbook.clear();
    m_count = 0;
    m_maxVolume = 0;
    m_totalVolume = 0;
    m_totalTurnover = 0;
    endResetModel();
    emit countChanged();
    emit maxVolumeChanged();
    emit totalVolumeChanged();
    emit totalTurnoverChanged();
}

}