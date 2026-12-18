#pragma once
#include "Tools/DataModels/InstrumentModel.hpp"
#include "InstrumentData.hpp"
#include <QObject>

namespace Core {

    class MarketDataState : public QObject
    {
        Q_OBJECT

        // Readonly свойства
        Q_PROPERTY(InstrumentData*  current                 READ current                    NOTIFY currentChanged                   FINAL)
        Q_PROPERTY(InstrumentModel* availableInstruments    READ getAvailableInstruments    NOTIFY availableInstrumentsChanged      FINAL)
        Q_PROPERTY(InstrumentModel* openedInstruments       READ getOpenedInstruments       NOTIFY openedInstrumentsChanged         FINAL)
        Q_PROPERTY(QStringList      openedKeys              READ openedKeysList             NOTIFY openedInstrumentsChanged         FINAL)
        Q_PROPERTY(qint64           pingMs                  READ getPingMs                  NOTIFY pingMsChanged                    FINAL)

    private:

        InstrumentData* find(Eh::MarketType m, const QString& symbol) const;
        InstrumentData* ensure(const InstrumentInfo& info);
        void remove(const QString& key);

        // Данные инструмета(ов)
        QHash<QString, InstrumentData*> m_data;
        InstrumentData* m_current = nullptr;
        InstrumentData* m_empty = nullptr;
        // Прочее
        // Все доступные инструменты (в том числе и открытые)
        std::shared_ptr<Tools::InstrumentModel> m_availableInstruments{};
        // ТОЛЬКО открытые инструменты
        std::shared_ptr<Tools::InstrumentModel> m_openedInstruments{};
        QSet<QString> m_openedKeys{};
        qint64 m_pingMs = 0;

    public:

        explicit MarketDataState(QObject *parent = nullptr);

        InstrumentData* current() const;

        void openInstrument(const InstrumentInfo& info);
        void closeInstrument(const InstrumentInfo& info);
        void setCurrent(const InstrumentInfo& info);
        void resetCurrent();
        Instruments collectOpened() const;
        Q_INVOKABLE bool isOpened(const InstrumentInfo& info) const;
        Q_INVOKABLE InstrumentData* instrument(const InstrumentInfo& info) const;

        // Методы обновления
        void updateTicker(const TickerInfo&);
        void snapshotOrderbook(const OrderbookInfo&);
        void deltaUpdateOrderbook(const OrderbookInfo&);
        void updateKline(const KlineInfo&);
        void addHistoricalKlines(const Klines&);
        void updateTrades(const PublicTrades&);

        void uploadInstruments(const Instruments& instruments);
        void updatePingMs(const QString& id, qint64 pingMs);

        // READ-методы
        QStringList openedKeysList() const;
        InstrumentModel* getAvailableInstruments() const;
        InstrumentModel* getOpenedInstruments() const;
        qint64 getPingMs() const;

    signals:

        void instrumentsLoaded(const Instruments& instruments);
        // Вызывается при смене текущего инструента
        void currentChanged(const InstrumentInfo& info);
        // Вызывается после того, как инстрменты загрузились из сети
        void availableInstrumentsChanged();
        // Вызывается при изменении открытых инструментов
        void openedInstrumentsChanged();
        // Вызывается для того иструмента, который был открыт
        void instrumentOpened(const InstrumentInfo& info);
        // Вызывается для того иструмента, который был закрыт
        void instrumentClosed(const InstrumentInfo& info);
        void pingMsChanged();

    };

}
