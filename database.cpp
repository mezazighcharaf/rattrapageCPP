#include "database.h"
#include <QSqlError>
#include <QSqlDatabase>

Database& Database::instance() {
    static Database inst;
    return inst;
}

QSqlDatabase& Database::db() {
    return m_db;
}

QString Database::lastError() const {
    return m_lastError;
}

bool Database::open(const QString& service,
                    const QString& user,
                    const QString& pass,
                    const QString& host,
                    int port)
{
    m_lastError.clear();

    // Nettoyer une éventuelle ancienne connexion
    if (QSqlDatabase::contains("oracle"))
        QSqlDatabase::removeDatabase("oracle");

    // Connexion via ODBC DSN (recommandé sous MinGW)
    if (QSqlDatabase::isDriverAvailable("QODBC")) {
        m_db = QSqlDatabase::addDatabase("QODBC", "oracle");
        m_db.setDatabaseName("GestionServices");   // 🔑 DSN créé dans ODBC 64-bit
        m_db.setUserName(user);
        m_db.setPassword(pass);
        if (m_db.open())
            return true;
        m_lastError = m_db.lastError().text();
    }

    // Si jamais on voulait fallback en DSN-less :
    /*
    if (QSqlDatabase::isDriverAvailable("QODBC")) {
        m_db = QSqlDatabase::addDatabase("QODBC", "oracle");
        m_db.setDatabaseName(
            "Driver={Oracle in XE};DBQ=localhost:1521/XE;Uid=" + user + ";Pwd=" + pass + ";");
        if (m_db.open())
            return true;
        m_lastError = m_db.lastError().text();
    }
    */

    if (m_lastError.isEmpty())
        m_lastError = "Impossible d'ouvrir la base Oracle via ODBC (DSN GestionServices).";
    return false;
}
