#include "services/youtube_music/YouTubeMusicService.h"

QString YouTubeMusicService::serviceName() const
{
    return QStringLiteral("YouTube Music");
}

QString YouTubeMusicService::serviceId() const
{
    return QStringLiteral("youtube_music");
}

bool YouTubeMusicService::supportsSearch() const
{
    return false;
}

bool YouTubeMusicService::supportsVideoDetails() const
{
    return false;
}

bool YouTubeMusicService::supportsStreamExtraction() const
{
    return false;
}

bool YouTubeMusicService::canHandleUrl(const QString& url) const
{
    const QString lower = url.toLower();
    return lower.contains(QStringLiteral("music.youtube.com"));
}

bool YouTubeMusicService::parseSearch(const QByteArray& payload, QList<SearchResult>& results) const
{
    Q_UNUSED(payload);
    results.clear();
    return false;
}
