#ifndef CONFIGURATIONMANAGER_HPP
#define CONFIGURATIONMANAGER_HPP
#include "Configuration.hpp"

#include <QObject>
#include <QQmlEngine>
#include <QStringList>
#include <QVariantList>
#include <expected>

namespace Core
{

class ConfigurationManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString startupError READ startupError NOTIFY startupErrorChanged FINAL)
    Q_PROPERTY(bool    hasStartupError READ hasStartupError NOTIFY startupErrorChanged FINAL)

    Q_PROPERTY(bool         autoConnection   READ autoConnection     WRITE setAutoConnection     NOTIFY autoConnectionChanged   FINAL)
    Q_PROPERTY(bool         enableTrades     READ enableTrades       WRITE setEnableTrades       NOTIFY enableTradesChanged     FINAL)
    Q_PROPERTY(bool         testnet          READ testnet            WRITE setTestnet            NOTIFY testnetChanged          FINAL)
    Q_PROPERTY(QString      activeApi        READ activeApi          WRITE setActiveApi          NOTIFY activeApiChanged        FINAL)
    Q_PROPERTY(QStringList  apiNames         READ apiNames                                       NOTIFY apisChanged             FINAL)

    Q_PROPERTY(int orderbookDepth    READ orderbookDepth    WRITE setOrderbookDepth    NOTIFY orderbookDepthChanged    FINAL)
    Q_PROPERTY(int klineHistoryLimit READ klineHistoryLimit WRITE setKlineHistoryLimit NOTIFY klineHistoryLimitChanged FINAL)
    Q_PROPERTY(int maxTradesInMemory READ maxTradesInMemory WRITE setMaxTradesInMemory NOTIFY maxTradesInMemoryChanged FINAL)
    Q_PROPERTY(int maxKlinesPerTf    READ maxKlinesPerTf    WRITE setMaxKlinesPerTf    NOTIFY maxKlinesPerTfChanged    FINAL)

    Q_PROPERTY(QString      currentInstrument        READ currentInstrument         WRITE setCurrentInstrument          NOTIFY currentInstrumentChanged    FINAL)
    Q_PROPERTY(QStringList  instruments              READ instruments               WRITE setInstruments                NOTIFY instrumentsChanged FINAL)
    Q_PROPERTY(bool         ignoreUnknownInstruments READ ignoreUnknownInstruments  WRITE setIgnoreUnknownInstruments   NOTIFY ignoreUnknownInstrumentsChanged FINAL)
    Q_PROPERTY(bool         ensureCurrentInstrument  READ ensureCurrentInstrument   WRITE setEnsureCurrentInstrument    NOTIFY ensureCurrentInstrumentChanged    FINAL)

public:

    // --- Singleton для QML ---
    static ConfigurationManager& instance();
    static ConfigurationManager* create(QQmlEngine*, QJSEngine*);

    static QString configPath();

    // --- Q_PROPERTY getters ---
    bool        autoConnection() const;
    bool        testnet()        const;
    bool        enableTrades()   const;
    QString     activeApi()      const;
    QStringList apiNames()       const;
    int         orderbookDepth() const;
    int         klineHistoryLimit() const;
    int         maxTradesInMemory() const;
    int         maxKlinesPerTf() const;
    QString     startupError() const;
    bool        hasStartupError() const;

    QString     currentInstrument() const;
    QStringList instruments() const;
    bool        ignoreUnknownInstruments() const;
    bool        ensureCurrentInstrument() const;

    // --- Q_PROPERTY setters ---
    void setAutoConnection(bool enabled);
    void setEnableTrades(bool enabled);
    void setTestnet(bool enabled);
    void setActiveApi(const QString& name);
    void setOrderbookDepth(int v);
    void setKlineHistoryLimit(int v);
    void setMaxTradesInMemory(int v);
    void setMaxKlinesPerTf(int v);

    void setCurrentInstrument(const QString& name);
    void setInstruments(const QStringList& list);
    void setIgnoreUnknownInstruments(bool e);
    void setEnsureCurrentInstrument(bool e);

    // --- Q_INVOKABLE для QML ---
    Q_INVOKABLE bool addApi(const QString& name, const QString& apiKey, const QString& secretKey);
    Q_INVOKABLE bool removeApi(const QString& name);
    Q_INVOKABLE QVariantMap api(const QString& name) const;
    Q_INVOKABLE bool reload();
    Q_INVOKABLE bool saveConfig();
    Q_INVOKABLE void clearStartupError();
    Q_INVOKABLE bool removeInstrument(const QString& name);
    Q_INVOKABLE bool addInstrument(const QString& name);

    const ConfigurationParams& data() const;
    std::expected<ConfigurationParams, QString> tryLoad();
    std::expected<void, QString> trySave();
    std::expected<void, QString> tryAddApi(const QString& name, const Api& api);
    std::expected<void, QString> tryRemoveApi(const QString& name);
    std::expected<void, QString> trySetActiveApi(const QString& name);

signals:

    void startupErrorChanged();

    void autoConnectionChanged();
    void testnetChanged();
    void enableTradesChanged();
    void activeApiChanged();
    void apisChanged();

    void orderbookDepthChanged();
    void klineHistoryLimitChanged();
    void maxTradesInMemoryChanged();
    void maxKlinesPerTfChanged();

    void currentInstrumentChanged();
    void instrumentsChanged();
    void ignoreUnknownInstrumentsChanged();
    void ensureCurrentInstrumentChanged();

    void errorOccurred(const QString& error);

private:

    static constexpr QLatin1StringView SupportedVersion{"dev-1.0.0"};
    static constexpr QLatin1StringView EngineObject{"Engine"};
    static constexpr QLatin1StringView AccountObject{"Account"};
    static constexpr QLatin1StringView MarketDataObject{"MarketData"};

    explicit ConfigurationManager(QObject* parent = nullptr);
    ConfigurationManager(const ConfigurationManager&) = delete;
    ConfigurationManager& operator=(const ConfigurationManager&) = delete;

    void applyDefaults();
    std::expected<EngineParams, QString>     readEngineObject(const QJsonObject& root);
    std::expected<AccountParams, QString>    readAccountObject(const QJsonObject& root);
    std::expected<MarketDataParams, QString> readMarketDataObject(const QJsonObject& root);

    void emitChanged(const ConfigurationParams& oldConfig, const ConfigurationParams& newConfig);

    template <typename T, typename Notify>
    constexpr bool assign(T& field, T value, Notify&& notify)
        noexcept(noexcept(field == value) &&
                 noexcept(std::forward<Notify>(notify)()))
    {
        if (field == value)
            return false;
        field = value;
        std::forward<Notify>(notify)();
        return true;
    }

    template <typename T, typename Notify>
    constexpr bool emitIfChanged(const T& oldValue, const T& newValue, Notify&& notify)
        noexcept(noexcept(oldValue != newValue) &&
                 noexcept(std::forward<Notify>(notify)()))
    {
        if (oldValue != newValue)
        {
            std::forward<Notify>(notify)();
            return true;
        }
        return false;
    }

    ConfigurationParams m_data;
    QString m_startupError;
};

}

#endif
