#include "App.h"
#include <QCommandLineParser>
#include <QGuiApplication>

int main(int argc, char *argv[])
{
    App::prepare();
    QGuiApplication app(argc, argv);

    QCommandLineParser cli;
    cli.setApplicationDescription("Just Play It: a fast media player for Linux.");
    cli.addHelpOption();
    cli.addVersionOption();
    cli.addPositionalArgument("media", "Files, folders, playlists or stream addresses to play.", "[media...]");
    cli.addOptions({{{"f", "fullscreen"}, "Start in full screen."},
                    {"mode", "View to start in: full, theater, mini or inspector.", "mode", "full"},
                    {"hwdec", "Hardware decoder: auto-safe, vaapi, nvdec, vulkan-copy, no…", "decoder"},
                    {"volume", "Starting volume, 0 to 100.", "percent"},
                    {"shuffle", "Shuffle the queue."}});
    cli.process(app);

    const QString mode = cli.value("mode");
    if (!QStringList{"full", "theater", "mini", "inspector"}.contains(mode)) {
        qCritical("Unknown mode “%s”. Use full, theater, mini or inspector.", qPrintable(mode));
        return 2;
    }

    App jpi(cli.value("hwdec"), {{"mode", mode}, {"fullscreen", cli.isSet("fullscreen")}});
    if (!jpi.window()) return 1;
    if (cli.isSet("volume")) jpi.player.setVolume(cli.value("volume").toDouble());
    if (cli.isSet("shuffle")) jpi.player.shuffleNextLoad();
    if (const QStringList media = cli.positionalArguments(); !media.isEmpty()) jpi.player.open(media);
    return app.exec();
}
