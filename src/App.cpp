#include "App.h"
#include "Thumbs.h"
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlExtensionPlugin>
#include <QQuickStyle>
#include <QSurfaceFormat>
#include <clocale>

Q_IMPORT_QML_PLUGIN(JustPlayItPlugin)

void App::prepare()
{
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL); // mpv's render API speaks OpenGL
    QCoreApplication::setApplicationName("just-play-it");
    QCoreApplication::setApplicationVersion(JPI_VERSION);
    QGuiApplication::setApplicationDisplayName("Just Play It");
    QGuiApplication::setDesktopFileName("just-play-it");
    QQuickStyle::setStyle("Basic");
}

static QString hwdecAfterLocale(const QString &hwdec)
{
    std::setlocale(LC_NUMERIC, "C"); // Qt resets it; libmpv refuses to start otherwise
    return hwdec;
}

App::App(const QString &hwdec, const QVariantMap &windowProperties) : player(Owned(), hwdecAfterLocale(hwdec)), desktop(&player)
{
    for (const char *weight : {"Regular", "Medium", "SemiBold"})
        QFontDatabase::addApplicationFont(QStringLiteral(":/qt/qml/JustPlayIt/assets/fonts/SairaSemiCondensed-%1.ttf").arg(weight));
    QFont font("Saira SemiCondensed");
    font.setPixelSize(14);
    QGuiApplication::setFont(font);
    QGuiApplication::setWindowIcon(QIcon(":/qt/qml/JustPlayIt/assets/just-play-it.svg"));

    engine.addImageProvider("thumb", new Thumbs);
    engine.setInitialProperties(windowProperties);
    engine.loadFromModule("JustPlayIt", "Main");

    if (QQuickWindow *w = window()) {
        QObject::connect(&desktop, &Desktop::raise, w, [w] { w->show(); w->raise(); w->requestActivate(); });
        QObject::connect(&desktop, &Desktop::quit, w, [w] { w->close(); });
    }
}

App::~App() { player.saveSession(); }

QQuickWindow *App::window() const
{
    return engine.rootObjects().isEmpty() ? nullptr : qobject_cast<QQuickWindow *>(engine.rootObjects().first());
}
