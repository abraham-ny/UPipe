#include "core/database/DatabaseManager.h"

#include <QDir>
#include <QFileInfo>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>
#include <QDateTime>
#include <QVariant>
#include <QUuid>

DatabaseManager::DatabaseManager()
    : m_connectionName(QStringLiteral("upipe_db_%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces)))
{
}

DatabaseManager::~DatabaseManager()
{
    if (m_database.isOpen()) {
        m_database.close();
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool DatabaseManager::open(const QString& databasePath)
{
    if (m_database.isOpen()) {
        return true;
    }

    QString path = databasePath;
    if (path.isEmpty()) {
        path = QStringLiteral("./upipe.db");
    }

    const QFileInfo fileInfo(path);
    if (!fileInfo.absoluteDir().exists()) {
        QDir dir;
        dir.mkpath(fileInfo.absolutePath());
    }

    m_database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
    m_database.setDatabaseName(path);
    if (!m_database.open()) {
        return false;
    }

    return ensureSchema();
}

bool DatabaseManager::isOpen() const
{
    return m_database.isOpen();
}

bool DatabaseManager::setSetting(const QString& key, const QVariant& value)
{
    if (!isOpen()) {
        return false;
    }

    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("INSERT INTO settings(key, value) VALUES(:key, :value) ON CONFLICT(key) DO UPDATE SET value = excluded.value"));
    query.bindValue(QStringLiteral(":key"), key);
    query.bindValue(QStringLiteral(":value"), value.toString());
    return query.exec();
}

QVariant DatabaseManager::getSetting(const QString& key, const QVariant& defaultValue) const
{
    if (!isOpen()) {
        return defaultValue;
    }

    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("SELECT value FROM settings WHERE key = :key LIMIT 1"));
    query.bindValue(QStringLiteral(":key"), key);
    if (!query.exec() || !query.next()) {
        return defaultValue;
    }

    return query.value(0);
}

bool DatabaseManager::addSearchHistory(const QString& query, const QString& serviceId)
{
    if (!isOpen() || query.trimmed().isEmpty()) {
        return false;
    }

    QSqlQuery existsQuery(m_database);
    existsQuery.prepare(QStringLiteral("SELECT id FROM search_history WHERE query = :query AND service_id = :service_id LIMIT 1"));
    existsQuery.bindValue(QStringLiteral(":query"), query.trimmed());
    existsQuery.bindValue(QStringLiteral(":service_id"), serviceId);
    if (!existsQuery.exec() && existsQuery.lastError().isValid()) {
        return false;
    }
    if (existsQuery.next()) {
        return true;
    }

    QSqlQuery insertQuery(m_database);
    insertQuery.prepare(QStringLiteral("INSERT INTO search_history(query, service_id, created_at) VALUES(:query, :service_id, :created_at)"));
    insertQuery.bindValue(QStringLiteral(":query"), query.trimmed());
    insertQuery.bindValue(QStringLiteral(":service_id"), serviceId);
    insertQuery.bindValue(QStringLiteral(":created_at"), QDateTime::currentSecsSinceEpoch());
    return insertQuery.exec();
}

QStringList DatabaseManager::searchHistory() const
{
    QStringList results;
    if (!isOpen()) {
        return results;
    }

    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("SELECT query FROM search_history ORDER BY created_at DESC"));
    if (!query.exec()) {
        return results;
    }

    while (query.next()) {
        const QString item = query.value(0).toString();
        if (!item.isEmpty() && !results.contains(item)) {
            results.append(item);
        }
    }

    return results;
}

bool DatabaseManager::ensureSchema() const
{
    if (!isOpen()) {
        return false;
    }

    QSqlQuery query(m_database);
    const bool settingsOk = query.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS settings (key TEXT PRIMARY KEY, value TEXT)"));
    if (!settingsOk) {
        return false;
    }

    const bool historyOk = query.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS search_history (id INTEGER PRIMARY KEY AUTOINCREMENT, query TEXT NOT NULL, service_id TEXT, created_at INTEGER NOT NULL)"));
    return historyOk;
}
