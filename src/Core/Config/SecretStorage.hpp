#ifndef SECRETSTORAGE_HPP
#define SECRETSTORAGE_HPP
#include <QString>

namespace Core
{

// Класс для работы с секретным хранилищем.
// Испоользует QtKeychain для работы.
class SecretStorage
{
public:
    explicit SecretStorage();

    static QString serviceName();
    static QString apiKeyKey(const QString& name);
    static QString secretKeyKey(const QString& name);

    static bool    writeSecret (const QString& key, const QString& value);
    static QString readSecret  (const QString& key);
    static bool    deleteSecret(const QString& key);
};

}

#endif // SECRETSTORAGE_HPP
