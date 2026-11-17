#pragma once

#include <QtSql/QSqlDatabase>
#include <QVariant>
#include <QStringList>
#include <QVariantList>

class DatabaseManager
{
public:
    DatabaseManager();
    ~DatabaseManager();

    bool open(const QString& databasePath = QString());
    void close();
    bool isOpen() const;

    bool setSetting(const QString& key, const QVariant& value);
    QVariant getSetting(const QString& key, const QVariant& defaultValue = QVariant()) const;

    bool addSearchHistory(const QString& query, const QString& serviceId);
    QStringList searchHistory() const;

    bool addSubscription(const QString& serviceId, const QString& channelId, const QString& name);
    QVariantList subscriptions() const;
    bool removeSubscription(const QString& serviceId, const QString& channelId);

    bool createPlaylist(const QString& name);
    QVariantList playlists() const;

    bool saveWatchHistory(const QString& serviceId, const QString& mediaId, const QString& title, int positionSeconds);
    QVariantList watchHistory() const;

private:
    bool ensureSchema() const;

    mutable QSqlDatabase m_database;
    QString m_connectionName;
};
