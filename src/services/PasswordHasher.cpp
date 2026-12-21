#include "services/PasswordHasher.h"

#include <QCryptographicHash>
#include <QPasswordDigestor>
#include <QRandomGenerator>

#include <array>

namespace attendance {

PasswordHasher::PasswordHasher(int iterations)
    : m_iterations(iterations > 0 ? iterations : kDefaultIterations)
{
}

QByteArray PasswordHasher::generateSalt() const
{
    std::array<quint32, kSaltLength / sizeof(quint32)> buffer{};
    QRandomGenerator::system()->fillRange(buffer.data(), static_cast<qsizetype>(buffer.size()));
    return QByteArray(reinterpret_cast<const char *>(buffer.data()), kSaltLength);
}

QByteArray PasswordHasher::hash(const QString &password, const QByteArray &salt) const
{
    QByteArray passwordBytes = password.toUtf8();
    const QByteArray derived = QPasswordDigestor::deriveKeyPbkdf2(
        QCryptographicHash::Sha256, passwordBytes, salt, m_iterations, kHashLength);
    passwordBytes.fill('\0');
    return derived;
}

bool PasswordHasher::verify(const QString &password, const QByteArray &salt,
                            const QByteArray &expectedHash) const
{
    return constantTimeEquals(hash(password, salt), expectedHash);
}

bool PasswordHasher::constantTimeEquals(const QByteArray &left, const QByteArray &right)
{
    if (left.size() != right.size()) {
        return false;
    }
    unsigned char difference = 0;
    for (qsizetype i = 0; i < left.size(); ++i) {
        difference |= static_cast<unsigned char>(left.at(i) ^ right.at(i));
    }
    return difference == 0;
}

} // namespace attendance
