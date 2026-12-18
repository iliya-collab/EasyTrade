#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QJsonObject>
#include <QJsonDocument>
#include <QStandardPaths>
#include <QVariantMap>
#include "SecretStorage.hpp"
#include "ConfigurationManager.hpp"

namespace Core
{

void ConfigurationManager::applyDefaults()
{
    m_data = {};
    m_data.account.activeApi = QStringLiteral("default");
    m_data.account.apis[QStringLiteral("default")] = Api{};
}

std::expected<EngineParams, QString> ConfigurationManager::readEngineObject(const QJsonObject& root)
{
    EngineParams p;
    const QJsonObject engineObj = root.value(EngineObject).toObject();

    p.autoConnection = engineObj.value("AutoConnection").toBool(p.autoConnection);
    p.testnet        = engineObj.value("Testnet").toBool(p.testnet);
    p.enableTrades   = engineObj.value("EnableTrades").toBool(p.enableTrades);

    p.currentInstrument = engineObj.value("CurrentInstrument").toString(p.currentInstrument);
    p.ignoreUnknownInstruments = engineObj.value("IgnoreUnknownInstruments").toBool(p.ignoreUnknownInstruments);
    p.ensureCurrentInstrument = engineObj.value("EnsureCurrentInstrument").toBool(p.ensureCurrentInstrument);

    p.instruments.clear();
    const QJsonArray arr =  engineObj.value("Instruments").toArray();
    for (auto it = arr.begin(); it != arr.end(); ++it)
    {
        if (!it->isString())
            continue;

        const QString inst = it->toString();
        p.instruments.insert(inst);
    }

    return p;
}

std::expected<AccountParams, QString> ConfigurationManager::readAccountObject(const QJsonObject &root)
{
    AccountParams p;
    const QJsonObject accountObj = root.value(AccountObject).toObject();

    if (!accountObj.contains("ActiveAPI"))
        return std::unexpected("There is no active API in the configuration");

    p.activeApi = accountObj.value("ActiveAPI").toString();

    const QJsonObject apisObj = accountObj.value("APIs").toObject();
    p.apis.clear();
    for (auto it = apisObj.begin(); it != apisObj.end(); ++it)
    {
        const QString name = it.key();
        Api api;
        api.apiKey      = SecretStorage::readSecret(SecretStorage::apiKeyKey(name));
        api.secretKey   = SecretStorage::readSecret(SecretStorage::secretKeyKey(name));
        p.apis[name]    = api;
    }

    if (!p.apis.contains(p.activeApi))
        return std::unexpected("There are no active APIs in the API list within the configuration");

    return p;
}

std::expected<MarketDataParams, QString> ConfigurationManager::readMarketDataObject(const QJsonObject& root)
{
    MarketDataParams p;
    const QJsonObject obj = root.value(MarketDataObject).toObject();

    p.klineHistoryLimit = obj.value("KlineHistoryLimit").toInt(p.klineHistoryLimit);
    p.maxKlinesPerTf    = obj.value("MaxKlinesPerTf").toInt(p.maxKlinesPerTf);
    p.maxTradesInMemory = obj.value("MaxTradesInMemory").toInt(p.maxTradesInMemory);
    p.orderbookDepth    = obj.value("OrderbookDepth").toInt(p.orderbookDepth);

    return p.sanitized();
}

void ConfigurationManager::emitChanged(const ConfigurationParams &oldConfig, const ConfigurationParams &newConfig)
{
    emitIfChanged(oldConfig.engine.autoConnection, newConfig.engine.autoConnection, [this]{ emit autoConnectionChanged(); });
    emitIfChanged(oldConfig.engine.testnet,        newConfig.engine.testnet,        [this]{ emit testnetChanged(); });
    emitIfChanged(oldConfig.engine.enableTrades,   newConfig.engine.enableTrades,   [this]{ emit enableTradesChanged(); });


    emitIfChanged(oldConfig.account.activeApi, newConfig.account.activeApi, [this]{ emit activeApiChanged(); });
    emitIfChanged(oldConfig.account.apis,      newConfig.account.apis,      [this]{ emit apisChanged(); });

    emitIfChanged(oldConfig.marketData.orderbookDepth,    newConfig.marketData.orderbookDepth,    [this]{ emit orderbookDepthChanged(); });
    emitIfChanged(oldConfig.marketData.maxTradesInMemory, newConfig.marketData.maxTradesInMemory, [this]{ emit maxTradesInMemoryChanged(); });
    emitIfChanged(oldConfig.marketData.klineHistoryLimit, newConfig.marketData.klineHistoryLimit, [this]{ emit klineHistoryLimitChanged(); });
    emitIfChanged(oldConfig.marketData.maxKlinesPerTf,    newConfig.marketData.maxKlinesPerTf,    [this]{ emit maxKlinesPerTfChanged(); });
}

// ==================================   Singleton  ==================================

ConfigurationManager& ConfigurationManager::instance()
{
    static ConfigurationManager s;
    return s;
}

ConfigurationManager* ConfigurationManager::create(QQmlEngine*, QJSEngine*)
{
    auto* inst = &instance();
    QJSEngine::setObjectOwnership(inst, QJSEngine::CppOwnership);
    return inst;

}

QString ConfigurationManager::configPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
        + QStringLiteral("/configuration.json");
}

