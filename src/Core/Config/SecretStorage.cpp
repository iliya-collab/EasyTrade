#include <qt6keychain/keychain.h>
#include <QEventLoop>
#include "SecretStorage.hpp"

Core::SecretStorage::SecretStorage() {}

QString Core::SecretStorage::serviceName() { return QStringLiteral("EasyTrade"); }

QString Core::SecretStorage::apiKeyKey(const QString &name)    { return QStringLiteral("apiKey_%1").arg(name); }

QString Core::SecretStorage::secretKeyKey(const QString &name) { return QStringLiteral("secretKey_%1").arg(name); }

bool Core::SecretStorage::writeSecret(const QString &key, const QString &value)
{
    QKeychain::WritePasswordJob job(serviceName());
    job.setAutoDelete(false);
    job.setKey(key);
    job.setTextData(value);

    QEventLoop loop;
    QObject::connect(&job, &QKeychain::Job::finished, &loop, &QEventLoop::quit);
    job.start();
    loop.exec();

    return job.error() == QKeychain::NoError;
}

QString Core::SecretStorage::readSecret(const QString &key)
{
    QKeychain::ReadPasswordJob job(serviceName());
    job.setAutoDelete(false);
    job.setKey(key);

    QEventLoop loop;
    QObject::connect(&job, &QKeychain::Job::finished, &loop, &QEventLoop::quit);
    job.start();
    loop.exec();

    return job.error() == QKeychain::NoError ? job.textData() : QString{};
}

bool Core::SecretStorage::deleteSecret(const QString &key)
{
    QKeychain::DeletePasswordJob job(serviceName());
    job.setAutoDelete(false);
    job.setKey(key);

    QEventLoop loop;
    QObject::connect(&job, &QKeychain::Job::finished, &loop, &QEventLoop::quit);
    job.start();
    loop.exec();

    const auto err = job.error();
    return err == QKeychain::NoError || err == QKeychain::EntryNotFound;
}
