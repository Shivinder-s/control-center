#include "AppModel.h"
#include <QDebug>

AppModel::AppModel(QObject *parent)
    : QObject(parent)
{
    // Register metatypes so they can cross thread boundaries via queued signals
    qRegisterMetaType<SensorSnapshot>("SensorSnapshot");
    qRegisterMetaType<MediaInfo>("MediaInfo");
}

// ---------------------------------------------------------------------------
// Sensor slot — called from SensorPoller thread (queued connection)
// ---------------------------------------------------------------------------
void AppModel::onSensorData(const SensorSnapshot &snap)
{
    bool changed = false;

#define UPDATE(field, signal) \
    if (!qFuzzyCompare(m_##field, snap.field)) { m_##field = snap.field; emit signal(); changed = true; }

    UPDATE(cpuLoad,    cpuLoadChanged)
    UPDATE(cpuTemp,    cpuTempChanged)
    UPDATE(gpuLoad,    gpuLoadChanged)
    UPDATE(gpuTemp,    gpuTempChanged)
    UPDATE(ramUsedGb,  ramUsedGbChanged)
    UPDATE(ramTotalGb, ramTotalGbChanged)

#undef UPDATE

    Q_UNUSED(changed)
}

// ---------------------------------------------------------------------------
// Media slot — called from MediaController thread (queued connection)
// ---------------------------------------------------------------------------
void AppModel::onMediaInfo(const MediaInfo &info)
{
    if (m_title != info.title)         { m_title      = info.title;      emit mediaTitleChanged(); }
    if (m_artist != info.artist)       { m_artist     = info.artist;     emit mediaArtistChanged(); }
    if (m_albumArt != info.albumArtUrl){ m_albumArt   = info.albumArtUrl;emit mediaAlbumArtChanged(); }
    if (m_isPlaying != info.isPlaying) { m_isPlaying  = info.isPlaying;  emit isPlayingChanged(); }
    if (m_durationMs != info.durationMs){ m_durationMs= info.durationMs; emit mediaDurationChanged(); }
    if (m_positionMs != info.positionMs){ m_positionMs= info.positionMs; emit mediaPositionChanged(); }
}

// ---------------------------------------------------------------------------
// Volume slot — called from VolumeController thread (queued connection)
// ---------------------------------------------------------------------------
void AppModel::onVolumeChanged(float volume, bool muted)
{
    if (!qFuzzyCompare(m_masterVolume, volume)) {
        m_masterVolume = volume;
        emit masterVolumeChanged();
    }
    if (m_masterMuted != muted) {
        m_masterMuted = muted;
        emit masterMutedChanged();
    }
}

// ---------------------------------------------------------------------------
// QML-invokable media commands — just emit signals; MediaController responds
// ---------------------------------------------------------------------------
void AppModel::mediaPlay()   { emit requestMediaPlay(); }
void AppModel::mediaPause()  { emit requestMediaPause(); }
void AppModel::mediaNext()   { emit requestMediaNext(); }
void AppModel::mediaPrev()   { emit requestMediaPrev(); }
void AppModel::mediaSeek(qint64 positionMs) { emit requestMediaSeek(positionMs); }

// ---------------------------------------------------------------------------
// QML-invokable volume commands
// ---------------------------------------------------------------------------
void AppModel::setMasterVolume(float value) { emit requestSetMasterVolume(value); }
void AppModel::toggleMasterMute()           { emit requestToggleMasterMute(); }
