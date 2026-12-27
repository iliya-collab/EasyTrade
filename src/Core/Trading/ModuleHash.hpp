#ifndef MODULEHASH_HPP
#define MODULEHASH_HPP

#include <QString>
#include <QByteArray>
#include <QCryptographicHash>

namespace Core
{

class ModuleHash
{
private:

    QCryptographicHash m_hash;

    void appendField(QCryptographicHash& hash, const QByteArray& bytes);

public:

    explicit ModuleHash(QCryptographicHash::Algorithm algorithm = QCryptographicHash::Sha256);

    void field(const QByteArray& bytes);

    bool filePrefix(const QString& filePath, qint64 maxBytes = 1024);

    QString hash() const;

};

}

#endif // MODULEHASHER_HPP
