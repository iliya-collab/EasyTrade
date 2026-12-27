#include "IndicatorModel.hpp"

Core::Tools::IndicatorModel::IndicatorModel(QObject *parent)
    : QAbstractListModel(parent) {}

int Core::Tools::IndicatorModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_indicators.size();
}

QVariant Core::Tools::IndicatorModel::data(const QModelIndex &idx, int role) const
{
    if (!idx.isValid() || idx.row() >= m_indicators.size())
        return {};

    const Types::IndicatorInfo& ind = m_indicators[idx.row()];

    switch (role)
    {
    case PathRole:    return ind.path;
    case MetaRole:    return ind.metaMap();
    case DisplayConfigRole: return ind.displayMap();
    }

    return {};
}

QHash<int, QByteArray> Core::Tools::IndicatorModel::roleNames() const
{
    return {
        {PathRole, "path"},
        {MetaRole, "meta"},
        {DisplayConfigRole, "display"}
    };
}

void Core::Tools::IndicatorModel::setIndicators(Types::Indicators indicators)
{
    beginResetModel();
    m_indicators = std::move(indicators);
    endResetModel();
}

QVariantMap Core::Tools::IndicatorModel::get(int index) const
{
    if (index < 0 || index >= m_indicators.size())
        return {};
    const auto& ind = m_indicators.at(index);
    return {
        {"path",    ind.path},
        {"meta",    ind.metaMap()},
        {"display", ind.displayMap()}
    };
}
