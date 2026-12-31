#pragma once
#include <QString>
#include <QStringList>

// XDG locations and media-type rules shared by every module.
namespace Paths {
QString config(const QString &leaf = {}); // ~/.config/just-play-it/…
QString cache(const QString &leaf = {});  // ~/.cache/just-play-it/…

enum class Kind { Other, Audio, Video, Playlist, Folder };
Kind kindOf(const QString &path);
QString kindName(Kind kind);

bool isUrl(const QString &s);
// Turns CLI args, file:// URLs, ~ and relative paths into absolute paths; leaves network URLs alone.
QString normalise(const QString &input);
QString displayName(const QString &pathOrUrl);
QString formatTime(double seconds);

// Media files below a folder, in natural order. Blocking: call from a worker thread.
QStringList mediaUnder(const QString &folder);
// Stable cache key that changes when the file does.
QString cacheKey(const QString &path);
}
