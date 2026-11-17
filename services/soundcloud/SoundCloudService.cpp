#include "services/soundcloud/SoundCloudService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QVariant>

namespace
{
QString normalizedStreamUrl(const QString& streamUrl)
{
    if (streamUrl.isEmpty()) {
        return QString();
    }

    QString url = streamUrl;
    if (!url.contains(QStringLiteral("?"))) {
        url.append(QStringLiteral("?client_id=demo"));
    } else {
        url.append(QStringLiteral("&client_id=demo"));
    }
    return url;
}
}

QString SoundCloudService::serviceName() const
{
    return QStringLiteral("SoundCloud");
}

QString SoundCloudService::serviceId() const
{
    return QStringLiteral("soundcloud");
}

bool SoundCloudService::supportsSearch() const
{
    return true;
}

bool SoundCloudService::supportsVideoDetails() const
{
    return false;
}

bool SoundCloudService::supportsStreamExtraction() const
{
    return true;
}

bool SoundCloudService::canHandleUrl(const QString& url) const
{
    const QString lower = url.toLower();
    return lower.contains(QStringLiteral("soundcloud.com")) || lower.contains(QStringLiteral("api.soundcloud.com"));
}

bool SoundCloudService::parseTrack(const QByteArray& payload, Video& video) const
{
    const QJsonDocument document = QJsonDocument::fromJson(payload);
    if (!document.isObject()) {
        return false;
    }

    const QJsonObject root = document.object();
    const QString title = root.value(QStringLiteral("title")).toString();
    if (title.isEmpty()) {
        return false;
    }

    video.id = QString::number(root.value(QStringLiteral("id")).toVariant().toLongLong());
    video.title = title;
    video.description.clear();

    const QJsonValue userValue = root.value(QStringLiteral("user"));
    if (userValue.isObject()) {
        video.author = userValue.toObject().value(QStringLiteral("username")).toString();
    }
    if (video.author.isEmpty()) {
        video.author = root.value(QStringLiteral("user_name")).toString();
    }

    const int durationMs = root.value(QStringLiteral("duration")).toInt();
    video.durationSeconds = std::max(0, durationMs / 1000);

    const QString artworkUrl = root.value(QStringLiteral("artwork_url")).toString();
    if (!artworkUrl.isEmpty()) {
        video.thumbnailUrl = QUrl(artworkUrl);
    }

    const QString streamUrl = root.value(QStringLiteral("stream_url")).toString();
    if (!streamUrl.isEmpty()) {
        AudioStream stream;
        stream.id = video.id;
        stream.title = video.title;
        stream.mimeType = QStringLiteral("audio/mpeg");
        stream.url = normalizedStreamUrl(streamUrl);
        stream.durationSeconds = video.durationSeconds;
        stream.bitrate = 128000;
        video.audioStreams.append(stream);
    }

    return !video.audioStreams.isEmpty();
}

bool SoundCloudService::parseSearch(const QByteArray& payload, QList<SearchResult>& results) const
{
    const QJsonDocument document = QJsonDocument::fromJson(payload);
    if (!document.isObject()) {
        return false;
    }

    const QJsonValue collectionValue = document.object().value(QStringLiteral("collection"));
    if (!collectionValue.isArray()) {
        return false;
    }

    const QJsonArray collection = collectionValue.toArray();
    results.clear();
    for (const QJsonValue& item : collection) {
        if (!item.isObject()) {
            continue;
        }

        const QJsonObject object = item.toObject();
        SearchResult searchResult;
        searchResult.id = QString::number(object.value(QStringLiteral("id")).toVariant().toLongLong());
        searchResult.title = object.value(QStringLiteral("title")).toString();
        searchResult.author = object.value(QStringLiteral("user")).toObject().value(QStringLiteral("username")).toString();
        searchResult.type = QStringLiteral("track");
        searchResult.url = QUrl(object.value(QStringLiteral("permalink_url")).toString());
        searchResult.thumbnailUrl = QUrl(object.value(QStringLiteral("artwork_url")).toString());
        results.append(searchResult);
    }

    return !results.isEmpty();
}
