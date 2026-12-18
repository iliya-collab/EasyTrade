#ifndef BASESERVICESIGNALS_HPP
#define BASESERVICESIGNALS_HPP
#include <QObject>

namespace Core
{

class BaseServiceSignals : public QObject
{
    Q_OBJECT

public:

    explicit BaseServiceSignals(QObject *parent = nullptr)
        : QObject(parent) {};

    virtual ~BaseServiceSignals() = default;

signals:

    // Уведомляет об ошибке
    void errorOccurred(const QString& error);
    // Уведомляет об предупреждении
    void warningOccurred(const QString& warning);

    void messageReceived(const QString& msg);

};

}

#endif // BASESERVICESIGNALS_HPP
