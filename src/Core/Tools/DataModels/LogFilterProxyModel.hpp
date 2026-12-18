#pragma once
#include <QSortFilterProxyModel>
#include <qqmlregistration.h>

namespace Core::Tools {

class LogFilterProxyModel : public QSortFilterProxyModel {
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString level READ getLevel WRITE setLevel NOTIFY levelChanged FINAL)
    Q_PROPERTY(QString category READ getCategory WRITE setCategory NOTIFY categoryChanged FINAL)

public:

    explicit LogFilterProxyModel(QObject* parent = nullptr);

    QString getLevel() const;
    QString getCategory() const;

    void setLevel(const QString &text);
    void setCategory(const QString &text);

    Q_INVOKABLE QString levelAt(int row) const;
    Q_INVOKABLE QString categoryAt(int row) const;

    Q_INVOKABLE QString lineAt(int row) const;
    Q_INVOKABLE QString copyAll() const;

signals:
    void levelChanged();
    void categoryChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:

    QString m_level = "";
    QString m_category = "";
};

}

