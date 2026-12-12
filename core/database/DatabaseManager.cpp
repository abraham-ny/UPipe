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
    close();
}

void DatabaseManager::close()
{
    if (m_database.isValid()) {
        if (m_database.isOpen()) {
            m_database.close();
        }
        m_database = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_connectionName);
    }
}

bool DatabaseManager::open(const QString& databasePath)
{
    QString path = databasePath;
    if (path.isEmpty()) {
        path = QStringLiteral("./upipe.db");
    }

    const QString absolutePath = QFileInfo(path).absoluteFilePath();
    if (m_database.isOpen()
        && QFileInfo(m_database.databaseName()).absoluteFilePath() == absolutePath) {
        return true;
    }
    if (m_database.isValid()) {
        close();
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

bool DatabaseManager::addSubscription(const QString& serviceId, const QString& channelId, const QString& name)
{
    if (!isOpen() || serviceId.isEmpty() || channelId.isEmpty()) {
        return false;
    }

    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("INSERT INTO subscriptions(service_id, channel_id, name) VALUES(:service_id, :channel_id, :name) ON CONFLICT(service_id, channel_id) DO UPDATE SET name = excluded.name"));
    query.bindValue(QStringLiteral(":service_id"), serviceId);
    query.bindValue(QStringLiteral(":channel_id"), channelId);
    query.bindValue(QStringLiteral(":name"), name);
    return query.exec();
}

QVariantList DatabaseManager::subscriptions() const
{
    QVariantList items;
    if (!isOpen()) {
        return items;
    }

    QSqlQuery query(m_database);
    if (!query.exec(QStringLiteral("SELECT service_id, channel_id, name FROM subscriptions ORDER BY name ASC"))) {
        return items;
    }
    while (query.next()) {
        QVariantMap item;
        item.insert(QStringLiteral("serviceId"), query.value(0).toString());
        item.insert(QStringLiteral("channelId"), query.value(1).toString());
        item.insert(QStringLiteral("name"), query.value(2).toString());
        items.append(item);
    }
    return items;
}

bool DatabaseManager::removeSubscription(const QString& serviceId, const QString& channelId)
{
    if (!isOpen()) {
        return false;
    }
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("DELETE FROM subscriptions WHERE service_id = :service_id AND channel_id = :channel_id"));
    query.bindValue(QStringLiteral(":service_id"), serviceId);
    query.bindValue(QStringLiteral(":channel_id"), channelId);
    return query.exec();
}

bool DatabaseManager::createPlaylist(const QString& name)
{
    if (!isOpen() || name.trimmed().isEmpty()) {
        return false;
    }
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("INSERT INTO playlists(name, created_at) VALUES(:name, :created_at) ON CONFLICT(name) DO NOTHING"));
    query.bindValue(QStringLiteral(":name"), name.trimmed());
    query.bindValue(QStringLiteral(":created_at"), QDateTime::currentSecsSinceEpoch());
    return query.exec();
}

QVariantList DatabaseManager::playlists() const
{
    QVariantList items;
    if (!isOpen()) {
        return items;
    }

    QSqlQuery query(m_database);
    if (!query.exec(QStringLiteral("SELECT id, name FROM playlists ORDER BY created_at DESC"))) {
        return items;
    }
    while (query.next()) {
        QVariantMap item;
        item.insert(QStringLiteral("id"), query.value(0));
        item.insert(QStringLiteral("name"), query.value(1).toString());
        items.append(item);
    }
    return items;
}

bool DatabaseManager::saveWatchHistory(const QString& serviceId, const QString& mediaId, const QString& title, int positionSeconds)
{
    if (!isOpen() || serviceId.isEmpty() || mediaId.isEmpty()) {
        return false;
    }
    QSqlQuery query(m_database);
    query.prepare(QStringLiteral("INSERT INTO watch_history(service_id, media_id, title, position_seconds, updated_at) VALUES(:service_id, :media_id, :title, :position, :updated) ON CONFLICT(service_id, media_id) DO UPDATE SET title = excluded.title, position_seconds = excluded.position_seconds, updated_at = excluded.updated_at"));
    query.bindValue(QStringLiteral(":service_id"), serviceId);
    query.bindValue(QStringLiteral(":media_id"), mediaId);
    query.bindValue(QStringLiteral(":title"), title);
    query.bindValue(QStringLiteral(":position"), positionSeconds);
    query.bindValue(QStringLiteral(":updated"), QDateTime::currentSecsSinceEpoch());
    return query.exec();
}

QVariantList DatabaseManager::watchHistory() const
{
    QVariantList items;
    if (!isOpen()) {
        return items;
    }
    QSqlQuery query(m_database);
    if (!query.exec(QStringLiteral("SELECT service_id, media_id, title, position_seconds FROM watch_history ORDER BY updated_at DESC"))) {
        return items;
    }
    while (query.next()) {
        QVariantMap item;
        item.insert(QStringLiteral("serviceId"), query.value(0).toString());
        item.insert(QStringLiteral("mediaId"), query.value(1).toString());
        item.insert(QStringLiteral("title"), query.value(2).toString());
        item.insert(QStringLiteral("positionSeconds"), query.value(3).toInt());
        items.append(item);
    }
    return items;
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
    if (!historyOk) {
        return false;
    }

    const bool subscriptionsOk = query.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS subscriptions (id INTEGER PRIMARY KEY AUTOINCREMENT, service_id TEXT NOT NULL, channel_id TEXT NOT NULL, name TEXT NOT NULL, UNIQUE(service_id, channel_id))"));
    if (!subscriptionsOk) {
        return false;
    }

    const bool playlistsOk = query.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS playlists (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL UNIQUE, created_at INTEGER NOT NULL)"));
    if (!playlistsOk) {
        return false;
    }

    const bool watchHistoryOk = query.exec(QStringLiteral("CREATE TABLE IF NOT EXISTS watch_history (id INTEGER PRIMARY KEY AUTOINCREMENT, service_id TEXT NOT NULL, media_id TEXT NOT NULL, title TEXT NOT NULL, position_seconds INTEGER NOT NULL DEFAULT 0, updated_at INTEGER NOT NULL, UNIQUE(service_id, media_id))"));
    return watchHistoryOk;
}
