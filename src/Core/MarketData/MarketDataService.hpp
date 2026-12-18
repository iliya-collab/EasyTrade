#pragma once
#include "MarketDataMediator.hpp"
#include "MarketDataState.hpp"
#include "Core/BaseService.hpp"

namespace Core
{

class MarketDataService : public BaseService {
    Q_OBJECT

private:

    MarketDataState* m_state;
    QPointer<MarketDataMediator> m_mediator;
    QSet<QString> m_pendingIds;
    QSet<int>     m_loadedMarkets;
    bool          m_configRead = false;

public:

    explicit MarketDataService(MarketDataState* state, MarketDataMediator* mediator, QObject *parent = nullptr);

    Q_INVOKABLE void run();
    Q_INVOKABLE void restart();
    Q_INVOKABLE void shutdown();

    Q_INVOKABLE void openInstrument(const InstrumentInfo& inst);                // ensure + subscribe
    Q_INVOKABLE void closeInstrument(const InstrumentInfo& inst);               // unsubscribe + remove
    Q_INVOKABLE void selectCurrentInstrument(const InstrumentInfo& inst);       // только m_state->setCurrent

    Q_INVOKABLE void loadInstruments(EnumHelpers::MarketType type);
    Q_INVOKABLE void loadKlines(const QVariantMap& params);
    Q_INVOKABLE void exportKlines(const QString& path,
                                  Tools::Exporter::ExportFormat format,
                                  const QVariantMap& opts,
                                  const QVariantMap& params);

    Q_INVOKABLE void exportTrades(const QString& path,
                                  Tools::Exporter::ExportFormat format,
                                  const QVariantMap& opts,
                                  const QVariantMap& params);

private slots:

    void onErrorOccurredWithId(const QString& id, const QString& error);
    void onStreamerStarted(const QString& id);
    void onStreamerStopped(const QString& id);
    void onErrorOccurred(const QString& error);

    // Открывает те инструменты, которые были указаны в конфиге
    void onInstrumentsLoaded(const Instruments& loaded);

};


}


