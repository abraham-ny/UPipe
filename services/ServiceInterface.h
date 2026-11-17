#pragma once

#include <QByteArray>
#include <QString>

#include "models/MediaModels.h"

class ServiceInterface
{
public:
    virtual ~ServiceInterface() = default;

    virtual QString serviceName() const = 0;
    virtual QString serviceId() const = 0;
    virtual bool supportsSearch() const = 0;
    virtual bool supportsVideoDetails() const = 0;
    virtual bool supportsStreamExtraction() const = 0;
    virtual bool canHandleUrl(const QString& url) const = 0;
    virtual bool parseSearch(const QByteArray& payload, QList<SearchResult>& results) const = 0;
};
