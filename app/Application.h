#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariant>
#include <QVariantList>

#include "core/database/DatabaseManager.h"
#include "core/downloads/DownloadManager.h"
#include "core/extraction/ServiceRegistry.h"
#include "core/networking/HttpClient.h"
#include "core/playback/PlaybackEngine.h"
#include "services/bandcamp/BandcampService.h"
#include "services/mediaccc/MediaCCCService.h"
#include "services/peertube/PeerTubeService.h"
#include "services/soundcloud/SoundCloudService.h"
#include "services/youtube/YouTubeService.h"
#include "services/youtube_music/YouTubeMusicService.h"

class UPipeApplication : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString appName READ appName CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString status READ status WRITE setStatus NOTIFY statusChanged)
    Q_PROPERTY(QString playbackSource READ playbackSource NOTIFY playbackSourceChanged)
    Q_PROPERTY(int playbackState READ playbackState NOTIFY playbackStateChanged)
    Q_PROPERTY(QStringList availableServices READ availableServices CONSTANT)
    Q_PROPERTY(QVariantList serviceCatalog READ serviceCatalog NOTIFY serviceCatalogChanged)
    Q_PROPERTY(QStringList recentSearches READ recentSearches NOTIFY recentSearchesChanged)
    Q_PROPERTY(int pendingDownloadCount READ pendingDownloadCount NOTIFY pendingDownloadCountChanged)

public:
    explicit UPipeApplication(QObject* parent = nullptr);

    QString appName() const;
    QString version() const;
    QString status() const;
    QString playbackSource() const;
    int playbackState() const;
    QStringList availableServices() const;
    QVariantList serviceCatalog() const;
    QStringList recentSearches() const;

    bool openDatabase(const QString& databasePath = QString());
    bool setSetting(const QString& key, const QVariant& value);
    QVariant getSetting(const QString& key, const QVariant& defaultValue = QVariant()) const;
    Q_INVOKABLE bool saveSearch(const QString& query, const QString& serviceId = QStringLiteral("soundcloud"));
    bool supportsSearch(const QString& serviceId) const;
    Q_INVOKABLE QVariantList search(const QString& serviceId, const QString& query, const QUrl& endpointOverride = QUrl());
    Q_INVOKABLE QVariantMap extractVideo(const QString& serviceId, const QString& mediaId, const QUrl& endpointOverride = QUrl());
    Q_INVOKABLE bool playMedia(const QString& serviceId, const QString& mediaId, const QUrl& endpointOverride = QUrl());
    Q_INVOKABLE bool downloadMedia(const QString& serviceId, const QString& mediaId, const QString& fileName = QStringLiteral("download.mp3"), const QUrl& endpointOverride = QUrl());
    Q_INVOKABLE void pausePlayback();
    Q_INVOKABLE void stopPlayback();
    int pendingDownloadCount() const;

public slots:
    void setStatus(const QString& status);

signals:
    void statusChanged();
    void playbackSourceChanged();
    void playbackStateChanged();
    void serviceCatalogChanged();
    void recentSearchesChanged();
    void pendingDownloadCountChanged();

private:
    void initializeServices();
    void refreshRecentSearches();

    QString m_appName;
    QString m_version;
    QString m_status;
    DatabaseManager m_database;
    QStringList m_recentSearches;
    PlaybackEngine m_playbackEngine;
    DownloadManager m_downloadManager;
    ServiceRegistry m_serviceRegistry;
    SoundCloudService m_soundCloudService;
    PeerTubeService m_peerTubeService;
    BandcampService m_bandcampService;
    MediaCCCService m_mediaCccService;
    YouTubeService m_youTubeService;
    YouTubeMusicService m_youTubeMusicService;
};
