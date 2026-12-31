#include "Desktop.h"
#include "Paths.h"
#include "Player.h"
#include "Thumbs.h"
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QUrl>
#include <QtConcurrent>

static const QString ObjectPath = QStringLiteral("/org/mpris/MediaPlayer2");
static const QString PlayerInterface = QStringLiteral("org.mpris.MediaPlayer2.Player");

Desktop::Desktop(Player *player) : m_player(player)
{
    new MprisRoot(this);
    new MprisPlayer(this, player);

    auto bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        bus.registerObject(ObjectPath, this, QDBusConnection::ExportAdaptors);
        const QString name = QStringLiteral("org.mpris.MediaPlayer2.just_play_it");
        if (!bus.registerService(name)) // another window already has it
            bus.registerService(name + QStringLiteral(".instance%1").arg(QCoreApplication::applicationPid()));
    }

    const auto push = [this](const QVariantMap &map) { notify(PlayerInterface, map); };
    connect(player, &Player::pausedChanged, this, [=, this] {
        push({{"PlaybackStatus", findChild<MprisPlayer *>()->status()}});
        updateInhibit();
    });
    connect(player, &Player::videoChanged, this, &Desktop::updateInhibit);
    connect(player, &Player::fileChanged, this, &Desktop::refreshArt);
    const auto pushMeta = [=, this] {
        const auto *p = findChild<MprisPlayer *>();
        push({{"Metadata", metadata()}, {"CanPlay", p->canPlay()}, {"CanPause", p->canPlay()}, {"CanSeek", p->canSeek()}});
    };
    connect(player, &Player::metaChanged, this, pushMeta);
    connect(player, &Player::durationChanged, this, pushMeta);
    connect(player->queue(), &QueueModel::changed, this, [=, this] {
        const auto *p = findChild<MprisPlayer *>();
        push({{"CanGoNext", p->canGoNext()}, {"CanGoPrevious", p->canGoPrevious()}, {"CanPlay", p->canPlay()}});
    });
    connect(player, &Player::volumeChanged, this, [=, this] { push({{"Volume", m_player->volume() / 100}}); });
    connect(player, &Player::speedChanged, this, [=, this] { push({{"Rate", m_player->speed()}}); });
    connect(player, &Player::shuffledChanged, this, [=, this] { push({{"Shuffle", m_player->shuffled()}}); });
    connect(player, &Player::loopChanged, this, [=, this] { push({{"LoopStatus", findChild<MprisPlayer *>()->loopStatus()}}); });
}

void Desktop::notify(const QString &interface, const QVariantMap &changed) const
{
    auto msg = QDBusMessage::createSignal(ObjectPath, "org.freedesktop.DBus.Properties", "PropertiesChanged");
    msg << interface << changed << QStringList();
    QDBusConnection::sessionBus().send(msg);
}

static QDBusObjectPath trackId(Player *p)
{
    const int row = p->queue()->current();
    if (!p->active() || row < 0) return QDBusObjectPath("/org/mpris/MediaPlayer2/TrackList/NoTrack");
    return QDBusObjectPath(QStringLiteral("/org/justplayit/track/%1").arg(p->queue()->items()[row].id));
}

QVariantMap Desktop::metadata() const
{
    QVariantMap map{{"mpris:trackid", QVariant::fromValue(trackId(m_player))}};
    if (!m_player->active()) return map;
    map["xesam:title"] = m_player->title();
    map["xesam:url"] = Paths::isUrl(m_player->path()) ? m_player->path() : QUrl::fromLocalFile(m_player->path()).toString(QUrl::FullyEncoded);
    if (m_player->duration() > 0) map["mpris:length"] = qlonglong(m_player->duration() * 1e6);
    if (!m_player->artist().isEmpty()) map["xesam:artist"] = QStringList{m_player->artist()};
    if (!m_player->album().isEmpty()) map["xesam:album"] = m_player->album();
    if (!m_art.isEmpty()) map["mpris:artUrl"] = QUrl::fromLocalFile(m_art).toString(QUrl::FullyEncoded);
    return map;
}

