#pragma once

#include <QString>

namespace upipe::parse
{
int toInt(const QString& value, int fallback = 0);
QString normalizeUrl(const QString& url);
QString trimmedText(const QString& value);
}
