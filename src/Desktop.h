#pragma once
#include <QDBusAbstractAdaptor>
#include <QDBusObjectPath>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

class Player;

// MPRIS2 (media keys, Plasma's media widget, KDE Connect) and screen-lock inhibition.
class Desktop : public QObject
{
    Q_OBJECT
public:
    explicit Desktop(Player *player);
    QVariantMap metadata() const;
    void notify(const QString &interface, const QVariantMap &changed) const;

signals:
    void raise();
    void quit();

private:
    void updateInhibit();
    void refreshArt();

    Player *m_player;
    QString m_art;
    uint m_cookie = 0;
    bool m_wanted = false, m_waiting = false;
};

class MprisRoot : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2")
    Q_PROPERTY(bool CanQuit READ yes CONSTANT)
    Q_PROPERTY(bool CanRaise READ yes CONSTANT)
    Q_PROPERTY(bool HasTrackList READ no CONSTANT)
    Q_PROPERTY(QString Identity READ identity CONSTANT)
    Q_PROPERTY(QString DesktopEntry READ desktopEntry CONSTANT)
    Q_PROPERTY(QStringList SupportedUriSchemes READ schemes CONSTANT)
    Q_PROPERTY(QStringList SupportedMimeTypes READ mimeTypes CONSTANT)
public:
    explicit MprisRoot(Desktop *d) : QDBusAbstractAdaptor(d), m_desktop(d) {}
    bool yes() const { return true; }
    bool no() const { return false; }
    QString identity() const { return "Just Play It"; }
    QString desktopEntry() const { return "just-play-it"; }
    QStringList schemes() const { return {"file", "http", "https", "rtsp", "rtmp"}; }
    QStringList mimeTypes() const;
public slots:
    void Raise() { emit m_desktop->raise(); }
    void Quit() { emit m_desktop->quit(); }

private:
    Desktop *m_desktop;
};

class MprisPlayer : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.mpris.MediaPlayer2.Player")
    Q_PROPERTY(QString PlaybackStatus READ status)
    Q_PROPERTY(QString LoopStatus READ loopStatus WRITE setLoopStatus)
    Q_PROPERTY(double Rate READ rate WRITE setRate)
    Q_PROPERTY(bool Shuffle READ shuffle WRITE setShuffle)
    Q_PROPERTY(QVariantMap Metadata READ metadata)
    Q_PROPERTY(double Volume READ volume WRITE setVolume)
    Q_PROPERTY(qlonglong Position READ position)
    Q_PROPERTY(double MinimumRate READ minRate CONSTANT)
    Q_PROPERTY(double MaximumRate READ maxRate CONSTANT)
    Q_PROPERTY(bool CanGoNext READ canGoNext)
    Q_PROPERTY(bool CanGoPrevious READ canGoPrevious)
    Q_PROPERTY(bool CanPlay READ canPlay)
    Q_PROPERTY(bool CanPause READ canPlay)
    Q_PROPERTY(bool CanSeek READ canSeek)
    Q_PROPERTY(bool CanControl READ canControl CONSTANT)
public:
    MprisPlayer(Desktop *d, Player *p);
    QString status() const;
    QString loopStatus() const;
    void setLoopStatus(const QString &);
    double rate() const;
    void setRate(double);
    bool shuffle() const;
    void setShuffle(bool);
    QVariantMap metadata() const { return m_desktop->metadata(); }
    double volume() const;
    void setVolume(double);
    qlonglong position() const;
    double minRate() const { return 0.25; }
    double maxRate() const { return 4; }
    bool canGoNext() const;
    bool canGoPrevious() const;
    bool canPlay() const;
    bool canSeek() const;
    bool canControl() const { return true; }
public slots:
    void Next();
    void Previous();
    void Pause();
    void PlayPause();
    void Stop();
    void Play();
    void Seek(qlonglong offset);
    void SetPosition(const QDBusObjectPath &track, qlonglong position);
    void OpenUri(const QString &uri);
signals:
    void Seeked(qlonglong Position);

private:
    Desktop *m_desktop;
    Player *m_player;
};
