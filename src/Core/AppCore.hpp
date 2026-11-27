#pragma once
#include "MarketData/MarketDataService.hpp"
#include "AccountData/AccountService.hpp"
#include "Config/Configuration.hpp"
#include "Tools/DataModels/LogModel.hpp"
#include <QQmlContext>
#include <QObject>

class AppCore : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(Core::MarketDataState*   marketState     READ getMarketState     CONSTANT)
    Q_PROPERTY(Core::MarketDataService* marketService   READ getMarketService   CONSTANT)
    Q_PROPERTY(Core::AccountState*      accountState    READ getAccountState    CONSTANT)
    Q_PROPERTY(Core::AccountService*    accountService  READ getAccountService  CONSTANT)
    Q_PROPERTY(Core::Tools::LogModel*   logModel        READ getLogModel        CONSTANT)

private:

    Core::MarketDataMediator* m_marketMediator;
    Core::MarketDataState* m_marketState;
    Core::MarketDataService* m_marketService;

    Core::AccountMediator* m_accountMediator;
    Core::AccountState* m_accountState;
    Core::AccountService* m_accountService;

    Core::Tools::LogModel* m_logModel;

    Core::ConfigurationParams m_config{};

    QThread* m_marketThread = nullptr;
    QThread* m_accountThread = nullptr;

    void initCore();
    void runCore();

    void initLogging();

    void initMarketService();
    void runMarketService();

    void initAccountService();
    void runAccountService();

    void readConfiguration();

    explicit AppCore(QObject* parent = nullptr);
    ~AppCore() = default;

public:

    static AppCore& instance();
    // --- Singleton для QML ---
    static AppCore* create(QQmlEngine*, QJSEngine*);

    Core::MarketDataState* getMarketState() const { return m_marketState; }
    Core::MarketDataService* getMarketService() const { return m_marketService; }
    Core::AccountState* getAccountState() const { return m_accountState; }
    Core::AccountService* getAccountService() const { return m_accountService; }
    Core::Tools::LogModel* getLogModel() const { return m_logModel; }

};