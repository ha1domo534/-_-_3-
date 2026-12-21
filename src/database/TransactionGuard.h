#pragma once

#include <QSqlDatabase>

namespace attendance {

// RAII-обёртка транзакции: если commit() не вызван, при выходе
// из области видимости выполняется откат.
class TransactionGuard
{
public:
    explicit TransactionGuard(QSqlDatabase db);
    ~TransactionGuard();

    TransactionGuard(const TransactionGuard &) = delete;
    TransactionGuard &operator=(const TransactionGuard &) = delete;

    bool isActive() const;
    bool commit();

private:
    QSqlDatabase m_db;
    bool m_active = false;
};

} // namespace attendance
