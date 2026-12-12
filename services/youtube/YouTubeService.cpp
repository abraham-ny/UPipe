#include "services/youtube/YouTubeService.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QUrl>
#include <QVariant>

QString YouTubeService::serviceName() const
{
    return QStringLiteral("YouTube");
}

QString YouTubeService::serviceId() const
{
    return QStringLiteral("youtube");
}

bool YouTubeService::supportsSearch() const
{
    return true;
}

bool YouTubeService::supportsVideoDetails() const
{
    return true;
}

bool YouTubeService::supportsStreamExtraction() const
{
    return true;
}

bool YouTubeService::canHandleUrl(const QString& url) const
{
    const QString lower = url.toLower();
    return lower.contains(QStringLiteral("youtube.com"))
        || lower.contains(QStringLiteral("youtu.be"))
        || lower.contains(QStringLiteral("youtube-nocookie.com"));
}

bool YouTubeService::parseSearch(const QByteArray& payload, QList<SearchResult>& results) const
{
    results.clear();

    auto appendEntry = [&](const QJsonObject& entry) {
        const QString id = entry.value(QStringLiteral("id")).toString();
        const QString title = entry.value(QStringLiteral("title")).toString();
        if (id.isEmpty() || title.isEmpty()) {
            return;
        }

        SearchResult result;
        result.id = id;
        result.title = title;
        result.author = entry.value(QStringLiteral("uploader")).toString();
        result.type = QStringLiteral("video");
        const QString entryUrl = entry.value(QStringLiteral("url")).toString();
        result.url = QUrl(entryUrl.isEmpty()
            ? QStringLiteral("https://www.youtube.com/watch?v=") + id
            : entryUrl);
        result.thumbnailUrl = QUrl(entry.value(QStringLiteral("thumbnail")).toString());
        results.append(result);
    };

    const QJsonDocument document = QJsonDocument::fromJson(payload);
    if (document.isObject()) {
        const QJsonObject root = document.object();
        const QJsonArray entries = root.value(QStringLiteral("entries")).toArray();
        if (!root.value(QStringLiteral("entries")).isUndefined()) {
            if (entries.isEmpty()) {
                return false;
            }
        }
        if (!entries.isEmpty()) {
            for (const QJsonValue& item : entries) {
                if (item.isObject()) {
                    appendEntry(item.toObject());
                }
            }
        } else {
            appendEntry(root);
        }
    } else {
        for (const QByteArray& line : payload.split('\n')) {
            const QJsonDocument lineDocument = QJsonDocument::fromJson(line);
            if (lineDocument.isObject()) {
                appendEntry(lineDocument.object());
            }
        }
    }

    return !results.isEmpty();
}

bool YouTubeService::parseVideo(const QByteArray& payload, Video& video) const
{
    const QJsonDocument document = QJsonDocument::fromJson(payload);
    if (!document.isObject()) {
        return false;
    }

    const QJsonObject root = document.object();
    video.id = root.value(QStringLiteral("id")).toString();
    video.title = root.value(QStringLiteral("title")).toString();
    video.author = root.value(QStringLiteral("uploader")).toString();
    video.description = root.value(QStringLiteral("description")).toString();
    video.channelId = root.value(QStringLiteral("channel_id")).toString();
    video.thumbnailUrl = QUrl(root.value(QStringLiteral("thumbnail")).toString());
    video.durationSeconds = root.value(QStringLiteral("duration")).toInt();
    video.audioStreams.clear();
    video.videoStreams.clear();

    const QJsonArray formats = root.value(QStringLiteral("formats")).toArray();
    for (const QJsonValue& item : formats) {
        if (!item.isObject()) {
            continue;
        }

        const QJsonObject format = item.toObject();
        const QString url = format.value(QStringLiteral("url")).toString();
        if (url.isEmpty()) {
            continue;
        }

        const QString audioCodec = format.value(QStringLiteral("acodec")).toString();
        const QString videoCodec = format.value(QStringLiteral("vcodec")).toString();
        const qint64 exactSize = format.value(QStringLiteral("filesize")).toVariant().toLongLong();
        const qint64 approximateSize = format.value(QStringLiteral("filesize_approx")).toVariant().toLongLong();
        const bool sizeIsApproximate = exactSize <= 0 && approximateSize > 0;
        const qint64 sizeBytes = sizeIsApproximate ? approximateSize : exactSize;
        const QString extension = format.value(QStringLiteral("ext")).toString();
        if (videoCodec == QStringLiteral("none") && !audioCodec.isEmpty() && audioCodec != QStringLiteral("none")) {
            AudioStream stream;
            stream.id = format.value(QStringLiteral("format_id")).toString();
            stream.title = video.title;
            stream.mimeType = extension == QStringLiteral("m4a")
                ? QStringLiteral("audio/mp4")
                : QStringLiteral("audio/webm");
            stream.codec = audioCodec;
            stream.extension = extension;
            stream.url = url;
            stream.bitrate = format.value(QStringLiteral("abr")).toInt();
            stream.sizeBytes = sizeBytes;
            stream.sizeIsApproximate = sizeIsApproximate;
            stream.durationSeconds = video.durationSeconds;
            video.audioStreams.append(stream);
        } else if (!videoCodec.isEmpty() && videoCodec != QStringLiteral("none")) {
            VideoStream stream;
            stream.id = format.value(QStringLiteral("format_id")).toString();
            stream.title = video.title;
            stream.mimeType = extension == QStringLiteral("mp4")
                ? QStringLiteral("video/mp4")
                : QStringLiteral("video/webm");
            stream.videoCodec = videoCodec;
            stream.audioCodec = audioCodec;
            stream.extension = extension;
            stream.url = url;
            stream.width = format.value(QStringLiteral("width")).toInt();
            stream.height = format.value(QStringLiteral("height")).toInt();
            stream.fps = format.value(QStringLiteral("fps")).toInt();
            stream.bitrate = format.value(QStringLiteral("tbr")).toInt();
            stream.sizeBytes = sizeBytes;
            stream.sizeIsApproximate = sizeIsApproximate;
            stream.hasAudio = !audioCodec.isEmpty() && audioCodec != QStringLiteral("none");
            video.videoStreams.append(stream);
        }
    }

    return !video.title.isEmpty()
        && (!video.audioStreams.isEmpty() || !video.videoStreams.isEmpty());
}

