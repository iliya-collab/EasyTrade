#include "ModuleHash.hpp"
#include <QFile>
#include <QtEndian>

Core::ModuleHash::ModuleHash(QCryptographicHash::Algorithm algorithm)
    : m_hash(algorithm)
{

}

void Core::ModuleHash::field(const QByteArray &bytes)
{
    appendField(m_hash, bytes);
}

bool Core::ModuleHash::filePrefix(const QString &filePath, qint64 maxBytes)
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly) || maxBytes < 0)
        return false;

    const QByteArray head = f.read(maxBytes);
    if (f.error() != QFileDevice::NoError)
        return false;

    appendField(m_hash, head);

    return true;
}

QString Core::ModuleHash::hash() const
{
    return QString::fromLatin1(m_hash.result().toHex());
}

void Core::ModuleHash::appendField(QCryptographicHash &hash, const QByteArray &bytes)
{
    const qint64 len = static_cast<qint64>(bytes.size());
    hash.addData(QByteArrayView(reinterpret_cast<const char*>(&len), sizeof(len)));
    hash.addData(bytes);
}

