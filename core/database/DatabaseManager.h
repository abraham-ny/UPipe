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
    bool removeSearchHistory(const QString& query);
    bool clearSearchHistory();

    bool addSubscription(const QString& serviceId, const QString& channelId, const QString& name);
    QVariantList subscriptions() const;
    bool removeSubscription(const QString& serviceId, const QString& channelId);

    bool createPlaylist(const QString& name);
    // id, name and itemCount of every playlist, newest first.
    QVariantList playlists() const;
    int playlistIdByName(const QString& name) const;
    bool deletePlaylist(int playlistId);

    // item: serviceId, mediaId, title, author, url, thumbnailUrl,
    // durationSeconds. Returns false if the media is already in the playlist.
    bool addPlaylistItem(int playlistId, const QVariantMap& item);
    // Items in play order, each with its row id as "itemId".
    QVariantList playlistItems(int playlistId) const;
    bool removePlaylistItem(int itemId);
    // delta -1 moves the item up one place, +1 down.
    bool movePlaylistItem(int itemId, int delta);

    bool saveWatchHistory(const QString& serviceId, const QString& mediaId, const QString& title, int positionSeconds);
    // Details needed to play an entry again from the history.
    bool saveWatchDetails(const QString& serviceId, const QString& mediaId, const QString& url,
                          const QString& author, const QString& thumbnailUrl, int durationSeconds);
    QVariantList watchHistory() const;
    bool removeWatchHistory(const QString& serviceId, const QString& mediaId);
    bool clearWatchHistory();

private:
    bool ensureSchema() const;

    mutable QSqlDatabase m_database;
    QString m_connectionName;
};
