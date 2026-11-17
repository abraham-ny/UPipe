#pragma once

#include <QtSql/QSqlDatabase>
#include <QVariant>
#include <QStringList>

class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    bool open(const QString& databasePath = QString());
    bool isOpen() const;

    bool setSetting(const QString& key, const QVariant& value);
    QVariant getSetting(const QString& key, const QVariant& defaultValue = QVariant()) const;

    bool addSearchHistory(const QString& query, const QString& serviceId);
    QStringList searchHistory() const;

private:
    bool ensureSchema() const;

    mutable QSqlDatabase m_database;
    QString m_connectionName;
};
