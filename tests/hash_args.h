// "md5,blake3" -> HashAlgorithms, for the headless test tools.
#pragma once

#include "core/Types.h"

inline dfir::HashAlgorithms hashesFromArg(const char *arg)
{
    const QStringList names = QString::fromLocal8Bit(arg).toLower().split(QLatin1Char(','), Qt::SkipEmptyParts);
    dfir::HashAlgorithms h;
    h.md5 = names.contains(QStringLiteral("md5"));
    h.sha1 = names.contains(QStringLiteral("sha1"));
    h.sha256 = names.contains(QStringLiteral("sha256"));
    h.blake3 = names.contains(QStringLiteral("blake3"));
    return h;
}
