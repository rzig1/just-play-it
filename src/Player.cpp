#include "Player.h"
#include "Library.h"
#include "Paths.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <QSaveFile>
#include <QSettings>
#include <QUrl>
#include <QtConcurrent>

using namespace Qt::StringLiterals;

// ---------------------------------------------------------------- mpv_node <-> QVariant

static QVariant fromNode(const mpv_node &n)
{
    switch (n.format) {
    case MPV_FORMAT_STRING: return QString::fromUtf8(n.u.string);
    case MPV_FORMAT_FLAG: return bool(n.u.flag);
    case MPV_FORMAT_INT64: return qint64(n.u.int64);
    case MPV_FORMAT_DOUBLE: return n.u.double_;
    case MPV_FORMAT_NODE_ARRAY: {
        QVariantList list;
        list.reserve(n.u.list->num);
        for (int i = 0; i < n.u.list->num; ++i) list << fromNode(n.u.list->values[i]);
        return list;
    }
    case MPV_FORMAT_NODE_MAP: {
        QVariantMap map;
        for (int i = 0; i < n.u.list->num; ++i)
            map.insert(QString::fromUtf8(n.u.list->keys[i]), fromNode(n.u.list->values[i]));
        return map;
    }
    default: return {};
    }
}

// ---------------------------------------------------------------- QueueModel

QHash<int, QByteArray> QueueModel::roleNames() const
{
    return {{PathRole, "path"}, {TitleRole, "title"}, {SubtitleRole, "subtitle"},
            {CurrentRole, "isCurrent"}, {KindRole, "kind"}, {DurationRole, "duration"}};
}

QVariant QueueModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) return {};
    const Item &item = m_items[index.row()];
    const MediaMeta *meta = Library::self() ? Library::self()->meta(item.path) : nullptr;
    switch (role) {
    case PathRole: return item.path;
    case TitleRole:
        if (meta && !meta->title.isEmpty()) return meta->title;
        return item.title.isEmpty() ? Paths::displayName(item.path) : item.title;
    case SubtitleRole:
        if (meta && !meta->artist.isEmpty()) return meta->artist;
        return Paths::isUrl(item.path) ? item.path : QFileInfo(item.path).dir().dirName();
    case CurrentRole: return index.row() == m_current;
    case KindRole: return Paths::isUrl(item.path) ? u"stream"_s : Paths::kindName(Paths::kindOf(item.path));
    case DurationRole: return meta && meta->duration > 0 ? Paths::formatTime(meta->duration) : QString();
    }
    return {};
}

void QueueModel::sync(const QVariantList &playlist)
{
    QList<Item> next;
    next.reserve(playlist.size());
    int current = -1;
    for (const QVariant &v : playlist) {
        const QVariantMap m = v.toMap();
        if (m.value("current").toBool()) current = int(next.size());
        next.append({m.value("id").toLongLong(), m.value("filename").toString(), m.value("title").toString()});
    }

    // Only touch the rows that differ, so views keep their scroll position.
    qsizetype head = 0, tail = 0;
    const qsizetype common = qMin(m_items.size(), next.size());
    while (head < common && m_items[head].id == next[head].id) ++head;
    while (tail < common - head && m_items[m_items.size() - 1 - tail].id == next[next.size() - 1 - tail].id) ++tail;
    if (const qsizetype gone = m_items.size() - head - tail; gone > 0) {
        beginRemoveRows({}, int(head), int(head + gone - 1));
        m_items.remove(head, gone);
        endRemoveRows();
    }
    if (const qsizetype fresh = next.size() - head - tail; fresh > 0) {
        beginInsertRows({}, int(head), int(head + fresh - 1));
        m_items = next;
        endInsertRows();
    } else {
        m_items = next;
    }
    m_current = current;
    if (!m_items.isEmpty()) emit dataChanged(index(0), index(count() - 1), {CurrentRole, TitleRole});
    emit changed();
}

QStringList QueueModel::paths() const
{
    QStringList out;
    for (const Item &item : m_items) out << item.path;
    return out;
}

void QueueModel::refreshMeta()
{
    if (!m_items.isEmpty()) emit dataChanged(index(0), index(count() - 1));
}

