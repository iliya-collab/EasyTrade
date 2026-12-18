#include "AppCore.hpp"
#include "ThreadsPool.hpp"
#include "Config/ConfigurationManager.hpp"
#include "MarketData/MarketDataInfoInstance.hpp"
#include "AccountData/AccountDataInfoInstance.hpp"
#include "Tools/LogManager.hpp"
#include "Tools/Logging.hpp"
#include "Trading/LuaIndicators/IndicatorManager.hpp"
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
    readConfiguration();
    initMarketService();
    initAccountService();
    initTradingService();
}

void AppCore::runCore()
{
    runMarketService();
    runAccountService();
    runTradingService();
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

    const QString nameThread = "market-worker";
    pool.createThread(nameThread);
    pool.startThread(nameThread);

    m_marketMediator = new Core::MarketDataMediator();

    pool.moveWorkerToThread(nameThread, m_marketMediator);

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
        m->init();
        m->loadInstruments(EnumHelpers::MarketType::Spot);
        m->loadInstruments(EnumHelpers::MarketType::Linear);
        if (cfg.engine.autoConnection)
            m->runAllStreams();
    });
}

void AppCore::initAccountService()
{
    auto& pool = Core::ThreadsPool::instance();

    const QString nameThread = "account-worker";
    pool.createThread(nameThread);
    pool.startThread(nameThread);

    m_accountMediator = new Core::AccountMediator();

    pool.moveWorkerToThread(nameThread, m_accountMediator);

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
        m->init();
        m->requestInfoAboutApi();
        m->requestWalletBalance();
        if (cfg.engine.autoConnection)
            m->runStreamer();
    });
}

void AppCore::initTradingService()
{
    auto& pool = Core::ThreadsPool::instance();

    const QString nameThread = "trading-worker";
    pool.createThread(nameThread);
    pool.startThread(nameThread);

    m_tradingMediator = new Core::TradingMediator();

    connect(m_marketMediator, &Core::MarketDataMediator::klineUpdated,
            m_tradingMediator, &Core::TradingMediator::onKline);

    connect(m_marketMediator, &Core::MarketDataMediator::historicalKlinesReady,
            m_tradingMediator, &Core::TradingMediator::onKlines);

    pool.moveWorkerToThread(nameThread, m_tradingMediator);

    m_tradingState = new Core::TradingState(this);
    m_tradingService = new Core::TradingService(m_tradingState, m_tradingMediator, this);

    connect(m_tradingService, &Core::TradingService::messageReceived,
            this, [](const QString& m) { tradingInfo().noquote() << m; });
    connect(m_tradingService, &Core::TradingService::warningOccurred,
            this, [](const QString& w) { tradingWarn().noquote() << w; });
    connect(m_tradingService, &Core::TradingService::errorOccurred,
            this, [](const QString& e) { tradingCrit().noquote() << e; });
}

void AppCore::runTradingService()
{
    auto& pool = Core::ThreadsPool::instance();
    pool.runTask(m_tradingMediator, [m = m_tradingMediator] {
        m->refreshIndicatorScripts();
    });
}

void AppCore::readConfiguration()
{
    coreInfo() << "---------- Reading Configuration ----------";

    auto& configManager = Core::ConfigurationManager::instance();
    coreInfo() << "Config file:" << configManager.configPath();

    m_config = Core::ConfigurationManager::instance().data();

    /*Core::Trading::IndicatorManager manager;
    auto meta = manager.loadMetadata("/home/iliya/.config/EasyTrade/EasyTrade/scripts/indicators/sma.lua");
    coreInfo() << meta.description;*/

    /*if (!m_config.account.apis.contains(m_config.account.activeApi))
        coreWarn() << "Active API not found:" << m_config.account.activeApi;

    coreInfo() << "Network:" << (m_config.engine.testnet ? "testnet" : "mainnet");
    coreInfo() << "Trading:" << (m_config.engine.enableTrades ? "enable" : "disable");
    coreInfo() << "IgnoreUnknownInstruments:" << m_config.engine.ignoreUnknownInstruments;
    coreInfo() << "CurrentInstrument:" << m_config.engine.currentInstrument;
    coreInfo() << "CurrentInstrument:" << m_config.engine.instruments.values();
    coreInfo() << "KlineHistoryLimit:" << m_config.marketData.klineHistoryLimit;
    coreInfo() << "maxKlinesPerTf:" << m_config.marketData.maxKlinesPerTf;
    coreInfo() << "maxTradesInMemory:" << m_config.marketData.maxTradesInMemory;
    coreInfo() << "orderbookDepth:" << m_config.marketData.orderbookDepth;

    if (!m_config.engine.testnet)
        coreWarn().noquote() << "You use mainnet";
    if (!m_config.engine.enableTrades)
        coreWarn().noquote() << "Trading was disabled";*/

    coreInfo() << "-------------------------------------------";

    createMarketDataInfoInstance(m_config);
    createAccountDataInfoInstance(m_config);
}

void AppCore::createMarketDataInfoInstance(const Core::ConfigurationParams &config)
{
    auto& inst = Core::MarketDataInfoInstance::instance();

    Core::MarketDataInfo info = {};
    info.klineHistoryLimit = config.marketData.klineHistoryLimit;
    info.maxKlinesPerTf = config.marketData.maxKlinesPerTf;
    info.maxTradesInMemory = config.marketData.maxTradesInMemory;
    info.orderbookDepth = config.marketData.orderbookDepth;

    info.testnet = config.engine.testnet;
    info.currentInstrument = config.engine.currentInstrument;
    info.ignoreUnknownInstruments = config.engine.ignoreUnknownInstruments;
    info.ensureCurrentInstrument = config.engine.ensureCurrentInstrument;
    info.instruments = config.engine.instruments;

    inst.set(info);
}

void AppCore::createAccountDataInfoInstance(const Core::ConfigurationParams &config)
{
    auto& inst = Core::AccountDataInfoInstance::instance();

    Core::AccountDataInfo info = {};
    info.testnet = config.engine.testnet;
    const auto& apis = config.account.apis;
    const auto& activeApi = config.account.activeApi;
    info.api = apis.value(activeApi);

    inst.set(info);
}