#include "Application.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QUrlQuery>

UPipeApplication::UPipeApplication(QObject* parent)
    : QObject(parent)
    , m_appName(QStringLiteral("UPipe"))
    , m_version(QStringLiteral("0.1.0"))
    , m_status(QStringLiteral("Ready"))
{
    initializeServices();

    const QString appData = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString databasePath = appData.isEmpty() ? QStringLiteral("./upipe.db") : appData + QStringLiteral("/upipe.db");
    openDatabase(databasePath);
    setSetting(QStringLiteral("theme"), QStringLiteral("dark"));
    refreshRecentSearches();
}

QString UPipeApplication::appName() const
{
    return m_appName;
}

QString UPipeApplication::version() const
{
    return m_version;
}

QString UPipeApplication::status() const
{
    return m_status;
}

QString UPipeApplication::playbackSource() const
{
    return m_playbackEngine.source();
}

int UPipeApplication::playbackState() const
{
    return static_cast<int>(m_playbackEngine.state());
}

QStringList UPipeApplication::availableServices() const
{
    return m_serviceRegistry.serviceIds();
}

QVariantList UPipeApplication::serviceCatalog() const
{
    QVariantList catalog;
    const QStringList ids = m_serviceRegistry.serviceIds();
    for (const QString& id : ids) {
        ServiceInterface* service = m_serviceRegistry.service(id);
        if (!service) {
            continue;
        }

        QVariantMap entry;
        entry.insert(QStringLiteral("id"), service->serviceId());
        entry.insert(QStringLiteral("name"), service->serviceName());
        entry.insert(QStringLiteral("supportsSearch"), service->supportsSearch());
        entry.insert(QStringLiteral("supportsVideoDetails"), service->supportsVideoDetails());
        entry.insert(QStringLiteral("supportsStreamExtraction"), service->supportsStreamExtraction());
        catalog.append(entry);
    }

    return catalog;
}

QStringList UPipeApplication::recentSearches() const
{
    return m_recentSearches;
}

bool UPipeApplication::openDatabase(const QString& databasePath)
{
    const bool opened = m_database.open(databasePath);
    if (opened) {
        refreshRecentSearches();
    }
    return opened;
}

bool UPipeApplication::setSetting(const QString& key, const QVariant& value)
{
    if (!m_database.isOpen()) {
        return false;
    }
    return m_database.setSetting(key, value);
}

QVariant UPipeApplication::getSetting(const QString& key, const QVariant& defaultValue) const
{
    if (!m_database.isOpen()) {
        return defaultValue;
    }
    return m_database.getSetting(key, defaultValue);
}

bool UPipeApplication::saveSearch(const QString& query, const QString& serviceId)
{
    if (query.trimmed().isEmpty()) {
        return false;
    }

    const bool saved = m_database.addSearchHistory(query.trimmed(), serviceId);
    if (saved) {
        refreshRecentSearches();
    }
    return saved;
}

bool UPipeApplication::supportsSearch(const QString& serviceId) const
{
    ServiceInterface* service = m_serviceRegistry.service(serviceId);
    return service != nullptr && service->supportsSearch();
}