ConfigurationManager::ConfigurationManager(QObject* parent)
    : QObject(parent)
{
    if (!QFile::exists(configPath()))
    {
        applyDefaults();
        auto res = trySave();
        if (!res)
            m_startupError = tr("Failed to create default config: %1").arg(res.error());
        return;
    }

    auto res = tryLoad();
    if (!res)
    {
        const QString bak = configPath() + QStringLiteral(".bak");
        QFile::remove(bak);
        QFile::rename(configPath(), bak);

        applyDefaults();
        auto saved = trySave();
        if (!saved)
        {
            m_startupError = tr("Failed to create default config: %1").arg(saved.error());
            return;
        }
        m_startupError = tr("Config is corrupted:\n%1.\nDefaults restored, old file saved as %2")
                             .arg(res.error(), bak);
    }
}

// ==================================   Load  ==================================

std::expected<ConfigurationParams, QString> ConfigurationManager::tryLoad()
{
    QFile file(configPath());
    if (!file.open(QIODevice::ReadOnly))
        return std::unexpected(file.errorString());

    const QByteArray fileData = file.readAll();
    file.close();

    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(fileData, &parseError);
    if (parseError.error != QJsonParseError::NoError)
        return std::unexpected(parseError.errorString());

    const QJsonObject root = doc.object();

    // Проверка версии
    QString version = root.value("Version").toString(SupportedVersion);
    if (version != SupportedVersion)
        return std::unexpected(QLatin1String("You use configuration file with unsupported version.\nCurrent version: \'%1\'\nSupported version: \'%2\'")
                                   .arg(version, SupportedVersion));

    ConfigurationParams p;

    // Чтение EngineObject
    if (!root.contains(EngineObject))
        return std::unexpected(QLatin1String("The configuration file must contain an object \'%1\'").arg(EngineObject));

    {
        auto res = readEngineObject(root);
        if (!res)
            return std::unexpected(res.error());
        p.engine = res.value();
    }

    // Чтение MarketDataObject
    if (!root.contains(MarketDataObject))
        return std::unexpected(QLatin1String("The configuration file must contain an object \'%1\'").arg(MarketDataObject));

    {
        auto res = readMarketDataObject(root);
        if (!res)
            return std::unexpected(res.error());
        p.marketData = res.value();
    }

    // Чтение AccountObject
    if (!root.contains(AccountObject))
        return std::unexpected(QLatin1String("The configuration file must contain an object \'%1\'").arg(AccountObject));

    {
        auto res = readAccountObject(root);
        if (!res)
            return std::unexpected(res.error());
        p.account = res.value();
    }

    const ConfigurationParams& old = std::exchange(m_data, std::move(p));
    emitChanged(old, m_data);

    return m_data;
}

// ==================================   Save  ==================================

