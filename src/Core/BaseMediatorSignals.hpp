#ifndef BASEMEDIATORSIGNALS_HPP
#define BASEMEDIATORSIGNALS_HPP
#include <QObject>

namespace Core {

class BaseMediatorSignals : public QObject
{
    Q_OBJECT
public:

    explicit BaseMediatorSignals(QObject* parent = nullptr)
        : QObject(parent) {};
    virtual ~BaseMediatorSignals() = default;

signals:

    void errorOccurredWithId(const QString& id, const QString& error);
    void errorOccurred(const QString& error);
    void messageSent(const QString& msg);


};

}

#endif // BASEMEDIATORSIGNALS_HPP
