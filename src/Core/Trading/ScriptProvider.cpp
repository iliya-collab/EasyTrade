#include <QStandardPaths>
#include <QDir>
#include <QDirIterator>
#include "ScriptProvider.hpp"

QStringList Core::ScriptProvider::getRelativeFilesRecursive(const QString &rootPath)
{
    QStringList files;
    QDir rootDir(rootPath);
    QDirIterator it(rootPath, QStringList{QStringLiteral("*.lua")},
                    QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);

    while (it.hasNext())
    {
        const QString fullPath = it.next();
        files.append(rootDir.relativeFilePath(fullPath));
    }

    return files;
}

Core::ScriptProvider::ScriptProvider()
{
    readScripts();
}

Core::ScriptProvider &Core::ScriptProvider::instance()
{
    static ScriptProvider provider;
    return provider;
}

QString Core::ScriptProvider::scriptPath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
        + QStringLiteral("/scripts/");
}

QString Core::ScriptProvider::indicatorsPath()
{
    return scriptPath() + QStringLiteral("indicators/");
}

QString Core::ScriptProvider::strategiesPath()
{
    return scriptPath() + QStringLiteral("strategies/");
}

void Core::ScriptProvider::readScripts()
{
    QDir().mkpath(indicatorsPath());
    QDir().mkpath(strategiesPath());

    m_indicatorFiles = getRelativeFilesRecursive(indicatorsPath());
    m_strategyFiles  = getRelativeFilesRecursive(strategiesPath());
}

QStringList Core::ScriptProvider::indicators() const
{
    return m_indicatorFiles;
}

QStringList Core::ScriptProvider::strategies() const
{
    return m_strategyFiles;
}
