#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>

class Database {
public:
    static Database& instance();

    // Ouvre la connexion : par défaut DSN = GestionServices (Oracle XE)
    bool open(const QString& service,
              const QString& user,
              const QString& pass,
              const QString& host = "localhost",
              int port = 1521);

    QSqlDatabase& db();
    QString lastError() const;

private:
    Database() = default;
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    QSqlDatabase m_db;
    QString m_lastError;
};

#endif // DATABASE_H
