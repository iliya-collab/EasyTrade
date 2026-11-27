#include "AppCore.hpp"
#include "ThreadsPool.hpp"
#include "Config/ConfigurationManager.hpp"
#include "Tools/LogManager.hpp"
#include "Tools/Logging.hpp"
#include <QVariant>
#include <QList>
#include <QVariantList>

AppCore::AppCore(QObject* parent) : QObject(parent)
{
    try
    {
        initCore();
        runCore();
    }
    catch (const std::exception& e)
    {
        coreCrit() << e.what();
        throw;
    };
}

AppCore &AppCore::instance()
{
    static AppCore core;
    return core;
}

AppCore *AppCore::create(QQmlEngine *, QJSEngine *)
{
    auto* inst = &instance();
    QJSEngine::setObjectOwnership(inst, QJSEngine::CppOwnership);
    return inst;
}

void AppCore::initCore()
{
    initLogging();
    initMarketService();
    initAccountService();
}

void AppCore::runCore()
{
    readConfiguration();
    runMarketService();
    runAccountService();
}

void AppCore::initLogging()
{
    Core::Tools::LogManager::instance().setDebugEnabled(false);
    Core::Tools::LogManager::instance().setStdLogEnabled(false);
    Core::Tools::LogManager::instance().setLogFileEnabled(true);
    Core::Tools::LogManager::instance().setLogFile("app.log");
    m_logModel = new Core::Tools::LogModel(this);
}

void AppCore::initMarketService()
{
    auto& pool = Core::ThreadsPool::instance();
    pool.createThread("market-worker");
    pool.startThread("market-worker");

    m_marketMediator = new Core::MarketDataMediator();
    pool.moveWorkerToThread("market-worker", m_marketMediator);

    m_marketState = new Core::MarketDataState(this);
    m_marketService = new Core::MarketDataService(m_marketState, m_marketMediator, this);

    connect(m_marketService, &Core::MarketDataService::messageReceived,
            this, [](const QString& m) { marketInfo().noquote() << m; });
    connect(m_marketService, &Core::MarketDataService::warningOccurred,
            this, [](const QString& w) { marketWarn().noquote() << w; });
    connect(m_marketService, &Core::MarketDataService::errorOccurred,
            this, [](const QString& e) { marketCrit().noquote() << e; });
}

void AppCore::runMarketService()
{
    auto& pool = Core::ThreadsPool::instance();
    pool.runTask(m_marketMediator, [m = m_marketMediator, cfg = m_config] {
        m->init(cfg.testnet);
        m->loadInstruments(EnumHelpers::MarketType::Spot);
        m->loadInstruments(EnumHelpers::MarketType::Linear);
        if (cfg.autoConnection)
            m->runAllStreams();
    });
}

void AppCore::initAccountService()
{
    auto& pool = Core::ThreadsPool::instance();
    pool.createThread("account-worker");
    pool.startThread("account-worker");

    m_accountMediator = new Core::AccountMediator();
    pool.moveWorkerToThread("account-worker", m_accountMediator);

    m_accountState = new Core::AccountState(this);
    m_accountService = new Core::AccountService(m_accountState, m_accountMediator, this);

    connect(m_accountService, &Core::AccountService::messageReceived,
            this, [](const QString& m) { accountInfo().noquote() << m; });
    connect(m_accountService, &Core::AccountService::warningOccurred,
            this, [](const QString& w) { accountWarn().noquote() << w; });
    connect(m_accountService, &Core::AccountService::errorOccurred,
            this, [](const QString& e) { accountCrit().noquote() << e; });
}

void AppCore::runAccountService()
{
    auto& pool = Core::ThreadsPool::instance();
    pool.runTask(m_accountMediator, [m = m_accountMediator, cfg = m_config] {
        if (!cfg.apis.contains(cfg.activeApi))
            return;

        m->init(cfg.apis[cfg.activeApi], cfg.testnet);
        m->requestInfoAboutApi();
        m->requestWalletBalance();
        if (cfg.autoConnection)
            m->runStreamer();
    });
}

void AppCore::readConfiguration()
{
    coreInfo() << "---------- Reading Configuration ----------";

    auto& configManager = Core::ConfigurationManager::instance();
    coreInfo() << "Config file:" << configManager.configPath();

    auto res = configManager.tryLoad();
    if (!res.has_value())
    {
        qCritical(lcCore) << res.error();
        return;
    }

    m_config = res.value();
    if (!m_config.apis.contains(m_config.activeApi))
        coreWarn() << "Active API not found:" << m_config.activeApi;

    coreInfo() << "Network:" << (m_config.testnet ? "testnet" : "mainnet");
    coreInfo() << "Trading:" << (m_config.enableTrades ? "enable" : "disable");

    if (!m_config.enableTrades)
        coreWarn().noquote() << "Trading was disabled";

    coreInfo() << "-------------------------------------------";
}