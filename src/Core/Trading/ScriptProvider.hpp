#ifndef SCRIPTPROVIDER_HPP
#define SCRIPTPROVIDER_HPP
#include <QString>
#include <QStringList>

namespace Core {

class ScriptProvider
{
private:

    QStringList m_indicatorFiles{};
    QStringList m_strategyFiles{};

    QStringList getRelativeFilesRecursive(const QString& rootPath);

    explicit ScriptProvider();

public:

    static ScriptProvider& instance();
    static QString scriptPath();
    static QString indicatorsPath();
    static QString strategiesPath();

    void readScripts();
    QStringList indicators() const;
    QStringList strategies() const;

};

}

#endif // SCRIPTPROVIDER_HPP