std::expected<void, QString> ConfigurationManager::trySave()
{
    const QString dir = QFileInfo(configPath()).absolutePath();
    QDir().mkpath(dir);

    QSaveFile file(configPath());
    if (!file.open(QIODevice::WriteOnly))
        return std::unexpected(file.errorString());

    QJsonObject root;

    // Запись версии
    root["Version"] = SupportedVersion;

    // Запись EngineObject
    QJsonObject engineObj;

    engineObj["AutoConnection"] = m_data.engine.autoConnection;
    engineObj["Testnet"]        = m_data.engine.testnet;
    engineObj["EnableTrades"]   = m_data.engine.enableTrades;
    engineObj["CurrentInstrument"] = m_data.engine.currentInstrument;
    engineObj["IgnoreUnknownInstruments"] = m_data.engine.ignoreUnknownInstruments;
    engineObj["EnsureCurrentInstrument"] = m_data.engine.ensureCurrentInstrument;

    QJsonArray arrInstruments;
    for (const auto& inst : std::as_const(m_data.engine.instruments))
        arrInstruments.append(inst);

    engineObj["Instruments"] = arrInstruments;

    // Запись AccountObject
    QJsonObject accountObj;

    accountObj["ActiveAPI"]      = m_data.account.activeApi;

    QJsonObject apisObj;
    for (auto it = m_data.account.apis.begin(); it != m_data.account.apis.end(); ++it)
    {
        const QString name = it.key();
        const Api& api = it.value();

        if (!SecretStorage::writeSecret(SecretStorage::apiKeyKey(name), api.apiKey))
            return std::unexpected(QStringLiteral("Failed to write API key '%1'").arg(name));
        if (!SecretStorage::writeSecret(SecretStorage::secretKeyKey(name), api.secretKey))
            return std::unexpected(QStringLiteral("Failed to write secret key '%1'").arg(name));

        apisObj[name] = QJsonObject{};
    }
    accountObj["APIs"] = apisObj;

    // Запись MarketDataObject
    QJsonObject marketDataObj;

    marketDataObj["KlineHistoryLimit"]  = m_data.marketData.klineHistoryLimit;
    marketDataObj["MaxKlinesPerTf"]     = m_data.marketData.maxKlinesPerTf;
    marketDataObj["MaxTradesInMemory"]  = m_data.marketData.maxTradesInMemory;
    marketDataObj["OrderbookDepth"]     = m_data.marketData.orderbookDepth;

    root[EngineObject]     = engineObj;
    root[AccountObject]    = accountObj;
    root[MarketDataObject] = marketDataObj;

    const QJsonDocument doc(root);
    if (file.write(doc.toJson(QJsonDocument::Indented)) < 0)
        return std::unexpected(file.errorString());
    if (!file.commit())
        return std::unexpected(file.errorString());
    return {};
}

const ConfigurationParams &ConfigurationManager::data() const { return m_data; }

// ==================================   Q_INVOKABLE  ==================================

bool ConfigurationManager::reload()
{
    auto res = tryLoad();
    if (!res.has_value())
    {
        emit errorOccurred(res.error());
        return false;
    }
    return true;
}

bool ConfigurationManager::saveConfig()
{
    auto res = trySave();
    if (!res.has_value())
    {
        emit errorOccurred(res.error());
        return false;
    }
    return true;
}

void ConfigurationManager::clearStartupError()
{
    if (m_startupError.isEmpty())
        return;
    m_startupError.clear();
    emit startupErrorChanged();
}

bool ConfigurationManager::removeInstrument(const QString& name)
{
    if (!m_data.engine.instruments.contains(name))
        return false;

    m_data.engine.instruments.remove(name);
    emit instrumentsChanged();
    return true;
}

bool ConfigurationManager::addInstrument(const QString &name)
{
    if (m_data.engine.instruments.contains(name))
        return false;

    m_data.engine.instruments.insert(name);
    emit instrumentsChanged();
    return true;
}

bool ConfigurationManager::addApi(const QString& name,
                                  const QString& apiKey,
                                  const QString& secretKey)
{
    auto res = tryAddApi(name, Api{ apiKey, secretKey });
    if (!res.has_value())
    {
        emit errorOccurred(res.error());
        return false;
    }
    return true;
}

bool ConfigurationManager::removeApi(const QString& name)
{
    auto res = tryRemoveApi(name);
    if (!res.has_value()) {
        emit errorOccurred(res.error());
        return false;
    }
    emit apisChanged();
    return true;
}

QVariantMap ConfigurationManager::api(const QString& name) const
{
    QVariantMap m;
    if (!m_data.account.apis.contains(name))
        return m;

    const Api& a = m_data.account.apis.value(name);
    m["apiKey"]    = a.apiKey.left(4) + "..." + a.apiKey.right(4);
    m["secretKey"] = "...";
    return m;
}

// ==================================   C++ API  ==================================

std::expected<void, QString> ConfigurationManager::tryAddApi(const QString& name, const Api& api)
{
    if (m_data.account.apis.contains(name))
        return std::unexpected(QStringLiteral("Such a key exists"));

    if (!SecretStorage::writeSecret(SecretStorage::apiKeyKey(name), api.apiKey))
        return std::unexpected(QStringLiteral("Failed to write API key to keychain"));
    if (!SecretStorage::writeSecret(SecretStorage::secretKeyKey(name), api.secretKey))
        return std::unexpected(QStringLiteral("Failed to write secret key to keychain"));

    m_data.account.apis[name] = api;
    emit apisChanged();
    return {};
}