bool YouTubeService::extractVideo(const QString& videoId, Video& video) const
{
    return extractMediaUrl(QStringLiteral("https://www.youtube.com/watch?v=") + videoId, video);
}

bool YouTubeService::extractMediaUrl(const QString& mediaUrl, Video& video, QString* errorMessage) const
{
    if (errorMessage) {
        errorMessage->clear();
    }

    QProcess process;
    process.setProcessChannelMode(QProcess::SeparateChannels);
    process.start(QStringLiteral("yt-dlp"), {
        QStringLiteral("--dump-single-json"),
        QStringLiteral("--skip-download"),
        QStringLiteral("--no-playlist"),
        mediaUrl
    });

    if (!process.waitForStarted(5000)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("Could not start yt-dlp: ") + process.errorString();
        }
        return false;
    }
    if (!process.waitForFinished(45000)) {
        process.kill();
        process.waitForFinished(1000);
        if (errorMessage) {
            *errorMessage = QStringLiteral("yt-dlp timed out while extracting media");
        }
        return false;
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        if (errorMessage) {
            *errorMessage = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
        }
        return false;
    }

    if (!parseVideo(process.readAllStandardOutput(), video)) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("yt-dlp returned no playable formats");
        }
        return false;
    }
    return true;
}

bool YouTubeService::search(const QString& query, QList<SearchResult>& results, QString* errorMessage) const
{
    if (errorMessage) {
        errorMessage->clear();
    }

    QProcess process;
    process.setProcessChannelMode(QProcess::SeparateChannels);
    process.start(QStringLiteral("yt-dlp"), {
        QStringLiteral("--dump-single-json"),
        QStringLiteral("--flat-playlist"),
        QStringLiteral("--skip-download"),
        QStringLiteral("ytsearch10:") + query
    });

    if (!process.waitForStarted(5000)) {
        results.clear();
        if (errorMessage) {
            *errorMessage = QStringLiteral("Could not start yt-dlp: ") + process.errorString();
        }
        return false;
    }
    if (!process.waitForFinished(30000)) {
        process.kill();
        process.waitForFinished(1000);
        results.clear();
        if (errorMessage) {
            *errorMessage = QStringLiteral("yt-dlp timed out while fetching YouTube results");
        }
        return false;
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        results.clear();
        if (errorMessage) {
            const QString details = QString::fromLocal8Bit(process.readAllStandardError()).trimmed();
            *errorMessage = details.isEmpty()
                ? QStringLiteral("yt-dlp exited with code ") + QString::number(process.exitCode())
                : details;
        }
        return false;
    }

    return parseSearch(process.readAllStandardOutput(), results);
        if (errorMessage) {
            *errorMessage = QStringLiteral("yt-dlp returned no parseable YouTube results");
        }
}