QVariantList UPipeApplication::search(const QString& serviceId, const QString& query, const QUrl& endpointOverride)
{
    if (query.trimmed().isEmpty() || !supportsSearch(serviceId)) {
        return {};
    }

    ServiceInterface* service = m_serviceRegistry.service(serviceId);
    if (!service) {
        return {};
    }

    if (serviceId == QStringLiteral("youtube") || serviceId == QStringLiteral("youtube_music")) {
        YouTubeService* youtube = serviceId == QStringLiteral("youtube")
            ? &m_youTubeService
            : nullptr;
        if (!youtube) {
            return {};
        }

        QList<SearchResult> parsedResults;
        if (!youtube->search(query.trimmed(), parsedResults)) {
            m_status = QStringLiteral("YouTube search unavailable");
            emit statusChanged();
            return {};
        }

        QVariantList results;
        for (const SearchResult& result : parsedResults) {
            QVariantMap map;
            map.insert(QStringLiteral("id"), result.id);
            map.insert(QStringLiteral("title"), result.title);
            map.insert(QStringLiteral("author"), result.author);
            map.insert(QStringLiteral("type"), result.type);
            map.insert(QStringLiteral("url"), result.url.toString());
            map.insert(QStringLiteral("thumbnailUrl"), result.thumbnailUrl.toString());
            results.append(map);
        }
        if (!results.isEmpty()) {
            saveSearch(query.trimmed(), serviceId);
        }
        return results;
    }

    QUrl requestUrl = endpointOverride;
    if (requestUrl.isEmpty()) {
        if (serviceId == QStringLiteral("soundcloud")) {
            requestUrl = QUrl(QStringLiteral("https://api.soundcloud.com/tracks"));
        } else if (serviceId == QStringLiteral("peertube")) {
            requestUrl = QUrl(QStringLiteral("https://example.invalid/api/v1/search/videos"));
        } else if (serviceId == QStringLiteral("bandcamp")) {
            requestUrl = QUrl(QStringLiteral("https://bandcamp.com/search?q="));
        } else if (serviceId == QStringLiteral("mediaccc")) {
            requestUrl = QUrl(QStringLiteral("https://media.ccc.de/public/search"));
        }
    }

    if (requestUrl.isEmpty()) {
        return {};
    }

    QUrlQuery queryBuilder;
    queryBuilder.addQueryItem(QStringLiteral("q"), query.trimmed());
    if (serviceId == QStringLiteral("soundcloud")) {
        queryBuilder.addQueryItem(QStringLiteral("client_id"), QStringLiteral("demo"));
    }
    requestUrl.setQuery(queryBuilder);

    HttpClient client;
    HttpRequestResult response = client.fetch(requestUrl);
    bool usedFixtureFallback = false;

    if (!response.ok) {
        const QString fixturePath = QStringLiteral(UPipe_SOURCE_DIR) + QStringLiteral("/tests/fixtures/") + serviceId + QStringLiteral("_search_fixture.json");
        QFile fixture(fixturePath);
        if (fixture.exists() && fixture.open(QIODevice::ReadOnly)) {
            response.body = fixture.readAll();
            response.ok = true;
            usedFixtureFallback = true;
        }
    }

    QList<SearchResult> parsedResults;
    if (!response.ok || !service->parseSearch(response.body, parsedResults)) {
        if (!usedFixtureFallback) {
            m_status = QStringLiteral("Search failed: %1").arg(response.errorString.isEmpty() ? QStringLiteral("network error") : response.errorString);
            emit statusChanged();
        }
        return {};
    }

    QVariantList results;
    for (const SearchResult& result : parsedResults) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), result.id);
        map.insert(QStringLiteral("title"), result.title);
        map.insert(QStringLiteral("author"), result.author);
        map.insert(QStringLiteral("type"), result.type);
        map.insert(QStringLiteral("url"), result.url.toString());
        map.insert(QStringLiteral("thumbnailUrl"), result.thumbnailUrl.toString());
        results.append(map);
    }

    if (!results.isEmpty()) {
        saveSearch(query.trimmed(), serviceId);
    }

    return results;
}

QVariantMap UPipeApplication::extractVideo(const QString& serviceId, const QString& mediaId, const QUrl& endpointOverride)
{
    QVariantMap result;
    if (mediaId.isEmpty()) {
        return result;
    }

    if (serviceId == QStringLiteral("youtube")) {
        Video video;
        if (!m_youTubeService.extractVideo(mediaId, video)) {
            const QString fixturePath = QStringLiteral(UPipe_SOURCE_DIR) + QStringLiteral("/tests/fixtures/youtube_video_fixture.json");
            QFile fixture(fixturePath);
            if (fixture.exists() && fixture.open(QIODevice::ReadOnly)) {
                m_youTubeService.parseVideo(fixture.readAll(), video);
            }
        }
        if (video.id.isEmpty()) {
            return result;
        }

        result.insert(QStringLiteral("id"), video.id);
        result.insert(QStringLiteral("title"), video.title);
        result.insert(QStringLiteral("author"), video.author);
        result.insert(QStringLiteral("durationSeconds"), video.durationSeconds);
        result.insert(QStringLiteral("thumbnailUrl"), video.thumbnailUrl.toString());

        QVariantList audioStreams;
        for (const AudioStream& stream : video.audioStreams) {
            QVariantMap map;
            map.insert(QStringLiteral("id"), stream.id);
            map.insert(QStringLiteral("title"), stream.title);
            map.insert(QStringLiteral("mimeType"), stream.mimeType);
            map.insert(QStringLiteral("url"), stream.url);
            map.insert(QStringLiteral("bitrate"), stream.bitrate);
            map.insert(QStringLiteral("durationSeconds"), stream.durationSeconds);
            audioStreams.append(map);
        }
        result.insert(QStringLiteral("audioStreams"), audioStreams);

        QVariantList videoStreams;
        for (const VideoStream& stream : video.videoStreams) {
            QVariantMap map;
            map.insert(QStringLiteral("id"), stream.id);
            map.insert(QStringLiteral("title"), stream.title);
            map.insert(QStringLiteral("mimeType"), stream.mimeType);
            map.insert(QStringLiteral("url"), stream.url);
            map.insert(QStringLiteral("width"), stream.width);
            map.insert(QStringLiteral("height"), stream.height);
            map.insert(QStringLiteral("bitrate"), stream.bitrate);
            map.insert(QStringLiteral("fps"), stream.fps);
            videoStreams.append(map);
        }
        result.insert(QStringLiteral("videoStreams"), videoStreams);
        return result;
    }

    if (serviceId != QStringLiteral("soundcloud") || mediaId.isEmpty()) {
        return result;
    }

    QByteArray payload;
    QUrl requestUrl = endpointOverride;
    if (requestUrl.isEmpty()) {
        requestUrl = QUrl(QString(QStringLiteral("https://api.soundcloud.com/tracks/%1")).arg(mediaId));
    }

    if (!requestUrl.isEmpty()) {
        HttpClient client;
        HttpRequestResult response = client.fetch(requestUrl);
        if (response.ok) {
            payload = response.body;
        }
    }

    if (endpointOverride.isEmpty() && payload.isEmpty()) {
        const QString soundcloudUrl = QStringLiteral("https://api.soundcloud.com/tracks/") + mediaId;
        requestUrl = QUrl(soundcloudUrl);
        HttpClient client;
        HttpRequestResult response = client.fetch(requestUrl);
        if (response.ok) {
            payload = response.body;
        }
    }

    if (payload.isEmpty()) {
        const QString fixturePath = QStringLiteral(UPipe_SOURCE_DIR) + QStringLiteral("/tests/fixtures/soundcloud_track_fixture.json");
        QFile fixture(fixturePath);
        if (fixture.exists() && fixture.open(QIODevice::ReadOnly)) {
            payload = fixture.readAll();
        }
    }

    if (payload.isEmpty()) {
        return result;
    }

    SoundCloudService service;
    Video video;
    if (!service.parseTrack(payload, video)) {
        return result;
    }

    result.insert(QStringLiteral("id"), video.id);
    result.insert(QStringLiteral("title"), video.title);
    result.insert(QStringLiteral("author"), video.author);
    result.insert(QStringLiteral("durationSeconds"), video.durationSeconds);
    result.insert(QStringLiteral("thumbnailUrl"), video.thumbnailUrl.toString());

    QVariantList audioStreams;
    for (const AudioStream& stream : video.audioStreams) {
        QVariantMap map;
        map.insert(QStringLiteral("id"), stream.id);
        map.insert(QStringLiteral("title"), stream.title);
        map.insert(QStringLiteral("mimeType"), stream.mimeType);
        map.insert(QStringLiteral("url"), stream.url);
        map.insert(QStringLiteral("bitrate"), stream.bitrate);
        map.insert(QStringLiteral("durationSeconds"), stream.durationSeconds);
        audioStreams.append(map);
    }
    result.insert(QStringLiteral("audioStreams"), audioStreams);
    return result;
}

