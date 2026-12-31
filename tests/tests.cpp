#include "App.h"
#include "Fuzzy.h"
#include "Paths.h"
#include <QDBusInterface>
#include <QDBusReply>
#include <QDir>
#include <QGuiApplication>
#include <QSignalSpy>
#include <QTest>

// Drives the real window with real media. Run through tests/run.sh, which isolates config, cache and display.
class Tests : public QObject
{
    Q_OBJECT
    std::unique_ptr<App> app;
    QString media = qEnvironmentVariable("JPI_TEST_MEDIA");
    QString shots = qEnvironmentVariable("JPI_TEST_SHOTS");

    QString file(const QString &name) const { return media + '/' + name; }
    Player &player() { return app->player; }
    QQuickWindow *window() { return app->window(); }
    QVariant ui(const char *name) { return window()->property(name); }
    void key(Qt::Key k, Qt::KeyboardModifiers m = {}) { QTest::keyClick(window(), k, m); }
    void type(const QString &text) { for (QChar c : text) QTest::sendKeyEvent(QTest::Click, window(), Qt::Key_unknown, c, {}); }
    void shot(const QString &name)
    {
        if (shots.isEmpty()) return;
        QTest::qWait(450); // let transitions, thumbnails and readings settle
        QVERIFY(window()->grabWindow().save(shots + '/' + name + ".png"));
    }
    void start(const QVariantMap &properties = {})
    {
        app = std::make_unique<App>(QString(), properties);
        QVERIFY(window());
        window()->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(window()));
    }

