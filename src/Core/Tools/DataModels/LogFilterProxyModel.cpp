#include "LogFilterProxyModel.hpp"
#include "LogModel.hpp"

Core::Tools::LogFilterProxyModel::LogFilterProxyModel(QObject *parent) : QSortFilterProxyModel(parent)
{
    setDynamicSortFilter(true);
    setFilterCaseSensitivity(Qt::CaseInsensitive);
}

QString Core::Tools::LogFilterProxyModel::getLevel() const
{
    return m_level;
}

QString Core::Tools::LogFilterProxyModel::getCategory() const
{
    return m_category;
}

void Core::Tools::LogFilterProxyModel::setLevel(const QString &text)
{
    if (m_level == text)
        return;

    m_level = text;

    emit levelChanged();

    invalidate();
}

void Core::Tools::LogFilterProxyModel::setCategory(const QString &text)
{
    if (m_category == text)
        return;

    m_category = text;

    emit categoryChanged();

    invalidate();
}

bool Core::Tools::LogFilterProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (m_level.isEmpty() && m_category.isEmpty())
        return true;

    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);

    if (!m_level.isEmpty()) {
        const QString level = sourceModel()->data(idx, LogModel::LevelRole).toString();
        if (!level.contains(m_level, Qt::CaseInsensitive))
            return false;
    }

    if (!m_category.isEmpty()) {
        const QString category = sourceModel()->data(idx, LogModel::CategoryRole).toString();
        if (!category.contains(m_category, Qt::CaseInsensitive))
            return false;
    }

    return true;
}

QString Core::Tools::LogFilterProxyModel::lineAt(int row) const
{
    const QModelIndex idx = index(row, 0);
    return QLatin1String("[%1] %2: %3").arg(
        data(idx, LogModel::TimeRole).toString(),
        data(idx, LogModel::CategoryRole).toString(),
        data(idx, LogModel::MessageRole).toString());
}

QString Core::Tools::LogFilterProxyModel::levelAt(int row) const
{
    return data(index(row, 0), LogModel::LevelRole).toString();
}

QString Core::Tools::LogFilterProxyModel::categoryAt(int row) const
{
    return data(index(row, 0), LogModel::CategoryRole).toString();
}

QString Core::Tools::LogFilterProxyModel::copyAll() const
{
    QStringList lines;
    lines.reserve(rowCount());
    for (int i = 0; i < rowCount(); ++i)
        lines << lineAt(i);
    return lines.join(QLatin1Char('\n'));
}
