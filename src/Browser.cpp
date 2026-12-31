#include "Browser.h"
#include "Library.h"
#include "Paths.h"
#include <QCollator>
#include <QDir>
#include <QDirIterator>
#include <QLocale>
#include <QSettings>
#include <QtConcurrent>

static Browser *s_browser = nullptr;
Browser *Browser::self() { return s_browser; }

Browser::Browser(Owned)
{
    s_browser = this;
    const QString last = QSettings(Paths::config("config.ini"), QSettings::IniFormat).value("browser/folder").toString();
    setFolder(!last.isEmpty() && QFileInfo(last).isDir() ? last : QDir::homePath());
}

void Browser::setFolder(const QString &folder)
{
    const QString path = Paths::normalise(folder);
    if (path == m_folder) return;
    if (!QFileInfo(path).isReadable()) {
        if (Player::self()) emit Player::self()->notice(tr("Can't open folder “%1”").arg(path));
        return;
    }
    m_cameFrom = std::exchange(m_folder, path);
    QSettings(Paths::config("config.ini"), QSettings::IniFormat).setValue("browser/folder", path);
    beginResetModel();
    m_entries.clear();
    endResetModel();
    m_loading = true;
    emit folderChanged();
    emit loadingChanged();

    QtConcurrent::run([path] {
        QList<Entry> found;
        QDirIterator it(path, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Readable);
        while (it.hasNext()) {
            const QFileInfo info = it.nextFileInfo();
            const auto kind = info.isDir() ? Paths::Kind::Folder : Paths::kindOf(info.fileName());
            if (kind != Paths::Kind::Other) found.append({info.filePath(), info.fileName(), int(kind), info.size()});
        }
        QCollator order;
        order.setNumericMode(true);
        order.setCaseSensitivity(Qt::CaseInsensitive);
        std::sort(found.begin(), found.end(), [&](const Entry &a, const Entry &b) {
            const bool da = a.kind == int(Paths::Kind::Folder), db = b.kind == int(Paths::Kind::Folder);
            return da != db ? da : order.compare(a.name, b.name) < 0;
        });
        return found;
    }).then(this, [this, generation = ++m_generation](const QList<Entry> &found) {
        if (generation != m_generation) return; // the user already moved on
        beginResetModel();
        m_entries = found;
        endResetModel();
        m_landing = 0;
        for (qsizetype i = 0; i < found.size(); ++i)
            if (found[i].path == m_cameFrom) m_landing = int(i);
        m_loading = false;
        emit loadingChanged();
    });
}

QVariantList Browser::crumbs() const
{
    QVariantList out;
    for (QDir dir(m_folder);;) {
        const bool home = dir.path() == QDir::homePath();
        out.prepend(QVariantMap{{"name", home ? tr("Home") : dir.isRoot() ? tr("Computer") : dir.dirName()}, {"path", dir.path()}});
        if (home || dir.isRoot() || !dir.cdUp()) break;
    }
    return out;
}

void Browser::up()
{
    QDir dir(m_folder);
    if (dir.cdUp()) setFolder(dir.path());
}

void Browser::activate(int row)
{
    if (row < 0 || row >= m_entries.size()) return;
    const Entry e = m_entries[row];
    if (e.kind == int(Paths::Kind::Folder)) setFolder(e.path);
    else if (e.kind == int(Paths::Kind::Playlist)) Player::self()->open({e.path});
    else Player::self()->open(files(), Player::Replace, e.path);
}

QStringList Browser::files() const
{
    QStringList out;
    for (const Entry &e : m_entries)
        if (e.kind == int(Paths::Kind::Audio) || e.kind == int(Paths::Kind::Video)) out << e.path;
    return out;
}

QHash<int, QByteArray> Browser::roleNames() const
{
    return {{PathRole, "path"}, {TitleRole, "title"}, {SubtitleRole, "subtitle"}, {KindRole, "kind"}, {DurationRole, "duration"}};
}

QVariant Browser::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) return {};
    const Entry &e = m_entries[index.row()];
    switch (role) {
    case PathRole: return e.path;
    case TitleRole: return e.name;
    case SubtitleRole: return e.kind == int(Paths::Kind::Folder) ? QString() : QLocale().formattedDataSize(e.size);
    case KindRole: return Paths::kindName(Paths::Kind(e.kind));
    case DurationRole:
        if (const auto *m = Library::self()->meta(e.path); m && m->duration > 0) return Paths::formatTime(m->duration);
        return QString();
    }
    return {};
}
