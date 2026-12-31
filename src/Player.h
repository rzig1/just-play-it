#pragma once
#include <QAbstractListModel>
#include <QElapsedTimer>
#include <QTimer>
#include <QVariant>
#include <QtQml/qqmlregistration.h>
#include <memory>
#include <mpv/client.h>

#include <QQmlEngine>

// Qt prefers a default constructor over create() and would silently build a second instance,
// so every backend type demands this tag.
struct Owned { explicit Owned() = default; };

// Exposes one C++-owned instance to QML as a singleton.
#define JPI_SINGLETON(Type)                                                                                            \
    QML_ELEMENT                                                                                                        \
    QML_SINGLETON                                                                                                      \
public:                                                                                                                \
    static Type *self();                                                                                               \
    static Type *create(QQmlEngine *, QJSEngine *)                                                                     \
    {                                                                                                                  \
        QJSEngine::setObjectOwnership(self(), QJSEngine::CppOwnership);                                                \
        return self();                                                                                                 \
    }                                                                                                                  \
                                                                                                                       \
private:

struct MediaMeta {
    QString title, artist, album;
    double duration = 0;
};

// Mirrors mpv's internal playlist, so gapless playback and prefetch stay in the engine.
class QueueModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ANONYMOUS
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int current READ current NOTIFY changed)
public:
    enum Role { PathRole = Qt::UserRole + 1, TitleRole, SubtitleRole, CurrentRole, KindRole, DurationRole };
    struct Item {
        qint64 id;
        QString path, title;
        bool operator==(const Item &) const = default;
    };
    using QAbstractListModel::QAbstractListModel;
    int rowCount(const QModelIndex & = {}) const override { return int(m_items.size()); }
    QVariant data(const QModelIndex &, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return int(m_items.size()); }
    int current() const { return m_current; }
    const QList<Item> &items() const { return m_items; }
    void sync(const QVariantList &playlist);
    QStringList paths() const;
    void refreshMeta();
signals:
    void changed();

private:
    QList<Item> m_items;
    int m_current = -1;
};

// Thin asynchronous wrapper around libmpv. Nothing here blocks the UI thread.
class Player : public QObject
{
    Q_OBJECT
    JPI_SINGLETON(Player)
    Q_PROPERTY(bool active READ active NOTIFY fileChanged)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)
    Q_PROPERTY(bool playing READ playing NOTIFY pausedChanged)
    Q_PROPERTY(bool buffering READ buffering NOTIFY bufferingChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(double volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY volumeChanged)
    Q_PROPERTY(double speed READ speed WRITE setSpeed NOTIFY speedChanged)
    Q_PROPERTY(bool normalize READ normalize WRITE setNormalize NOTIFY normalizeChanged)
    Q_PROPERTY(QString loop READ loop WRITE setLoop NOTIFY loopChanged)
    Q_PROPERTY(bool shuffled READ shuffled WRITE setShuffled NOTIFY shuffledChanged)
    Q_PROPERTY(QString path READ path NOTIFY fileChanged)
    Q_PROPERTY(QString title READ title NOTIFY metaChanged)
    Q_PROPERTY(QString artist READ artist NOTIFY metaChanged)
    Q_PROPERTY(QString album READ album NOTIFY metaChanged)
    Q_PROPERTY(bool hasVideo READ hasVideo NOTIFY videoChanged)
    Q_PROPERTY(bool hasCover READ hasCover NOTIFY videoChanged)
    Q_PROPERTY(double aspect READ aspect NOTIFY videoChanged)
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY tracksChanged)
    Q_PROPERTY(QVariantList audioDevices READ audioDevices NOTIFY audioDevicesChanged)
    Q_PROPERTY(QString audioDevice READ audioDevice NOTIFY audioDevicesChanged)
    Q_PROPERTY(QVariantMap stats READ stats NOTIFY statsChanged)
    Q_PROPERTY(bool watchStats READ watchStats WRITE setWatchStats NOTIFY watchStatsChanged)
    Q_PROPERTY(QueueModel *queue READ queue CONSTANT)
