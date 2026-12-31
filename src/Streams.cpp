#include "Streams.h"
#include "Paths.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUrl>

static Streams *s_streams = nullptr;
Streams *Streams::self() { return s_streams; }

Streams::Streams(Owned)
{
    s_streams = this;
    QFile file(Paths::config("streams.json"));
    if (!file.open(QIODevice::ReadOnly)) return;
    for (const auto &v : QJsonDocument::fromJson(file.readAll()).array()) {
        const QString url = v[QLatin1String("url")].toString();
        if (valid(url)) m_entries.append({v[QLatin1String("name")].toString(), url});
    }
}

void Streams::save() const
{
    QJsonArray array;
    for (const Entry &e : m_entries) array.append(QJsonObject{{"name", e.name}, {"url", e.url}});
    QSaveFile file(Paths::config("streams.json"));
    if (file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(array).toJson()) >= 0 && file.commit()) return;
    emit Player::self()->notice(tr("Couldn't save your streams"));
}

bool Streams::valid(const QString &text) const
{
    static const QStringList schemes{"http", "https", "rtsp", "rtsps", "rtmp", "rtmps", "mms", "srt", "udp", "rtp", "ftp"};
    const QUrl url(text.trimmed());
    return url.isValid() && schemes.contains(url.scheme().toLower()) && !url.host().isEmpty();
}

bool Streams::add(const QString &name, const QString &text)
{
    const QString url = text.trimmed();
    if (!valid(url)) return false;
    for (const Entry &e : std::as_const(m_entries)) if (e.url == url) return true;
    beginInsertRows({}, count(), count());
    m_entries.append({name.trimmed().isEmpty() ? QUrl(url).host() : name.trimmed(), url});
    endInsertRows();
    save();
    emit changed();
    return true;
}

void Streams::remove(int row)
{
    if (row < 0 || row >= count()) return;
    beginRemoveRows({}, row, row);
    m_entries.removeAt(row);
    endRemoveRows();
    save();
    emit changed();
}

void Streams::play(int row) { if (row >= 0 && row < count()) Player::self()->open({m_entries[row].url}); }

QHash<int, QByteArray> Streams::roleNames() const
{
    return {{PathRole, "path"}, {TitleRole, "title"}, {SubtitleRole, "subtitle"}, {KindRole, "kind"}, {DurationRole, "duration"}};
}

QVariant Streams::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) return {};
    const Entry &e = m_entries[index.row()];
    switch (role) {
    case TitleRole: return e.name;
    case PathRole:
    case SubtitleRole: return e.url;
    case KindRole: return "stream";
    case DurationRole: return QString();
    }
    return {};
}
