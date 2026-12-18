#ifndef TRADINGSTATE_HPP
#define TRADINGSTATE_HPP

#include <QObject>
#include "Tools/DataModels/IndicatorModel.hpp"

namespace Core
{

class TradingState : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QString indicatorsPath READ indicatorsPath CONSTANT FINAL)
    Q_PROPERTY(Core::Tools::IndicatorModel* indicatorModel READ indicatorModel NOTIFY indicatorModelChanged FINAL)

public:

    explicit TradingState(QObject* parent = nullptr);

    QString indicatorsPath() const { return m_indicatorsPath; }
    Tools::IndicatorModel* indicatorModel() const { return m_indicatorModel; }

    void setIndicators(Tools::Types::Indicators indicators);

private:

    QString m_indicatorsPath;
    Tools::IndicatorModel* m_indicatorModel;

signals:

    void indicatorModelChanged();

};

}

#endif // TRADINGSTATE_HPP
