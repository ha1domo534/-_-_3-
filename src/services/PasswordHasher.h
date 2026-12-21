#pragma once

#include <QByteArray>
#include <QString>

namespace attendance {

// Хэширование паролей алгоритмом PBKDF2-HMAC-SHA256 со случайной солью.
class PasswordHasher
{
public:
    static constexpr int kDefaultIterations = 100000;
    static constexpr int kSaltLength = 16;
    static constexpr int kHashLength = 32;

    explicit PasswordHasher(int iterations = kDefaultIterations);

    QByteArray generateSalt() const;
    QByteArray hash(const QString &password, const QByteArray &salt) const;
    bool verify(const QString &password, const QByteArray &salt, const QByteArray &expectedHash) const;

    // Сравнение за постоянное время: длительность не зависит от позиции
    // первого несовпавшего байта.
    static bool constantTimeEquals(const QByteArray &left, const QByteArray &right);

private:
    int m_iterations;
};

} // namespace attendance
