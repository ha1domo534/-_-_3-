#include "database/TransactionGuard.h"

namespace attendance {

TransactionGuard::TransactionGuard(QSqlDatabase db)
    : m_db(std::move(db))
{
    m_active = m_db.transaction();
}

TransactionGuard::~TransactionGuard()
{
    if (m_active) {
        m_db.rollback();
    }
}

bool TransactionGuard::isActive() const
{
    return m_active;
}

bool TransactionGuard::commit()
{
    if (!m_active) {
        return false;
    }
    if (!m_db.commit()) {
        return false;  // откат выполнит деструктор
    }
    m_active = false;
    return true;
}

} // namespace attendance