private slots:
    void cleanup() { app.reset(); }

    void helpers()
    {
        QCOMPARE(Paths::formatTime(3725), "1:02:05");
        QCOMPARE(Paths::formatTime(65), "1:05");
        QCOMPARE(Paths::kindOf("/a/B.MKV"), Paths::Kind::Video);
        QCOMPARE(Paths::normalise("file:///tmp/a%20b.mp3"), "/tmp/a b.mp3");
        QCOMPARE(Paths::normalise("https://x.org/a b"), "https://x.org/a b");
        QVERIFY(Fuzzy::score(Fuzzy::fold("beyonce"), Fuzzy::fold("Beyoncé Halo")) > 0);
        QVERIFY(Fuzzy::score(u"nght drv", u"night drive") > 0);
        QVERIFY(Fuzzy::score(u"zzz", u"night drive") < 0);
        QVERIFY(Fuzzy::score(u"night", u"night drive") > Fuzzy::score(u"night", u"fortnight"));
    }

    void music()
    {
        start();
        shot("empty");
        player().open({media + "/music"}, Player::Replace);
        QTRY_COMPARE(player().queue()->count(), 3);
        QTRY_VERIFY(player().playing());
        QTRY_COMPARE(player().title(), "Night Drive");
        QCOMPARE(player().artist(), "Test Artist");
        QTRY_VERIFY(app->waveform.available());
        QTRY_VERIFY(player().hasCover());
        QTRY_VERIFY(player().position() > 0.5);
        player().seekTo(12);
        QTRY_VERIFY(qAbs(player().position() - 12) < 1.5);
        shot("music");

        key(Qt::Key_Space);
        QTRY_VERIFY(player().paused());
        const double at = player().position();
        key(Qt::Key_L);
        QTRY_VERIFY(player().position() > at + 3);
        key(Qt::Key_J);
        QTRY_VERIFY(player().position() < at + 2);
        key(Qt::Key_M);
        QTRY_VERIFY(player().muted());
        key(Qt::Key_V);
        QTRY_VERIFY(player().normalize());
        key(Qt::Key_N);
        QTRY_COMPARE(player().queue()->current(), 1);
        key(Qt::Key_R);
        QTRY_COMPARE(player().loop(), "all");
        key(Qt::Key_R);
        QTRY_COMPARE(player().loop(), "one");
        key(Qt::Key_R);
        QTRY_COMPARE(player().loop(), "off");
    }

    void formats_data()
    {
        QTest::addColumn<QString>("name");
        for (const char *n : {"clip.mp4", "clip.mkv", "clip.webm", "clip.avi", "tone.flac", "tone.mp3", "tone.wav", "tone.ogg", "tone.opus"})
            QTest::newRow(n) << n;
    }
    void formats()
    {
        QFETCH(QString, name);
        start();
        player().open({file("formats/" + name)});
        QTRY_VERIFY(player().active());
        QTRY_VERIFY(player().position() > 0.2);
        QCOMPARE(player().hasVideo(), name.startsWith("clip"));
    }

    void video()
    {
        start();
        player().open({file("video/Harbour at dawn.mp4")});
        QTRY_VERIFY(player().hasVideo());
        QTRY_VERIFY(player().position() > 0.5);
        // The picture really reaches the window: the test pattern is not one flat colour.
        const QImage frame = window()->grabWindow();
        QSet<QRgb> colours;
        for (int x = 100; x < frame.width(); x += 17) colours << frame.pixel(x, frame.height() / 3);
        QVERIFY2(colours.size() > 6, qPrintable(QString::number(colours.size())));
        shot("video");
        key(Qt::Key_I);
        QCOMPARE(ui("mode").toString(), "inspector");
        QTRY_VERIFY(player().stats().value("estimated-vf-fps").toDouble() > 0);
        QTRY_VERIFY(player().stats().contains("current-ao"));
        QTest::qWait(1500);
        qInfo() << "hwdec" << player().stats().value("hwdec-current") << "fps" << player().stats().value("estimated-vf-fps")
                << "dropped" << player().stats().value("frame-drop-count") << "ao" << player().stats().value("current-ao");
        shot("inspector");
        key(Qt::Key_2, Qt::ControlModifier);
        QCOMPARE(ui("page").toString(), "library");
        QVERIFY(!player().watchStats());
        QVERIFY(player().playing());
        shot("docked");
    }

    void modes()
    {
        start();
        player().open({file("video/Harbour at dawn.mp4"), file("formats/clip.mkv")});
        QTRY_VERIFY(player().hasVideo());
        QTRY_VERIFY(player().position() > 0.3);
        key(Qt::Key_W);
        QCOMPARE(ui("mode").toString(), "theater");
        shot("theater");
        QTRY_VERIFY(!ui("chrome").toBool()); // controls go to sleep
        shot("theater-idle");
        key(Qt::Key_Escape);
        QCOMPARE(ui("mode").toString(), "full");
        key(Qt::Key_F);
        QTRY_COMPARE(window()->width(), 1600); // wait for the compositor, not just the request
        QCOMPARE(window()->visibility(), QWindow::FullScreen);
        key(Qt::Key_Escape);
        QTRY_COMPARE(window()->visibility(), QWindow::Windowed);
        QTRY_COMPARE(window()->width(), 1120);
        const double before = player().position();
        key(Qt::Key_M, Qt::ShiftModifier);
        QCOMPARE(ui("mode").toString(), "mini");
        QTRY_COMPARE(window()->width(), 420);
        shot("mini");
        QTRY_VERIFY(player().position() > before + 0.3); // still running after the window changed shape
        QVERIFY(player().hasVideo());
        key(Qt::Key_Escape);
        QTRY_COMPARE(window()->width(), 1120);
        shot("restored");
        key(Qt::Key_Q);
        QVERIFY(ui("queueOpen").toBool());
        shot("queue-pane");
    }

    void navigation()
    {
        start();
        QTRY_VERIFY(!app->library.scanning());
        app->library.addRoot(media + "/music");
        QTRY_VERIFY(!app->library.scanning() && app->library.count() == 3);
        key(Qt::Key_2, Qt::ControlModifier);
        shot("library");
        key(Qt::Key_Down);
        key(Qt::Key_Return);
        QTRY_COMPARE(player().queue()->count(), 3);
        QTRY_COMPARE(player().queue()->current(), 1); // starts at the chosen row, keeps the rest in order

        app->browser.setFolder(media);
        key(Qt::Key_3, Qt::ControlModifier);
        QTRY_VERIFY(!app->browser.loading() && app->browser.count() == 3);
        shot("folders");
        key(Qt::Key_Down);
        key(Qt::Key_Return);
        QTRY_COMPARE(app->browser.folder(), media + "/music");
        QVERIFY(player().active());
        QTRY_COMPARE(app->browser.count(), 3);
        key(Qt::Key_A);
        QTRY_COMPARE(player().queue()->count(), 4);
        key(Qt::Key_Backspace);
        QTRY_COMPARE(app->browser.folder(), media);

        key(Qt::Key_K, Qt::ControlModifier);
        shot("palette-commands");
        type("glass");
        QTRY_VERIFY(app->finder.count() > 0);
        QCOMPARE(app->finder.at(0).value("title").toString(), "Glass Rivers");
        QVERIFY(player().playing()); // letters went to the box, not to the shortcuts
        shot("palette");
        key(Qt::Key_Return);
        QTRY_COMPARE(player().title(), "Glass Rivers");
        key(Qt::Key_Slash);
        type("theater");
        key(Qt::Key_Return);
        QCOMPARE(ui("mode").toString(), "theater");
        key(Qt::Key_Escape);
        key(Qt::Key_5, Qt::ControlModifier);
        shot("streams");
        key(Qt::Key_4, Qt::ControlModifier);
        shot("queue");
        key(Qt::Key_1, Qt::ControlModifier);
        QVERIFY(!ui("overlay").toBool());
        key(Qt::Key_Question, Qt::ShiftModifier);
        QVERIFY(ui("overlay").toBool());
        shot("keys");
        key(Qt::Key_Escape);
        QVERIFY(!ui("overlay").toBool());
    }

    void queue()
    {
        start();
        QStringList many;
        for (int i = 0; i < 3000; ++i) many << file("formats/tone.wav");
        many[1500] = file("music/02 Glass Rivers.flac");
        player().open(many, Player::Replace, many[1500]);
        QTRY_COMPARE_WITH_TIMEOUT(player().queue()->count(), 3000, 10000);
        QTRY_COMPARE(player().queue()->current(), 1500);
        QCOMPARE(player().queue()->items()[1500].path, many[1500]);

        player().open({file("music")});
        QTRY_COMPARE(player().queue()->count(), 3);
        const auto id = [&](int i) { return player().queue()->items()[i].id; };
        const qint64 first = id(0), last = id(2);
        player().moveIndex(0, 2);
        QTRY_COMPARE(id(2), first);
        player().moveIndex(2, 0);
        QTRY_COMPARE(id(2), last);
        player().open({file("formats/tone.mp3"), file("formats/tone.ogg")}, Player::Next);
        QTRY_COMPARE(player().queue()->count(), 5);
        QVERIFY(player().queue()->items()[1].path.endsWith("tone.mp3"));
        QVERIFY(player().queue()->items()[2].path.endsWith("tone.ogg"));
        player().removeIndex(1);
        QTRY_COMPARE(player().queue()->count(), 4);
        QVERIFY(player().saveQueue("Road trip"));
        QVERIFY(QFile::exists(Paths::config("playlists/Road trip.m3u8")));
        QVERIFY(!player().saveQueue("../../escape") || !QFile::exists(Paths::config("../escape.m3u8")));
        player().clearQueue();
        QTRY_COMPARE(player().queue()->count(), 0);
        QTRY_VERIFY(!player().active());

        QSignalSpy notice(&player(), &Player::notice);
        player().open({"/nowhere/missing.mp3"});
        QTRY_VERIFY(!notice.isEmpty());
        QVERIFY(notice.first().first().toString().contains("missing"));
    }

    void mpris()
    {
        start();
        player().open({media + "/music"});
        QTRY_VERIFY(player().playing() && player().duration() > 0);
        auto other = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "client");
        const QString service = "org.mpris.MediaPlayer2.just_play_it", path = "/org/mpris/MediaPlayer2";
        const auto get = [&](const QString &name) {
            auto msg = QDBusMessage::createMethodCall(service, path, "org.freedesktop.DBus.Properties", "Get");
            msg << "org.mpris.MediaPlayer2.Player" << name;
            auto call = other.asyncCall(msg);
            while (!call.isFinished()) QTest::qWait(5);
            return call.reply().arguments().value(0).value<QDBusVariant>().variant();
        };
        const auto call = [&](const QString &name) {
            other.asyncCall(QDBusMessage::createMethodCall(service, path, "org.mpris.MediaPlayer2.Player", name));
        };
        QCOMPARE(get("PlaybackStatus").toString(), "Playing");
        QCOMPARE(qdbus_cast<QVariantMap>(get("Metadata")).value("xesam:title").toString(), "Night Drive");
        QTRY_VERIFY(qdbus_cast<QVariantMap>(get("Metadata")).contains("mpris:artUrl"));
        call("PlayPause");
        QTRY_VERIFY(player().paused());
        call("Next");
        QTRY_COMPARE(player().queue()->current(), 1);
    }
};

int main(int argc, char **argv)
{
    App::prepare();
    QGuiApplication app(argc, argv);
    QGuiApplication::setQuitOnLastWindowClosed(false);
    Tests tests;
    return QTest::qExec(&tests, argc, argv);
}
#include "tests.moc"
