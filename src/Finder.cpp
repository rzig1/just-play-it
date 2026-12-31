#include "Finder.h"
#include "Browser.h"
#include "Fuzzy.h"
#include "Library.h"
#include "Paths.h"
#include "Streams.h"
#include <QDir>
#include <QFileInfo>
#include <QSet>

static constexpr int MaxResults = 60;
static Finder *s_finder = nullptr;
Finder *Finder::self() { return s_finder; }
Finder::Finder(Owned) { s_finder = this; }

void Finder::setCommands(const QVariantList &c) { m_commands = c; emit commandsChanged(); }

void Finder::refresh()
{
    m_pool.clear();
    const auto add = [this](const QString &kind, const QString &title, const QString &subtitle, const QString &path,
                            int index = -1, const QString &extra = {}) {
        m_pool.append({kind, title, subtitle, path, index, Fuzzy::fold(title + u' ' + extra)});
    };
    for (int i = 0; i < m_commands.size(); ++i) {
        const QVariantMap c = m_commands[i].toMap();
        add("command", c.value("name").toString(), c.value("keys").toString(), {}, i);
    }
    QSet<QString> seen;
    const auto &queue = Player::self()->queue()->items();
    for (int i = 0; i < queue.size(); ++i) {
        const auto *meta = Library::self()->meta(queue[i].path);
        const QString name = Paths::displayName(queue[i].path);
        add("queue", meta && !meta->title.isEmpty() ? meta->title : name, tr("In queue"), queue[i].path, i, name);
        seen.insert(queue[i].path);
    }
    for (const MediaEntry &e : Library::self()->entries()) {
        if (seen.contains(e.path)) continue;
        seen.insert(e.path);
        const QString name = Paths::displayName(e.path);
        const QString where = QFileInfo(e.path).dir().dirName();
        add(Paths::kindName(Paths::Kind(e.kind)), e.meta.title.isEmpty() ? name : e.meta.title,
            e.meta.artist.isEmpty() ? where : e.meta.artist, e.path, -1, e.meta.artist + u' ' + e.meta.album + u' ' + name);
    }
    QStringList folders = Library::self()->folders();
    const Browser *browser = Browser::self();
    for (int i = 0; i < browser->count(); ++i) {
        const auto idx = browser->index(i);
        const QString path = idx.data(Browser::PathRole).toString(), kind = idx.data(Browser::KindRole).toString();
        if (kind == u"folder") folders << path;
        else if (!seen.contains(path)) add(kind, Paths::displayName(path), QFileInfo(path).dir().dirName(), path);
    }
    folders.removeDuplicates();
    QString home = QDir::homePath();
    for (const QString &f : std::as_const(folders))
        add("folder", QFileInfo(f).fileName(), f.startsWith(home + u'/') ? u'~' + f.mid(home.size()) : f, f);
    const auto &streams = Streams::self()->entries();
    for (int i = 0; i < streams.size(); ++i) add("stream", streams[i].name, streams[i].url, streams[i].url, i, streams[i].url);
    search();
}

void Finder::setQuery(const QString &q)
{
    if (q == m_query) return;
    m_query = q;
    search();
}

void Finder::search()
{
    QList<Item> results;
    const QString text = m_query.trimmed();
    if (Streams::self()->valid(text)) {
        results.append({"stream", tr("Play this address"), text, text, -1, {}, 0});
    } else if (text.startsWith(u'/') || text.startsWith(u"~")) {
        const QString path = Paths::normalise(text);
        if (const QFileInfo info(path); info.exists())
            results.append({info.isDir() ? "folder" : Paths::kindName(Paths::kindOf(path)),
                            info.isDir() ? tr("Open this folder") : tr("Play this file"), path, path, -1, {}, 0});
    }
    const QString needle = Fuzzy::fold(text);
    for (const Item &item : std::as_const(m_pool)) {
        if (needle.isEmpty()) { // nothing typed yet: show the commands
            if (item.kind == u"command") results << item;
            continue;
        }
        const int s = Fuzzy::score(needle, item.key);
        if (s < 0) continue;
        results << item;
        results.last().score = s;
    }
    const auto better = [](const Item &a, const Item &b) { return a.score > b.score; };
    if (!needle.isEmpty() && results.size() > 1) {
        // Direct open (score 0) must stay on top.
        const auto from = results.begin() + (results.first().score == 0 ? 1 : 0);
        std::stable_sort(from, results.end(), better);
    }
    if (results.size() > MaxResults) results.resize(MaxResults);
    beginResetModel();
    m_results = results;
    endResetModel();
    emit queryChanged();
}

QHash<int, QByteArray> Finder::roleNames() const
{
    return {{PathRole, "path"}, {TitleRole, "title"}, {SubtitleRole, "subtitle"}, {KindRole, "kind"}, {IndexRole, "target"}};
}

QVariant Finder::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) return {};
    const Item &item = m_results[index.row()];
    switch (role) {
    case PathRole: return item.path;
    case TitleRole: return item.title;
    case SubtitleRole: return item.subtitle;
    case KindRole: return item.kind;
    case IndexRole: return item.index;
    }
    return {};
}

QVariantMap Finder::at(int row) const
{
    if (row < 0 || row >= m_results.size()) return {};
    const Item &i = m_results[row];
    return {{"kind", i.kind}, {"path", i.path}, {"index", i.index}, {"title", i.title}};
}
