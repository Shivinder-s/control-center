#pragma once

#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

// ---------------------------------------------------------------------------
// Sensor snapshot (plain data struct, safe to copy across threads)
// ---------------------------------------------------------------------------
struct SensorSnapshot {
    float cpuLoad    = 0.f;  // %
    float cpuTemp    = 0.f;  // °C
    float gpuLoad    = 0.f;  // %
    float gpuTemp    = 0.f;  // °C
    float ramUsedGb  = 0.f;
    float ramTotalGb = 0.f;
};
Q_DECLARE_METATYPE(SensorSnapshot)

// ---------------------------------------------------------------------------
// Media info snapshot
// ---------------------------------------------------------------------------
struct MediaInfo {
    QString title;
    QString artist;
    QUrl    albumArtUrl;
    bool    isPlaying    = false;
    qint64  durationMs   = 0;
    qint64  positionMs   = 0;
};
Q_DECLARE_METATYPE(MediaInfo)

// ---------------------------------------------------------------------------
// AppModel — aggregates all backend data and exposes it to QML
// ---------------------------------------------------------------------------
class AppModel : public QObject
{
    Q_OBJECT

    // ── Sensor properties ────────────────────────────────────────────────────
    Q_PROPERTY(float cpuLoad    READ cpuLoad    NOTIFY cpuLoadChanged)
    Q_PROPERTY(float cpuTemp    READ cpuTemp    NOTIFY cpuTempChanged)
    Q_PROPERTY(float gpuLoad    READ gpuLoad    NOTIFY gpuLoadChanged)
    Q_PROPERTY(float gpuTemp    READ gpuTemp    NOTIFY gpuTempChanged)
    Q_PROPERTY(float ramUsedGb  READ ramUsedGb  NOTIFY ramUsedGbChanged)
    Q_PROPERTY(float ramTotalGb READ ramTotalGb NOTIFY ramTotalGbChanged)

    // ── Media properties ─────────────────────────────────────────────────────
    Q_PROPERTY(QString mediaTitle    READ mediaTitle    NOTIFY mediaTitleChanged)
    Q_PROPERTY(QString mediaArtist   READ mediaArtist   NOTIFY mediaArtistChanged)
    Q_PROPERTY(QUrl    mediaAlbumArt READ mediaAlbumArt NOTIFY mediaAlbumArtChanged)
    Q_PROPERTY(bool    isPlaying     READ isPlaying     NOTIFY isPlayingChanged)
    Q_PROPERTY(qint64  mediaDuration READ mediaDuration NOTIFY mediaDurationChanged)
    Q_PROPERTY(qint64  mediaPosition READ mediaPosition NOTIFY mediaPositionChanged)

    // ── Volume properties ────────────────────────────────────────────────────
    Q_PROPERTY(float masterVolume READ masterVolume NOTIFY masterVolumeChanged)
    Q_PROPERTY(bool  masterMuted  READ masterMuted  NOTIFY masterMutedChanged)

public:
    explicit AppModel(QObject *parent = nullptr);

    // ── Sensor accessors ──────────────────────────────────────────────────────
    float cpuLoad()    const { return m_cpuLoad; }
    float cpuTemp()    const { return m_cpuTemp; }
    float gpuLoad()    const { return m_gpuLoad; }
    float gpuTemp()    const { return m_gpuTemp; }
    float ramUsedGb()  const { return m_ramUsedGb; }
    float ramTotalGb() const { return m_ramTotalGb; }

    // ── Media accessors ───────────────────────────────────────────────────────
    QString mediaTitle()    const { return m_title; }
    QString mediaArtist()   const { return m_artist; }
    QUrl    mediaAlbumArt() const { return m_albumArt; }
    bool    isPlaying()     const { return m_isPlaying; }
    qint64  mediaDuration() const { return m_durationMs; }
    qint64  mediaPosition() const { return m_positionMs; }

    // ── Volume accessors ──────────────────────────────────────────────────────
    float masterVolume() const { return m_masterVolume; }
    bool  masterMuted()  const { return m_masterMuted; }

public slots:
    // Called from worker threads via QueuedConnection
    void onSensorData(const SensorSnapshot &snap);
    void onMediaInfo(const MediaInfo &info);
    void onVolumeChanged(float volume, bool muted);

    // QML-invokable media commands (forwarded to MediaController via signals)
    Q_INVOKABLE void mediaPlay();
    Q_INVOKABLE void mediaPause();
    Q_INVOKABLE void mediaNext();
    Q_INVOKABLE void mediaPrev();
    Q_INVOKABLE void mediaSeek(qint64 positionMs);

    // QML-invokable volume commands (forwarded to VolumeController via signals)
    Q_INVOKABLE void setMasterVolume(float value);
    Q_INVOKABLE void toggleMasterMute();

signals:
    // ── Sensor change signals ─────────────────────────────────────────────────
    void cpuLoadChanged();
    void cpuTempChanged();
    void gpuLoadChanged();
    void gpuTempChanged();
    void ramUsedGbChanged();
    void ramTotalGbChanged();

    // ── Media change signals ──────────────────────────────────────────────────
    void mediaTitleChanged();
    void mediaArtistChanged();
    void mediaAlbumArtChanged();
    void isPlayingChanged();
    void mediaDurationChanged();
    void mediaPositionChanged();

    // ── Volume change signals ─────────────────────────────────────────────────
    void masterVolumeChanged();
    void masterMutedChanged();

    // ── Commands forwarded to backend workers ─────────────────────────────────
    void requestMediaPlay();
    void requestMediaPause();
    void requestMediaNext();
    void requestMediaPrev();
    void requestMediaSeek(qint64 positionMs);
    void requestSetMasterVolume(float value);
    void requestToggleMasterMute();

private:
    // Sensor state
    float m_cpuLoad    = 0.f;
    float m_cpuTemp    = 0.f;
    float m_gpuLoad    = 0.f;
    float m_gpuTemp    = 0.f;
    float m_ramUsedGb  = 0.f;
    float m_ramTotalGb = 0.f;

    // Media state
    QString m_title;
    QString m_artist;
    QUrl    m_albumArt;
    bool    m_isPlaying  = false;
    qint64  m_durationMs = 0;
    qint64  m_positionMs = 0;

    // Volume state
    float m_masterVolume = 1.f;
    bool  m_masterMuted  = false;
};
