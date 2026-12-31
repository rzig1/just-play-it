#include "Thumbs.h"
#include "Paths.h"
#include <QFile>
#include <QImageReader>
#include <QProcess>
#include <QUrl>
#include <unistd.h>

namespace {
struct Shared { std::atomic_bool cancelled = false; };

class Response : public QQuickImageResponse
{
    Q_OBJECT
public:
    std::shared_ptr<Shared> shared = std::make_shared<Shared>();
    QImage image;
    QQuickTextureFactory *textureFactory() const override { return QQuickTextureFactory::textureFactoryForImage(image); }
    void cancel() override { shared->cancelled = true; }
};
}

static std::atomic_bool s_quitting = false;

Thumbs::Thumbs() { s_quitting = false; m_pool.setMaxThreadCount(2); m_pool.setExpiryTimeout(5000); }
Thumbs::~Thumbs() { s_quitting = true; m_pool.clear(); m_pool.waitForDone(); }

static bool grab(const QString &path, const QString &out, bool seek, const std::atomic_bool *cancel)
{
    QProcess ffmpeg;
    ffmpeg.setChildProcessModifier([] { if (::nice(10)) {} });
    QStringList args{"-v", "quiet", "-nostdin", "-y", "-threads", "1"};
    if (seek) args << "-ss" << "20" << "-noaccurate_seek";
    args << "-i" << "file:" + path << "-map" << "0:v:0" << "-frames:v" << "1" << "-an"
         << "-vf" << "scale=320:320:force_original_aspect_ratio=decrease:force_divisible_by=2" << "-q:v" << "4"
         << "-f" << "image2" << "-update" << "1" << "file:" + out;
    ffmpeg.setStandardOutputFile(QProcess::nullDevice());
    ffmpeg.setStandardErrorFile(QProcess::nullDevice());
    ffmpeg.start("ffmpeg", args);
    for (int waited = 0; !ffmpeg.waitForFinished(100); waited += 100) {
        if (ffmpeg.state() == QProcess::NotRunning) break;
        if (waited > 10000 || s_quitting || (cancel && *cancel)) {
            ffmpeg.kill();
            ffmpeg.waitForFinished();
            QFile::remove(out);
            return false;
        }
    }
    if (QFile(out).size() > 0) return true;
    QFile::remove(out);
    return false;
}

QString Thumbs::ensure(const QString &path, const std::atomic_bool *cancel)
{
    if (Paths::isUrl(path) || !QFile::exists(path)) return {};
    const auto kind = Paths::kindOf(path);
    if (kind != Paths::Kind::Audio && kind != Paths::Kind::Video) return {};
    const QString base = Paths::cache("thumbnails/" + Paths::cacheKey(path));
    const QString jpeg = base + ".jpg", none = base + ".none";
    if (QFile::exists(jpeg)) return jpeg;
    if (QFile::exists(none)) return {};
    // Unique temporary name: two threads may want the same file.
    const QString tmp = base + QStringLiteral(".%1.part.jpg").arg(quintptr(QThread::currentThreadId()), 0, 16);
    const bool video = kind == Paths::Kind::Video;
    if ((video && grab(path, tmp, true, cancel)) || (!(cancel && *cancel) && grab(path, tmp, false, cancel))) {
        if (!QFile::rename(tmp, jpeg)) QFile::remove(tmp);
        return jpeg;
    }
    if (!s_quitting && !(cancel && *cancel)) { // remember that there is nothing to show
        QFile marker(none);
        if (!marker.open(QIODevice::WriteOnly)) qWarning("cannot write to the thumbnail cache");
    }
    return {};
}

QQuickImageResponse *Thumbs::requestImageResponse(const QString &id, const QSize &requested)
{
    auto *response = new Response;
    m_pool.start([response, shared = response->shared, requested, path = QUrl::fromPercentEncoding(id.toUtf8())] {
        // The engine keeps `response` alive until finished() has been emitted.
        if (!shared->cancelled) {
            if (const QString file = Thumbs::ensure(path, &shared->cancelled); !file.isEmpty()) {
                QImageReader reader(file);
                if (requested.width() > 0) {
                    const QSize full = reader.size();
                    if (full.width() > requested.width()) reader.setScaledSize(full.scaled(requested, Qt::KeepAspectRatioByExpanding));
                }
                response->image = reader.read();
            }
        }
        emit response->finished();
    });
    return response;
}

#include "Thumbs.moc"
