#pragma once
#include <QQuickFramebufferObject>
#include <QtQml/qqmlregistration.h>

// Draws mpv's output inside the Qt scene graph (zero-copy with VA-API / NVDEC interop).
class MpvItem : public QQuickFramebufferObject
{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit MpvItem(QQuickItem *parent = nullptr);
    Renderer *createRenderer() const override;
};