// ---------------------------------------------------------------- Player

static Player *s_player = nullptr;
Player *Player::self() { return s_player; }


Player::Player(Owned, const QString &hwdec)
{
    s_player = this;
    m_mpv = {mpv_create(), [](mpv_handle *h) { if (h) mpv_terminate_destroy(h); }};
    if (!m_mpv) qFatal("libmpv could not start (is LC_NUMERIC set to C?)");

    QSettings conf(Paths::config("config.ini"), QSettings::IniFormat);
    m_volume = qBound(0.0, conf.value("audio/volume", 80).toDouble(), 100.0);
    m_device = conf.value("audio/device", "auto").toString();

    const QByteArray watchLater = Paths::cache("resume").toUtf8();
    const QByteArray hw = (hwdec.isEmpty() ? conf.value("video/hwdec", "auto-safe").toString() : hwdec).toUtf8();
    const QByteArray volume = QByteArray::number(m_volume);
    const QByteArray device = m_device.toUtf8();
    const std::pair<const char *, const char *> options[] = {
        {"vo", "libmpv"},
        {"hwdec", hw.constData()},         // VA-API / NVDEC, falls back to software by itself
        {"ao", "pipewire,alsa,"},          // trailing comma: try anything else last
        {"audio-client-name", "Just Play It"},
        {"audio-buffer", "0.1"},
        {"audio-device", device.constData()},
        {"volume", volume.constData()},
        {"replaygain", "track"},
        {"gapless-audio", "weak"},
        {"prefetch-playlist", "yes"},
        {"idle", "yes"},
        {"force-window", "no"},
        {"keep-open", "no"},
        {"ytdl", "yes"},                   // web pages, when yt-dlp is installed
        {"demuxer-max-bytes", "64MiB"},    // mpv defaults to 150 MiB + 50 MiB of cache
        {"demuxer-max-back-bytes", "16MiB"},
        {"watch-later-dir", watchLater.constData()},
        {"watch-later-options", "start"},
        // This app draws its own interface: leave mpv's scripts and overlays unloaded.
        {"config", "no"},
        {"osc", "no"},
        {"osd-level", "0"},
        {"input-default-bindings", "no"},
        {"load-stats-overlay", "no"},
        {"load-console", "no"},
        {"load-commands", "no"},
        {"load-select", "no"},
        {"load-positioning", "no"},
        {"load-context-menu", "no"},
        {"load-auto-profiles", "no"},
    };
    for (const auto &[name, value] : options)
        if (const int err = mpv_set_option_string(m_mpv.get(), name, value); err < 0)
            qWarning("mpv option %s=%s: %s", name, value, mpv_error_string(err));

    if (mpv_initialize(m_mpv.get()) < 0) qFatal("libmpv failed to initialise");
    mpv_request_log_messages(m_mpv.get(), "error");

    for (const char *name : {"pause", "path", "duration", "volume", "mute", "speed", "media-title", "metadata",
                             "playlist", "track-list", "audio-device-list", "audio-device", "paused-for-cache",
                             "video-params/aspect", "loop-file", "loop-playlist"})
        mpv_observe_property(m_mpv.get(), 0, name, MPV_FORMAT_NODE);
    mpv_observe_property(m_mpv.get(), 0, "time-pos", MPV_FORMAT_DOUBLE);

    mpv_set_wakeup_callback(m_mpv.get(), [](void *self) {
        QMetaObject::invokeMethod(static_cast<Player *>(self), &Player::drainEvents, Qt::QueuedConnection);
    }, this);

    m_statsTimer.setInterval(500);
    connect(&m_statsTimer, &QTimer::timeout, this, &Player::pollStats);

    if (conf.value("audio/normalize", false).toBool()) setNormalize(true);
}

Player::~Player()
{
    mpv_set_wakeup_callback(m_mpv.get(), nullptr, nullptr);
    s_player = nullptr;
}

void Player::command(const QVariantList &args)
{
    QList<QByteArray> bytes;
    for (const QVariant &a : args) bytes << a.toString().toUtf8();
    QVarLengthArray<const char *, 8> argv;
    for (const QByteArray &b : std::as_const(bytes)) argv.append(b.constData());
    argv.append(nullptr);
    mpv_command_async(m_mpv.get(), 0, argv.data());
}