public:
    enum Placement { Replace, Next, Append };
    Q_ENUM(Placement)

    explicit Player(Owned, const QString &hwdec = {});
    ~Player() override;

    std::shared_ptr<mpv_handle> handle() const { return m_mpv; }
    // Called from the render thread once mpv can draw; queued files start then.
    void renderReady();

    bool active() const { return !m_path.isEmpty(); }
    bool paused() const { return m_paused; }
    bool playing() const { return active() && !m_paused; }
    bool buffering() const { return m_buffering; }
    double position() const { return m_position; }
    double duration() const { return m_duration; }
    double volume() const { return m_volume; }
    bool muted() const { return m_muted; }
    double speed() const { return m_speed; }
    bool normalize() const { return m_normalize; }
    QString loop() const { return m_loop; }
    bool shuffled() const { return m_shuffled; }
    QString path() const { return m_path; }
    QString title() const;
    QString artist() const { return m_tags.value("artist"); }
    QString album() const { return m_tags.value("album"); }
    bool hasVideo() const { return m_hasVideo; }
    bool hasCover() const { return m_hasCover; }
    double aspect() const { return m_aspect; }
    QVariantList tracks() const { return m_tracks; }
    QVariantList audioDevices() const { return m_devices; }
    QString audioDevice() const { return m_device; }
    QVariantMap stats() const { return m_stats; }
    bool watchStats() const { return m_statsTimer.isActive(); }
    QueueModel *queue() { return &m_queue; }

    void setPaused(bool);
    void setVolume(double);
    void setMuted(bool);
    void setSpeed(double);
    void setNormalize(bool);
    void setLoop(const QString &);
    void setShuffled(bool);
    void setWatchStats(bool);

    // Files, folders, playlists or URLs. `first` is the entry to start with when replacing.
    Q_INVOKABLE void open(const QStringList &inputs, Player::Placement placement = Replace, const QString &first = {});
    Q_INVOKABLE void openUrls(const QList<QUrl> &urls, Player::Placement placement = Replace);
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    Q_INVOKABLE void seekBy(double seconds);
    Q_INVOKABLE void seekTo(double seconds, bool exact = true);
    Q_INVOKABLE void frameStep(bool forward);
    Q_INVOKABLE void playIndex(int index);
    Q_INVOKABLE void removeIndex(int index);
    Q_INVOKABLE void moveIndex(int from, int to);
    Q_INVOKABLE void clearQueue();
    Q_INVOKABLE void selectTrack(const QString &type, int id); // id < 0 turns the type off
    Q_INVOKABLE void addSubtitle(const QUrl &file);
    Q_INVOKABLE void selectAudioDevice(const QString &name);
    Q_INVOKABLE bool saveQueue(const QString &name);
    Q_INVOKABLE void resumeLastQueue();
    Q_INVOKABLE bool hasLastQueue() const;
    Q_INVOKABLE QString time(double seconds) const;

    void shuffleNextLoad() { m_shuffleNext = true; }
    void saveSession();

signals:
    void fileChanged();
    void pausedChanged();
    void bufferingChanged();
    void positionChanged();
    void durationChanged();
    void volumeChanged();
    void speedChanged();
    void normalizeChanged();
    void loopChanged();
    void shuffledChanged();
    void metaChanged();
    void videoChanged();
    void tracksChanged();
    void audioDevicesChanged();
    void statsChanged();
    void watchStatsChanged();
    void seeked(double position);
    void notice(const QString &text);
    void frameReady(); // emitted from an mpv thread

private:
    void command(const QVariantList &args);
    void set(const char *name, const QVariant &value);
    void drainEvents();
    void onProperty(const QByteArray &name, const QVariant &value);
    void load(const QStringList &files, Placement placement, const QString &first);
    void rememberPosition();
    void updateTracks(const QVariantList &tracks);
    void pollStats();
    void enqueue(const QStringList &files, const QString &flag, int at = -1);
    static bool writePlaylist(const QString &file, const QStringList &entries);

    std::shared_ptr<mpv_handle> m_mpv;
    QueueModel m_queue;
    QTimer m_statsTimer;
    bool m_ready = false, m_shuffleNext = false;
    struct Pending { QStringList files; Placement placement; QString first; };
    QList<Pending> m_pending;

    bool m_paused = false, m_buffering = false, m_muted = false, m_normalize = false, m_shuffled = false;
    bool m_hasVideo = false, m_hasCover = false, m_seeking = false;
    double m_position = 0, m_duration = 0, m_volume = 100, m_speed = 1, m_aspect = 16.0 / 9;
    QString m_loop = "off", m_path, m_mediaTitle, m_device = "auto";
    QMap<QString, QString> m_tags;
    QVariantList m_tracks, m_devices;
    QVariantMap m_stats;
};
