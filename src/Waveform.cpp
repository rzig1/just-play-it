#include "Waveform.h"
#include "Paths.h"
#include <QFile>
#include <QSGGeometryNode>
#include <QSGVertexColorMaterial>
#include <QSaveFile>
#include <cmath>
#include <unistd.h>

static constexpr int Rate = 4000;        // enough for an envelope, cheap to decode
static constexpr double Longest = 1800;  // skip films: they would be read from disk twice

static Waveform *s_waveform = nullptr;
Waveform *Waveform::self() { return s_waveform; }

Waveform::Waveform(Owned)
{
    s_waveform = this;
    m_ffmpeg.setChildProcessModifier([] { if (::nice(15)) {} });
    m_ffmpeg.setStandardErrorFile(QProcess::nullDevice());
    connect(&m_ffmpeg, &QProcess::readyReadStandardOutput, this, &Waveform::consume);
    connect(&m_ffmpeg, &QProcess::finished, this, [this](int code) { finish(code); });
    connect(Player::self(), &Player::fileChanged, this, &Waveform::reset);
    connect(Player::self(), &Player::durationChanged, this, &Waveform::start);
}

Waveform::~Waveform()
{
    m_ffmpeg.disconnect(this);
    m_ffmpeg.kill();
    m_ffmpeg.waitForFinished(500);
    s_waveform = nullptr;
}

void Waveform::reset()
{
    m_path.clear();
    if (m_ffmpeg.state() != QProcess::NotRunning) {
        m_ffmpeg.kill();
        m_ffmpeg.waitForFinished(500);
    }
    if (m_peaks.isEmpty()) return;
    m_peaks.clear();
    emit peaksChanged();
}

void Waveform::start()
{
    const QString path = Player::self()->path();
    const double duration = Player::self()->duration();
    if (path.isEmpty() || path == m_path || Paths::isUrl(path) || duration < 1 || duration > Longest) return;
    if (!QFile::exists(path)) return;
    m_path = path;
    m_cacheFile = Paths::cache("waveforms/" + Paths::cacheKey(path));

    if (QFile cached(m_cacheFile); cached.open(QIODevice::ReadOnly) && cached.size() == Bins) {
        const QByteArray bytes = cached.readAll();
        m_peaks.resize(Bins);
        for (int i = 0; i < Bins; ++i) m_peaks[i] = uchar(bytes[i]) / 255.f;
        emit peaksChanged();
        return;
    }
    m_raw.fill(0, Bins);
    m_tail.clear();
    m_seen = 0;
    m_expected = duration * Rate;
    m_ffmpeg.start("ffmpeg", {"-v", "quiet", "-nostdin", "-threads", "1", "-i", "file:" + path, "-map", "0:a:0", "-vn",
                              "-ac", "1", "-ar", QString::number(Rate), "-f", "s16le", "-"}, QIODevice::ReadOnly);
}

void Waveform::consume()
{
    m_tail += m_ffmpeg.readAllStandardOutput();
    const qsizetype samples = m_tail.size() / 2;
    const char *data = m_tail.constData();
    for (qsizetype i = 0; i < samples; ++i, ++m_seen) {
        qint16 v;
        memcpy(&v, data + i * 2, 2);
        const int bin = qMin(int(m_seen / m_expected * Bins), Bins - 1);
        m_raw[bin] = qMax(m_raw[bin], std::abs(v / 32768.f));
    }
    m_tail.remove(0, samples * 2);
}

void Waveform::finish(int code)
{
    if (code != 0 || m_seen == 0 || m_path.isEmpty()) return;
    consume();
    float loudest = 0.01f;
    for (float v : std::as_const(m_raw)) loudest = qMax(loudest, v);
    QByteArray bytes(Bins, 0);
    m_peaks.resize(Bins);
    for (int i = 0; i < Bins; ++i) {
        m_peaks[i] = std::pow(m_raw[i] / loudest, 1.4f); // more contrast between quiet and loud passages
        bytes[i] = char(uchar(m_peaks[i] * 255));
    }
    if (QSaveFile file(m_cacheFile); file.open(QIODevice::WriteOnly)) {
        file.write(bytes);
        file.commit();
    }
    emit peaksChanged();
}

// ---------------------------------------------------------------- WaveformItem

WaveformItem::WaveformItem(QQuickItem *parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    connect(Waveform::self(), &Waveform::peaksChanged, this, &QQuickItem::update);
    connect(this, &WaveformItem::styleChanged, this, &QQuickItem::update);
}

void WaveformItem::setProgress(double p)
{
    // Repaint only when the playhead moves by at least half a pixel.
    if (qAbs(p - m_progress) * width() < 0.5) return;
    m_progress = p;
    emit styleChanged();
}

void WaveformItem::geometryChange(const QRectF &now, const QRectF &before)
{
    QQuickItem::geometryChange(now, before);
    update();
}

QSGNode *WaveformItem::updatePaintNode(QSGNode *old, UpdatePaintNodeData *)
{
    const auto &peaks = Waveform::self()->peaks();
    if (peaks.isEmpty() || width() < 8) {
        delete old;
        return nullptr;
    }
    constexpr float bar = 2, step = 3;
    const int bars = int(width() / step);

    auto *node = static_cast<QSGGeometryNode *>(old);
    if (!node) {
        node = new QSGGeometryNode;
        auto *geometry = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        node->setGeometry(geometry);
        node->setMaterial(new QSGVertexColorMaterial);
        node->setFlags(QSGNode::OwnsGeometry | QSGNode::OwnsMaterial);
    }
    node->geometry()->allocate(bars * 6);
    auto *v = node->geometry()->vertexDataAsColoredPoint2D();
    const float mid = float(height()) / 2, playhead = float(m_progress * width());
    for (int i = 0; i < bars; ++i) {
        const int from = i * int(peaks.size()) / bars, to = qMax(from + 1, (i + 1) * int(peaks.size()) / bars);
        float peak = 0;
        for (int k = from; k < to && k < peaks.size(); ++k) peak = qMax(peak, peaks[k]);
        const float half = qMax(1.f, peak * (mid - 1)), x = i * step;
        const QColor c = x < playhead ? m_played : m_unplayed;
        const uchar r = c.red(), g = c.green(), b = c.blue();
        v[0].set(x, mid - half, r, g, b, 255);
        v[1].set(x + bar, mid - half, r, g, b, 255);
        v[2].set(x, mid + half, r, g, b, 255);
        v[3] = v[1];
        v[4].set(x + bar, mid + half, r, g, b, 255);
        v[5] = v[2];
        v += 6;
    }
    node->markDirty(QSGNode::DirtyGeometry);
    return node;
}