void Player::set(const char *name, const QVariant &value)
{
    const QByteArray text = value.typeId() == QMetaType::Bool ? QByteArray(value.toBool() ? "yes" : "no")
                                                              : value.toString().toUtf8();
    const char *data = text.constData();
    mpv_set_property_async(m_mpv.get(), 0, name, MPV_FORMAT_STRING, &data);
}

void Player::drainEvents()
{
    while (true) {
        const mpv_event *e = mpv_wait_event(m_mpv.get(), 0);
        switch (e->event_id) {
        case MPV_EVENT_NONE: return;
        case MPV_EVENT_PROPERTY_CHANGE: {
            const auto *p = static_cast<mpv_event_property *>(e->data);
            QVariant value;
            if (p->format == MPV_FORMAT_NODE) value = fromNode(*static_cast<mpv_node *>(p->data));
            else if (p->format == MPV_FORMAT_DOUBLE) value = *static_cast<double *>(p->data);
            onProperty(p->name, value);
            break;
        }
        case MPV_EVENT_GET_PROPERTY_REPLY: {
            const auto *p = static_cast<mpv_event_property *>(e->data);
            const QString key = QString::fromUtf8(p->name);
            if (e->error >= 0 && p->format == MPV_FORMAT_NODE)
                m_stats.insert(key, fromNode(*static_cast<mpv_node *>(p->data)));
            else
                m_stats.remove(key);
            if (e->reply_userdata == 2) emit statsChanged(); // last reply of the batch
            break;
        }
        case MPV_EVENT_SEEK: m_seeking = true; break;
        case MPV_EVENT_PLAYBACK_RESTART:
            if (std::exchange(m_seeking, false)) emit seeked(m_position);
            break;
        case MPV_EVENT_END_FILE: {
            const auto *end = static_cast<mpv_event_end_file *>(e->data);
            if (end->reason != MPV_END_FILE_REASON_ERROR) break;
            // Wait for the queue update behind this event, then look the entry up by id.
            QMetaObject::invokeMethod(this, [this, id = end->playlist_entry_id, error = end->error] {
                QString name = tr("this item");
                for (const auto &item : m_queue.items())
                    if (item.id == id) name = Paths::displayName(item.path);
                emit notice(tr("Can't play “%1”: %2").arg(name, QString::fromUtf8(mpv_error_string(error))));
            }, Qt::QueuedConnection);
            break;
        }
        case MPV_EVENT_LOG_MESSAGE: {
            const auto *log = static_cast<mpv_event_log_message *>(e->data);
            qWarning("[%s] %s", log->prefix, QByteArray(log->text).trimmed().constData());
            break;
        }
        case MPV_EVENT_QUEUE_OVERFLOW: qWarning("mpv event queue overflowed"); break;
        default: break;
        }
    }
}

