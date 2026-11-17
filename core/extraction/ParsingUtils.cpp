#include "core/extraction/ParsingUtils.h"

int upipe::parse::toInt(const QString& value, int fallback)
{
    if (value.isEmpty()) {
        return fallback;
    }

    bool ok = false;
    const int parsed = value.toInt(&ok);
    return ok ? parsed : fallback;
}

QString upipe::parse::normalizeUrl(const QString& url)
{
    if (url.trimmed().isEmpty()) {
        return QString();
    }

    return url.trimmed();
}

QString upipe::parse::trimmedText(const QString& value)
{
    return value.trimmed();
}