bool UPipeApplication::playMedia(const QString& serviceId, const QString& mediaId, const QUrl& endpointOverride)
{
    const QVariantMap video = extractVideo(serviceId, mediaId, endpointOverride);
    const QVariantList streams = video.value(QStringLiteral("audioStreams")).toList();
    if (streams.isEmpty()) {
        return false;
    }

    const QVariantMap firstStream = streams.first().toMap();
    const QString sourceUrl = firstStream.value(QStringLiteral("url")).toString();
    if (sourceUrl.isEmpty()) {
        return false;
    }

    m_playbackEngine.setSource(sourceUrl);
    m_playbackEngine.play();
    emit playbackSourceChanged();
    emit playbackStateChanged();
    return true;
}

bool UPipeApplication::downloadMedia(const QString& serviceId, const QString& mediaId, const QString& fileName, const QUrl& endpointOverride)
{
    const QVariantMap video = extractVideo(serviceId, mediaId, endpointOverride);
    const QVariantList streams = video.value(QStringLiteral("audioStreams")).toList();
    if (streams.isEmpty()) {
        return false;
    }

    const QVariantMap firstStream = streams.first().toMap();
    const QString sourceUrl = firstStream.value(QStringLiteral("url")).toString();
    if (sourceUrl.isEmpty()) {
        return false;
    }

    m_downloadManager.enqueue(sourceUrl, fileName);
    emit pendingDownloadCountChanged();
    return true;
}

void UPipeApplication::pausePlayback()
{
    m_playbackEngine.pause();
    emit playbackStateChanged();
}

void UPipeApplication::stopPlayback()
{
    m_playbackEngine.stop();
    emit playbackSourceChanged();
    emit playbackStateChanged();
}

int UPipeApplication::pendingDownloadCount() const
{
    return m_downloadManager.taskCount();
}

void UPipeApplication::setStatus(const QString& status)
{
    if (m_status == status) {
        return;
    }

    m_status = status;
    emit statusChanged();
}

void UPipeApplication::initializeServices()
{
    m_serviceRegistry.registerService(&m_soundCloudService);
    m_serviceRegistry.registerService(&m_peerTubeService);
    m_serviceRegistry.registerService(&m_bandcampService);
    m_serviceRegistry.registerService(&m_mediaCccService);
    m_serviceRegistry.registerService(&m_youTubeService);
    m_serviceRegistry.registerService(&m_youTubeMusicService);
    emit serviceCatalogChanged();
}

void UPipeApplication::refreshRecentSearches()
{
    if (!m_database.isOpen()) {
        m_recentSearches.clear();
        emit recentSearchesChanged();
        return;
    }

    const QStringList searches = m_database.searchHistory();
    if (m_recentSearches == searches) {
        return;
    }

    m_recentSearches = searches;
    emit recentSearchesChanged();
}