void Player::onProperty(const QByteArray &name, const QVariant &value)
{
    if (name == "time-pos") {
        const double t = value.toDouble();
        // mpv reports every frame; ten updates a second are plenty for the UI.
        if (qAbs(t - m_position) < 0.1 && t != 0) return;
        m_position = t;
        emit positionChanged();
    } else if (name == "pause") {
        m_paused = value.toBool();
        emit pausedChanged();
    } else if (name == "path") {
        const QString path = value.toString();
        if (path == m_path) return;
        m_path = path;
        m_position = 0;
        m_tags.clear();
        m_mediaTitle.clear();
        emit fileChanged();
        emit metaChanged();
        emit pausedChanged();
        emit positionChanged();
    } else if (name == "duration") {
        m_duration = value.toDouble();
        emit durationChanged();
    } else if (name == "volume") {
        m_volume = value.toDouble();
        emit volumeChanged();
    } else if (name == "mute") {
        m_muted = value.toBool();
        emit volumeChanged();
    } else if (name == "speed") {
        m_speed = value.toDouble();
        emit speedChanged();
    } else if (name == "media-title") {
        m_mediaTitle = value.toString();
        emit metaChanged();
    } else if (name == "metadata") {
        m_tags.clear();
        const QVariantMap map = value.toMap();
        for (auto it = map.begin(); it != map.end(); ++it) m_tags.insert(it.key().toLower(), it.value().toString());
        emit metaChanged();
    } else if (name == "playlist") {
        m_queue.sync(value.toList());
    } else if (name == "track-list") {
        updateTracks(value.toList());
    } else if (name == "audio-device-list") {
        m_devices = value.toList();
        emit audioDevicesChanged();
    } else if (name == "audio-device") {
        m_device = value.toString();
        emit audioDevicesChanged();
    } else if (name == "paused-for-cache") {
        m_buffering = value.toBool();
        emit bufferingChanged();
    } else if (name == "video-params/aspect") {
        if (value.toDouble() > 0) {
            m_aspect = value.toDouble();
            emit videoChanged();
        }
    } else if (name == "loop-file" || name == "loop-playlist") {
        const bool on = value.isValid() && value.toString() != "no"_L1 && value != QVariant(false);
        const QString mode = name == "loop-file" ? u"one"_s : u"all"_s;
        if (on) m_loop = mode;
        else if (m_loop == mode) m_loop = "off";
        emit loopChanged();
    }
}

void Player::updateTracks(const QVariantList &tracks)
{
    m_tracks.clear();
    bool video = false, cover = false;
    for (const QVariant &v : tracks) {
        const QVariantMap t = v.toMap();
        const QString type = t.value("type").toString();
        const bool selected = t.value("selected").toBool();
        if (type == "video"_L1 && selected) (t.value("albumart").toBool() || t.value("image").toBool() ? cover : video) = true;
        QStringList label;
        if (const QString title = t.value("title").toString(); !title.isEmpty()) label << title;
        if (const QString lang = t.value("lang").toString(); !lang.isEmpty()) label << lang.toUpper();
        if (label.isEmpty()) label << tr("Track %1").arg(t.value("id").toInt());
        QStringList detail{t.value("codec").toString()};
        if (const int ch = t.value("demux-channel-count").toInt()) detail << (ch == 1 ? tr("mono") : ch == 2 ? tr("stereo") : tr("%1 channels").arg(ch));
        m_tracks << QVariantMap{{"id", t.value("id")}, {"type", type}, {"selected", selected},
                                {"label", label.join(u", ")}, {"detail", detail.join(u", ")}};
    }
    m_hasVideo = video;
    m_hasCover = cover;
    emit tracksChanged();
    emit videoChanged();
}

QString Player::title() const
{
    if (const QString tag = m_tags.value("title"); !tag.isEmpty()) return tag;
    // mpv falls back to the raw file name; show it without the extension instead.
    if (m_mediaTitle.isEmpty() || m_mediaTitle == QFileInfo(m_path).fileName())
        return m_path.isEmpty() ? QString() : Paths::displayName(m_path);
    return m_mediaTitle;
}

// ---- transport

void Player::toggle()
{
    if (!active() && m_queue.count() > 0) return playIndex(qMax(0, m_queue.current()));
    if (active()) setPaused(!m_paused);
}
void Player::setPaused(bool on) { set("pause", on); }
void Player::stop() { rememberPosition(); command({"stop", "keep-playlist"}); }
void Player::next() { rememberPosition(); command({"playlist-next", "weak"}); }
void Player::previous()
{
    // Like a CD player: the first press restarts the track, the second goes back.
    if (m_position > 3 || m_queue.current() <= 0) return seekTo(0);
    command({"playlist-prev", "weak"});
}
void Player::seekBy(double s) { if (active()) command({"seek", s, "relative"}); }
void Player::seekTo(double s, bool exact)
{
    if (active()) command({"seek", qMax(0.0, s), exact ? "absolute+exact" : "absolute+keyframes"});
}
void Player::frameStep(bool forward) { command({forward ? "frame-step" : "frame-back-step"}); }

void Player::setVolume(double v)
{
    v = qBound(0.0, v, 100.0);
    if (m_muted && v > 0) set("mute", false);
    set("volume", v);
}
void Player::setMuted(bool on) { set("mute", on); }
void Player::setSpeed(double s) { set("speed", qBound(0.25, s, 4.0)); }

