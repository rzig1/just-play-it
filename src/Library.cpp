#include "Library.h"
#include "Fuzzy.h"
#include "Paths.h"
#include <QCollator>
#include <QDataStream>
#include <QDateTime>
#include <QDirIterator>
#include <QSaveFile>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QtConcurrent>
#include <taglib/fileref.h>
#include <taglib/tag.h>

static constexpr quint32 CacheMagic = 0x4a504931; // "JPI1"
static Library *s_library = nullptr;
Library *Library::self() { return s_library; }

static QString text(const TagLib::String &s) { return QString::fromStdWString(s.toWString()).trimmed(); }

static MediaMeta readTags(const QString &path)
{
    MediaMeta meta;
    const TagLib::FileRef file(QFile::encodeName(path).constData(), true, TagLib::AudioProperties::Fast);
    if (file.isNull()) return meta;
    if (const auto *tag = file.tag()) meta = {text(tag->title()), text(tag->artist()), text(tag->album())};
    if (const auto *props = file.audioProperties()) meta.duration = props->lengthInMilliseconds() / 1000.0;
    return meta;
}

static bool saveCache(const QList<MediaEntry> &entries)
{
    QSaveFile file(Paths::cache("library.db"));
    if (!file.open(QIODevice::WriteOnly)) return false;
    QDataStream out(&file);
    out.setVersion(QDataStream::Qt_6_5);
    out << CacheMagic << quint32(entries.size());
    for (const auto &e : entries)
        out << e.path << e.meta.title << e.meta.artist << e.meta.album << e.meta.duration << e.stamp << qint32(e.kind);
    return file.commit();
}

Library::Library(Owned)
{
    s_library = this;
    QSettings conf(Paths::config("config.ini"), QSettings::IniFormat);
    m_roots = conf.value("library/folders",
                         QStringList{QStandardPaths::writableLocation(QStandardPaths::MusicLocation),
                                     QStandardPaths::writableLocation(QStandardPaths::MoviesLocation)})
                  .toStringList();
    m_roots.removeAll(QString());
    m_roots.removeDuplicates();
    m_roots.removeAll(QDir::homePath()); // XDG falls back to $HOME when a folder is unset
    loadCache();
    rescan();
}

Library::~Library()
{
    *m_cancel = true;
    s_library = nullptr;
}

void Library::loadCache()
{
    QFile file(Paths::cache("library.db"));
    if (!file.open(QIODevice::ReadOnly)) return;
    QDataStream in(&file);
    in.setVersion(QDataStream::Qt_6_5);
    quint32 magic = 0, size = 0;
    in >> magic >> size;
    if (magic != CacheMagic) return;
    QList<MediaEntry> entries;
    for (quint32 i = 0; i < size && in.status() == QDataStream::Ok; ++i) {
        MediaEntry e;
        qint32 kind = 0;
        in >> e.path >> e.meta.title >> e.meta.artist >> e.meta.album >> e.meta.duration >> e.stamp >> kind;
        e.kind = kind;
        if (in.status() == QDataStream::Ok) entries << e;
    }
    adopt(std::move(entries));
}

void Library::rescan()
{
    if (m_scanning) { m_again = true; return; }
    m_scanning = true;
    emit scanningChanged();

    QHash<QString, MediaEntry> known;
    for (const auto &e : std::as_const(m_entries)) known.insert(e.path, e);

    QtConcurrent::run([roots = m_roots, known, cancel = m_cancel, playlists = Paths::config("playlists")] {
        QThread::currentThread()->setPriority(QThread::LowPriority);
        QList<MediaEntry> found;
        QSet<QString> seen;
        for (const QString &root : roots + QStringList{playlists}) {
            QDirIterator it(root, QDir::Files | QDir::Readable, QDirIterator::Subdirectories);
            while (it.hasNext() && !*cancel) {
                const QFileInfo info = it.nextFileInfo();
                const QString path = info.filePath();
                const auto kind = Paths::kindOf(path);
                if (kind == Paths::Kind::Other || seen.contains(path)) continue;
                seen.insert(path);
                const qint64 stamp = info.lastModified().toSecsSinceEpoch();
                if (const auto old = known.constFind(path); old != known.cend() && old->stamp == stamp) {
                    found << *old;
                    continue;
                }
                MediaEntry e{path, {}, stamp, int(kind)};
                if (kind != Paths::Kind::Playlist) e.meta = readTags(path);
                found << e;
            }
        }
        QCollator order;
        order.setNumericMode(true);
        order.setCaseSensitivity(Qt::CaseInsensitive);
        std::sort(found.begin(), found.end(), [&](const MediaEntry &a, const MediaEntry &b) {
            return order.compare(a.path, b.path) < 0;
        });
        if (!*cancel) saveCache(found);
        return found;
    }).then(this, [this](const QList<MediaEntry> &found) {
        adopt(found);
        m_scanning = false;
        emit scanningChanged();
        if (std::exchange(m_again, false)) rescan();
    });
}

