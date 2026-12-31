#pragma once
#include "Player.h"
#include <QProcess>
#include <QQuickItem>

// Peaks of the current local file, decoded once by a low-priority ffmpeg and cached.
class Waveform : public QObject
{
    Q_OBJECT
    JPI_SINGLETON(Waveform)
    Q_PROPERTY(bool available READ available NOTIFY peaksChanged)
public:
    static constexpr int Bins = 1200;
    explicit Waveform(Owned);
    ~Waveform() override;
    bool available() const { return !m_peaks.isEmpty(); }
    const QList<float> &peaks() const { return m_peaks; }

signals:
    void peaksChanged();

private:
    void reset();
    void start();
    void consume();
    void finish(int code);

    QProcess m_ffmpeg;
    QString m_path, m_cacheFile;
    QList<float> m_raw, m_peaks;
    QByteArray m_tail;
    double m_expected = 0;
    qint64 m_seen = 0;
};

// The seek bar itself: bars drawn as one batch of triangles per colour.
class WaveformItem : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(double progress MEMBER m_progress WRITE setProgress NOTIFY styleChanged)
    Q_PROPERTY(QColor played MEMBER m_played NOTIFY styleChanged)
    Q_PROPERTY(QColor unplayed MEMBER m_unplayed NOTIFY styleChanged)
public:
    explicit WaveformItem(QQuickItem *parent = nullptr);
    void setProgress(double);
signals:
    void styleChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *, UpdatePaintNodeData *) override;
    void geometryChange(const QRectF &, const QRectF &) override;

private:
    double m_progress = 0;
    QColor m_played{"#088395"}, m_unplayed{"#2A3D44"};
};