void Player::setNormalize(bool on)
{
    if (on == m_normalize) return;
    m_normalize = on;
    // Gentle, latency-free levelling on top of ReplayGain; the limiter stops clipping.
    if (on) command({"af", "add", "@level:lavfi=[dynaudnorm=f=300:g=17:p=0.9:m=6,alimiter=limit=0.95:level=0]"});
    else command({"af", "remove", "@level"});
    emit normalizeChanged();
}

void Player::setLoop(const QString &mode)
{
    set("loop-file", mode == "one"_L1 ? "inf" : "no");
    set("loop-playlist", mode == "all"_L1 ? "inf" : "no");
}

void Player::setShuffled(bool on)
{
    if (on == m_shuffled) return;
    m_shuffled = on;
    command({on ? "playlist-shuffle" : "playlist-unshuffle"});
    emit shuffledChanged();
}

void Player::selectTrack(const QString &type, int id)
{
    const char *prop = type == "audio"_L1 ? "aid" : type == "sub"_L1 ? "sid" : "vid";
    set(prop, id < 0 ? QVariant("no") : QVariant(id));
}
void Player::addSubtitle(const QUrl &file) { command({"sub-add", file.toLocalFile(), "select"}); }
void Player::selectAudioDevice(const QString &name) { set("audio-device", name); }

// ---- queue

void Player::open(const QStringList &inputs, Placement placement, const QString &first)
{
    QStringList paths;
    bool folders = false;
    for (const QString &in : inputs) {
        if (in.isEmpty()) continue;
        paths << Paths::normalise(in);
        folders |= !Paths::isUrl(paths.last()) && QFileInfo(paths.last()).isDir();
    }
    if (!folders) return load(paths, placement, first);

    // Walking a big tree can take a while; keep it off the UI thread.
    QtConcurrent::run([paths] {
        QStringList files;
        for (const QString &p : paths)
            if (!Paths::isUrl(p) && QFileInfo(p).isDir()) files += Paths::mediaUnder(p);
            else files << p;
        return files;
    }).then(this, [this, placement, first](const QStringList &files) {
        if (files.isEmpty()) emit notice(tr("No playable files in that folder"));
        else load(files, placement, first);
    });
}

void Player::openUrls(const QList<QUrl> &urls, Placement placement)
{
    QStringList inputs;
    for (const QUrl &u : urls) inputs << (u.isLocalFile() ? u.toLocalFile() : u.toString(QUrl::FullyEncoded));
    open(inputs, placement);
}

void Player::renderReady()
{
    QMetaObject::invokeMethod(this, [this] {
        if (std::exchange(m_ready, true)) return;
        for (const Pending &p : std::exchange(m_pending, {})) load(p.files, p.placement, p.first);
    }, Qt::QueuedConnection);
}

void Player::enqueue(const QStringList &files, const QString &flag, int at)
{
    // mpv accepts about a thousand commands in flight, so long lists go through one playlist file.
    if (files.size() > 32) {
        static int serial = 0;
        const QString list = Paths::cache(QStringLiteral("bulk-%1.m3u8").arg(serial++ % 8));
        if (writePlaylist(list, files)) {
            command(at < 0 ? QVariantList{"loadlist", list, flag} : QVariantList{"loadlist", list, flag, at});
            return;
        }
    }
    const bool reversed = flag.startsWith("insert-next"_L1);
    for (qsizetype i = 0; i < files.size(); ++i) {
        const QString &file = files[reversed ? files.size() - 1 - i : i];
        command(at < 0 ? QVariantList{"loadfile", file, flag} : QVariantList{"loadfile", file, flag, at + i});
    }
}

