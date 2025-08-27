#include "database.h"
#include <QSqlDatabase>
#include <QSqlError>

Database& Database::instance() {
  static Database inst;
  return inst;
}

QString Database::lastError() const { return m_lastError; }
QSqlDatabase& Database::db() { return m_db; }

bool Database::open(const QString& service,
                    const QString& user,
                    const QString& pass,
                    const QString& host,
                    int port)
{
  m_lastError.clear();

  // 1) Essayer QOCI (si présent et utilisable)
  if (QSqlDatabase::isDriverAvailable("QOCI")) {
    m_db = QSqlDatabase::addDatabase("QOCI");
    m_db.setHostName(host);
    m_db.setPort(port);
    m_db.setDatabaseName(service);         // 11g XE => "XE"
    m_db.setUserName(user);
    m_db.setPassword(pass);
    if (m_db.open()) return true;
    m_lastError = m_db.lastError().text();
  }

  // 2) Fallback : QODBC (marche très bien avec Qt MinGW)
  if (QSqlDatabase::isDriverAvailable("QODBC")) {
    // a) si tu as créé un DSN système nommé "XE"
    m_db = QSqlDatabase::addDatabase("QODBC");
    m_db.setDatabaseName("XE");            // DSN
    m_db.setUserName(user);
    m_db.setPassword(pass);
    if (m_db.open()) return true;

    // b) DSN-less (pas besoin de créer de DSN)
    m_db = QSqlDatabase(); // reset l'instance précédente
    m_db = QSqlDatabase::addDatabase("QODBC");
    m_db.setDatabaseName(
      QStringLiteral("Driver={Oracle in XEClient};Dbq=%1;Uid=%2;Pwd=%3;")
      .arg(service, user, pass));
    if (m_db.open()) return true;

    m_lastError = m_db.lastError().text();
  }

  if (m_lastError.isEmpty())
    m_lastError = "Aucun driver SQL disponible (QOCI/QODBC).";
  return false;
}