std::expected<void, QString> ConfigurationManager::tryRemoveApi(const QString& name)
{
    if (name == m_data.account.activeApi)
        return std::unexpected(QStringLiteral("Can not delete an active key"));
    if (!m_data.account.apis.contains(name))
        return std::unexpected(QStringLiteral("Such a key does not exist"));

    SecretStorage::deleteSecret(SecretStorage::apiKeyKey(name));
    SecretStorage::deleteSecret(SecretStorage::secretKeyKey(name));
    m_data.account.apis.remove(name);

    emit apisChanged();
    return {};
}

std::expected<void, QString> ConfigurationManager::trySetActiveApi(const QString& name)
{
    if (!m_data.account.apis.contains(name))
        return std::unexpected(QStringLiteral("Such a key does not exist"));

    if (m_data.account.activeApi == name)
        return {};

    m_data.account.activeApi = name;
    emit activeApiChanged();
    return {};
}

// ==================================   Q_PROPERTY  ==================================

bool ConfigurationManager::autoConnection() const { return m_data.engine.autoConnection; }

bool ConfigurationManager::testnet() const { return m_data.engine.testnet; }

bool ConfigurationManager::enableTrades() const { return m_data.engine.enableTrades; }

QString ConfigurationManager::activeApi() const { return m_data.account.activeApi; }

QStringList ConfigurationManager::apiNames() const { return m_data.account.apis.keys(); }

void ConfigurationManager::setAutoConnection(bool enabled)
{
    assign(m_data.engine.autoConnection, enabled, [this]{ emit autoConnectionChanged(); });
}

void ConfigurationManager::setEnableTrades(bool enabled)
{
    assign(m_data.engine.enableTrades, enabled, [this]{ emit enableTradesChanged(); });
}

void ConfigurationManager::setTestnet(bool enabled)
{
    assign(m_data.engine.testnet, enabled, [this]{ emit testnetChanged(); });
}

void ConfigurationManager::setActiveApi(const QString& name)
{
    auto res = trySetActiveApi(name);
    if (!res.has_value())
        emit errorOccurred(res.error());
}

int ConfigurationManager::orderbookDepth()    const { return m_data.marketData.orderbookDepth; }

int ConfigurationManager::klineHistoryLimit() const { return m_data.marketData.klineHistoryLimit; }

int ConfigurationManager::maxTradesInMemory() const { return m_data.marketData.maxTradesInMemory; }

int ConfigurationManager::maxKlinesPerTf()    const { return m_data.marketData.maxKlinesPerTf; }

QString ConfigurationManager::startupError() const { return m_startupError; }

bool ConfigurationManager::hasStartupError() const { return !m_startupError.isEmpty(); }

QString ConfigurationManager::currentInstrument() const { return m_data.engine.currentInstrument; }

QStringList ConfigurationManager::instruments() const { return m_data.engine.instruments.values(); }

bool ConfigurationManager::ignoreUnknownInstruments() const { return m_data.engine.ignoreUnknownInstruments; }

bool ConfigurationManager::ensureCurrentInstrument() const { return m_data.engine.ensureCurrentInstrument; }

void ConfigurationManager::setOrderbookDepth(int v)
{
    v = clampOrderbookDepth(v);
    assign(m_data.marketData.orderbookDepth, v, [this]{ emit orderbookDepthChanged(); });
}

void ConfigurationManager::setKlineHistoryLimit(int v)
{
    v = clampKlineHistoryLimit(v);
    assign(m_data.marketData.klineHistoryLimit, v, [this]{ emit klineHistoryLimitChanged(); });
}

void ConfigurationManager::setMaxTradesInMemory(int v)
{
    v = clampMaxTrades(v);
    assign(m_data.marketData.maxTradesInMemory, v, [this]{ emit maxTradesInMemoryChanged(); });
}

void ConfigurationManager::setMaxKlinesPerTf(int v)
{
    v = clampMaxKlinesPerTf(v);
    assign(m_data.marketData.maxKlinesPerTf, v, [this]{ emit maxKlinesPerTfChanged(); });
}

void ConfigurationManager::setCurrentInstrument(const QString &name)
{
    assign(m_data.engine.currentInstrument, name, [this]{ emit currentInstrumentChanged(); });
}

void ConfigurationManager::setInstruments(const QStringList &list)
{
    auto srcList = m_data.engine.instruments.values();
    assign(srcList, list, [this]{ emit instrumentsChanged(); });
}

void ConfigurationManager::setIgnoreUnknownInstruments(bool e)
{
    assign(m_data.engine.ignoreUnknownInstruments, e, [this]{ emit ignoreUnknownInstrumentsChanged(); });
}

void ConfigurationManager::setEnsureCurrentInstrument(bool e)
{
    assign(m_data.engine.ensureCurrentInstrument, e, [this]{ emit ensureCurrentInstrumentChanged(); });
}

} // namespace Core