void Library::adopt(QList<MediaEntry> entries)
{
    m_entries = std::move(entries);
    m_byPath.clear();
    QSet<QString> folders;
    for (qsizetype i = 0; i < m_entries.size(); ++i) {
        m_byPath.insert(m_entries[i].path, i);
        folders.insert(QFileInfo(m_entries[i].path).path());
    }
    m_folders = QStringList(folders.cbegin(), folders.cend());
    m_folders.sort();
    rebuild();
    if (Player::self()) Player::self()->queue()->refreshMeta();
    emit indexed();
}

void Library::rebuild()
{
    const QString needle = Fuzzy::fold(m_filter);
    QList<qsizetype> shown;
    for (qsizetype i = 0; i < m_entries.size(); ++i) {
        const MediaEntry &e = m_entries[i];
        if (Paths::kindName(Paths::Kind(e.kind)) != m_kind) continue;
        if (!needle.isEmpty()
            && Fuzzy::score(needle, Fuzzy::fold(Paths::displayName(e.path) + u' ' + e.meta.title + u' ' + e.meta.artist
                                                + u' ' + e.meta.album)) < 0)
            continue;
        shown << i;
    }
    beginResetModel();
    m_shown = shown;
    endResetModel();
    emit countChanged();
}

void Library::setKind(const QString &k) { if (k != m_kind) { m_kind = k; rebuild(); emit filterChanged(); } }
void Library::setFilter(const QString &f) { if (f != m_filter) { m_filter = f; rebuild(); emit filterChanged(); } }

const MediaMeta *Library::meta(const QString &path) const
{
    const auto it = m_byPath.constFind(path);
    return it == m_byPath.cend() ? nullptr : &m_entries[*it].meta;
}

void Library::setRoots(const QStringList &roots)
{
    m_roots = roots;
    QSettings(Paths::config("config.ini"), QSettings::IniFormat).setValue("library/folders", roots);
    emit rootsChanged();
    rescan();
}
void Library::addRoot(const QString &folder)
{
    const QString path = Paths::normalise(folder);
    if (!m_roots.contains(path) && QFileInfo(path).isDir()) setRoots(m_roots + QStringList{path});
}
void Library::removeRoot(const QString &folder)
{
    QStringList roots = m_roots;
    if (roots.removeAll(folder)) setRoots(roots);
}

QStringList Library::paths() const
{
    QStringList out;
    for (qsizetype i : m_shown) out << m_entries[i].path;
    return out;
}
QString Library::pathAt(int row) const { return row >= 0 && row < m_shown.size() ? m_entries[m_shown[row]].path : QString(); }

QHash<int, QByteArray> Library::roleNames() const
{
    return {{PathRole, "path"}, {TitleRole, "title"}, {SubtitleRole, "subtitle"}, {KindRole, "kind"}, {DurationRole, "duration"}};
}

QVariant Library::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) return {};
    const MediaEntry &e = m_entries[m_shown[index.row()]];
    switch (role) {
    case PathRole: return e.path;
    case TitleRole: return e.meta.title.isEmpty() ? Paths::displayName(e.path) : e.meta.title;
    case SubtitleRole: {
        QStringList parts{e.meta.artist, e.meta.album};
        parts.removeAll(QString());
        return parts.isEmpty() ? QFileInfo(e.path).dir().dirName() : parts.join(u", ");
    }
    case KindRole: return Paths::kindName(Paths::Kind(e.kind));
    case DurationRole: return e.meta.duration > 0 ? Paths::formatTime(e.meta.duration) : QString();
    }
    return {};
}
