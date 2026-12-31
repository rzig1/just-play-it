#pragma once
#include "Browser.h"
#include "Desktop.h"
#include "Finder.h"
#include "Library.h"
#include "Player.h"
#include "Streams.h"
#include "Waveform.h"
#include <QQmlApplicationEngine>
#include <QQuickWindow>

// Owns the backend objects and the QML engine, in an order that shuts down cleanly.
class App
{
public:
    // Call before the QGuiApplication exists.
    static void prepare();

    explicit App(const QString &hwdec = {}, const QVariantMap &windowProperties = {});
    ~App();
    QQuickWindow *window() const;

    Player player;
    Library library{Owned()};
    Browser browser{Owned()};
    Streams streams{Owned()};
    Finder finder{Owned()};
    Waveform waveform{Owned()};
    Desktop desktop;
    QQmlApplicationEngine engine; // destroyed first
};
