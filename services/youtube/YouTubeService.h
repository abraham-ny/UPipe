#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

#include "models/MediaModels.h"
#include "services/ServiceInterface.h"

class YouTubeService : public ServiceInterface
{
public:
    QString serviceName() const override;
    QString serviceId() const override;
    bool supportsSearch() const override;
    bool supportsVideoDetails() const override;
    bool supportsStreamExtraction() const override;
    bool canHandleUrl(const QString& url) const override;

    bool parseSearch(const QByteArray& payload, QList<SearchResult>& results) const override;
    bool parseVideo(const QByteArray& payload, Video& video) const;
    // page 1 = results 1-10, page 2 = results 11-20, ...
    bool search(const QString& query, QList<SearchResult>& results, QString* errorMessage = nullptr, int page = 1) const;
    bool extractVideo(const QString& videoId, Video& video) const;
    bool extractMediaUrl(const QString& mediaUrl, Video& video, QString* errorMessage = nullptr) const;
};