void Player::load(const QStringList &files, Placement placement, const QString &first)
{
    if (files.isEmpty()) return;
    if (!m_ready) { // mpv drops the video track if a file starts before the renderer exists
        m_pending.append({files, placement, first});
        return;
    }
    if (placement == Replace) {
        rememberPosition();
        const qsizetype start = qMax(qsizetype(0), files.indexOf(first));
        command({"loadfile", files[start], "replace"});
        enqueue(files.first(start), "insert-at", 0);
        enqueue(files.sliced(start + 1), "append");
        if (m_shuffled != m_shuffleNext) {
            m_shuffled = m_shuffleNext;
            emit shuffledChanged();
        }
        if (std::exchange(m_shuffleNext, false)) command({"playlist-shuffle"});
        setPaused(false);
    } else if (placement == Next) {
        enqueue(files, "insert-next-play");
    } else {
        enqueue(files, "append-play");
    }
    if (placement != Replace)
        emit notice(files.size() == 1 ? tr("Added “%1” to the queue").arg(Paths::displayName(files.first()))
                                      : tr("Added %1 items to the queue").arg(files.size()));
}

void Player::playIndex(int i)
{
    rememberPosition();
    command({"playlist-play-index", i});
    setPaused(false);
}
void Player::removeIndex(int i) { command({"playlist-remove", i}); }
void Player::moveIndex(int from, int to)
{
    if (from == to || to < 0 || to >= m_queue.count()) return;
    // mpv inserts before index2, so moving down needs one more.
    command({"playlist-move", from, to > from ? to + 1 : to});
}
void Player::clearQueue() { command({"stop"}); command({"playlist-clear"}); }

void Player::rememberPosition()
{
    // Only long items resume; nobody wants a song to start halfway through.
    if (active() && m_duration > 600 && m_position > 30 && m_position < m_duration - 60)
        command({"write-watch-later-config"});
}

bool Player::writePlaylist(const QString &file, const QStringList &entries)
{
    QSaveFile out(file);
    if (!out.open(QIODevice::WriteOnly)) return false;
    out.write("#EXTM3U\n");
    for (const QString &entry : entries)
        if (!entry.contains(u'\n')) out.write(entry.toUtf8() + '\n');
    return out.commit();
}

bool Player::saveQueue(const QString &name)
{
    QString clean = name.trimmed();
    clean.replace(u'/', u'-');
    if (clean.isEmpty() || clean.startsWith(u'.') || m_queue.count() == 0) return false;
    const bool ok = writePlaylist(Paths::config("playlists/" + clean + ".m3u8"), m_queue.paths());
    emit notice(ok ? tr("Saved playlist “%1”").arg(clean) : tr("Couldn't write the playlist file"));
    if (ok && Library::self()) Library::self()->rescan();
    return ok;
}

bool Player::hasLastQueue() const { return QFile::exists(Paths::cache("last-queue.m3u8")); }
void Player::resumeLastQueue()
{
    if (hasLastQueue()) load({Paths::cache("last-queue.m3u8")}, Replace, {});
}

void Player::saveSession()
{
    rememberPosition();
    if (m_queue.count() > 0) writePlaylist(Paths::cache("last-queue.m3u8"), m_queue.paths());
    QSettings conf(Paths::config("config.ini"), QSettings::IniFormat);
    conf.setValue("audio/volume", m_volume);
    conf.setValue("audio/normalize", m_normalize);
    conf.setValue("audio/device", m_device);
}

// ---- inspector

void Player::setWatchStats(bool on)
{
    if (on == m_statsTimer.isActive()) return;
    if (on) { m_statsTimer.start(); pollStats(); }
    else m_statsTimer.stop();
    emit watchStatsChanged();
}

void Player::pollStats()
{
    static constexpr const char *names[] = {
        "estimated-vf-fps", "container-fps", "display-fps", "frame-drop-count", "decoder-frame-drop-count",
        "hwdec-current", "hwdec-interop", "video-codec", "video-bitrate", "video-params", "avsync",
        "audio-codec", "audio-bitrate", "audio-params", "audio-out-params", "current-ao", "audio-device",
        "file-format", "file-size", "demuxer-cache-duration"};
    constexpr size_t n = std::size(names);
    for (size_t i = 0; i < n; ++i)
        mpv_get_property_async(m_mpv.get(), i + 1 == n ? 2 : 1, names[i], MPV_FORMAT_NODE);
}

QString Player::time(double s) const { return Paths::formatTime(s); }
