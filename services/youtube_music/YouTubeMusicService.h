#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

#include "models/MediaModels.h"
#include "services/ServiceInterface.h"

class YouTubeMusicService : public ServiceInterface
{
public:
    QString serviceName() const override;
    QString serviceId() const override;
    bool supportsSearch() const override;
    bool supportsVideoDetails() const override;
    bool supportsStreamExtraction() const override;
    bool canHandleUrl(const QString& url) const override;

    bool parseSearch(const QByteArray& payload, QList<SearchResult>& results) const override;
};