void Desktop::refreshArt()
{
    m_art.clear();
    const QString path = m_player->path();
    if (path.isEmpty()) return;
    QtConcurrent::run([path] { return Thumbs::ensure(path); }).then(this, [this, path](const QString &art) {
        if (path != m_player->path() || art.isEmpty()) return;
        m_art = art;
        notify(PlayerInterface, {{"Metadata", metadata()}});
    });
}

void Desktop::updateInhibit()
{
    m_wanted = m_player->playing() && m_player->hasVideo();
    if (m_waiting || m_wanted == (m_cookie != 0)) return;
    auto msg = QDBusMessage::createMethodCall("org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver",
                                              "org.freedesktop.ScreenSaver", m_wanted ? "Inhibit" : "UnInhibit");
    if (!m_wanted) {
        msg << std::exchange(m_cookie, 0u);
        QDBusConnection::sessionBus().send(msg);
        return;
    }
    msg << "just-play-it" << tr("Playing a video");
    m_waiting = true;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        m_waiting = false;
        const QDBusPendingReply<uint> reply = *watcher;
        if (reply.isError()) return;
        m_cookie = reply.value();
        updateInhibit(); // playback may have stopped while we waited
    });
}

QStringList MprisRoot::mimeTypes() const
{
    return {"video/mp4", "video/x-matroska", "video/webm", "video/x-msvideo", "video/quicktime", "video/mpeg",
            "audio/flac", "audio/mpeg", "audio/x-wav", "audio/ogg", "audio/opus", "audio/mp4", "audio/x-vorbis+ogg"};
}

// ---------------------------------------------------------------- org.mpris.MediaPlayer2.Player

MprisPlayer::MprisPlayer(Desktop *d, Player *p) : QDBusAbstractAdaptor(d), m_desktop(d), m_player(p)
{
    connect(p, &Player::seeked, this, [this](double s) { emit Seeked(qlonglong(s * 1e6)); });
}
QString MprisPlayer::status() const { return !m_player->active() ? "Stopped" : m_player->paused() ? "Paused" : "Playing"; }
QString MprisPlayer::loopStatus() const
{
    return m_player->loop() == u"one" ? "Track" : m_player->loop() == u"all" ? "Playlist" : "None";
}
void MprisPlayer::setLoopStatus(const QString &s) { m_player->setLoop(s == u"Track" ? "one" : s == u"Playlist" ? "all" : "off"); }
double MprisPlayer::rate() const { return m_player->speed(); }
void MprisPlayer::setRate(double r) { if (r == 0) m_player->setPaused(true); else m_player->setSpeed(r); }
bool MprisPlayer::shuffle() const { return m_player->shuffled(); }
void MprisPlayer::setShuffle(bool on) { m_player->setShuffled(on); }
double MprisPlayer::volume() const { return m_player->volume() / 100; }
void MprisPlayer::setVolume(double v) { m_player->setVolume(v * 100); }
qlonglong MprisPlayer::position() const { return qlonglong(m_player->position() * 1e6); }
bool MprisPlayer::canGoNext() const { return m_player->queue()->current() + 1 < m_player->queue()->count() || m_player->loop() == u"all"; }
bool MprisPlayer::canGoPrevious() const { return m_player->queue()->count() > 0; }
bool MprisPlayer::canPlay() const { return m_player->queue()->count() > 0; }
bool MprisPlayer::canSeek() const { return m_player->duration() > 0; }
void MprisPlayer::Next() { m_player->next(); }
void MprisPlayer::Previous() { m_player->previous(); }
void MprisPlayer::Pause() { m_player->setPaused(true); }
void MprisPlayer::PlayPause() { m_player->toggle(); }
void MprisPlayer::Stop() { m_player->stop(); }
void MprisPlayer::Play() { if (m_player->active()) m_player->setPaused(false); else m_player->toggle(); }
void MprisPlayer::Seek(qlonglong offset) { m_player->seekBy(offset / 1e6); }
void MprisPlayer::SetPosition(const QDBusObjectPath &track, qlonglong position)
{
    if (track == trackId(m_player) && position >= 0 && position <= m_player->duration() * 1e6) m_player->seekTo(position / 1e6);
}
void MprisPlayer::OpenUri(const QString &uri) { m_player->open({uri}); }
