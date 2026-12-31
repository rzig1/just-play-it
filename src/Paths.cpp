#include "Paths.h"
#include <QCollator>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>

namespace Paths {

static QString rooted(QStandardPaths::StandardLocation where, const QString &leaf)
{
    const QString file = QStandardPaths::writableLocation(where) + u"/just-play-it"
        + (leaf.isEmpty() ? QString() : u'/' + leaf);
    QDir().mkpath(leaf.isEmpty() ? file : QFileInfo(file).path());
    return file;
}

QString config(const QString &leaf) { return rooted(QStandardPaths::GenericConfigLocation, leaf); }
QString cache(const QString &leaf) { return rooted(QStandardPaths::GenericCacheLocation, leaf); }

Kind kindOf(const QString &path)
{
    static const QSet<QString> audio{"flac", "mp3", "wav", "ogg", "oga", "opus", "m4a", "m4b", "aac", "wma",
                                     "aiff", "aif", "alac", "ape", "wv", "mka", "ac3", "dts", "mpc", "tta", "dsf"};
    static const QSet<QString> video{"mp4", "mkv", "webm", "avi", "mov", "m4v", "wmv", "flv", "mpg", "mpeg",
                                     "ts", "m2ts", "mts", "ogv", "3gp", "vob", "rmvb", "asf", "divx"};
    static const QSet<QString> playlist{"m3u", "m3u8", "pls", "cue"};
    const QString ext = path.mid(path.lastIndexOf(u'.') + 1).toLower();
    if (audio.contains(ext)) return Kind::Audio;
    if (video.contains(ext)) return Kind::Video;
    if (playlist.contains(ext)) return Kind::Playlist;
    return Kind::Other;
}

QString kindName(Kind kind)
{
    switch (kind) {
    case Kind::Audio: return "audio";
    case Kind::Video: return "video";
    case Kind::Playlist: return "playlist";
    case Kind::Folder: return "folder";
    default: return "other";
    }
}

bool isUrl(const QString &s) { return s.contains(QLatin1String("://")); }

QString normalise(const QString &input)
{
    if (input.startsWith(QLatin1String("file:"))) return QDir::cleanPath(QUrl(input).toLocalFile());
    if (isUrl(input)) return input;
    if (input == u"~" || input.startsWith(QLatin1String("~/"))) return QDir::cleanPath(QDir::homePath() + input.mid(1));
    return QDir::cleanPath(QDir::current().absoluteFilePath(input));
}

QString displayName(const QString &p)
{
    if (isUrl(p)) {
        const QUrl url(p);
        const QString leaf = url.fileName();
        return leaf.isEmpty() ? url.host() : leaf + QStringLiteral(" (") + url.host() + u')';
    }
    const QFileInfo info(p);
    return kindOf(p) == Kind::Other ? info.fileName() : info.completeBaseName();
}

QString formatTime(double seconds)
{
    if (!(seconds >= 0) || seconds > 3.6e6) return "0:00";
    const int t = int(seconds);
    return t >= 3600 ? QString::asprintf("%d:%02d:%02d", t / 3600, t / 60 % 60, t % 60)
                     : QString::asprintf("%d:%02d", t / 60, t % 60);
}

QStringList mediaUnder(const QString &folder)
{
    QStringList out;
    QDirIterator it(folder, QDir::Files | QDir::Readable, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString path = it.next();
        const Kind kind = kindOf(path);
        if (kind == Kind::Audio || kind == Kind::Video) out << path;
    }
    QCollator order;
    order.setNumericMode(true);
    order.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(out.begin(), out.end(), order);
    return out;
}

QString cacheKey(const QString &path)
{
    const QFileInfo info(path);
    const QString id = path + u'|' + QString::number(info.size()) + u'|'
        + QString::number(info.lastModified().toSecsSinceEpoch());
    return QString::fromLatin1(QCryptographicHash::hash(id.toUtf8(), QCryptographicHash::Sha1).toHex());
}
}
