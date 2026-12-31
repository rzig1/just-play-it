#pragma once
#include <QQuickAsyncImageProvider>
#include <QThreadPool>

// image://thumb/<percent-encoded path>. Made on demand by ffmpeg, two at a time, cached in ~/.cache.
class Thumbs : public QQuickAsyncImageProvider
{
public:
    Thumbs();
    ~Thumbs() override;
    QQuickImageResponse *requestImageResponse(const QString &id, const QSize &requested) override;

    // Returns the cached JPEG, creating it if needed; empty when the file has no picture. Blocking.
    static QString ensure(const QString &path, const std::atomic_bool *cancel = nullptr);

private:
    QThreadPool m_pool;
};
