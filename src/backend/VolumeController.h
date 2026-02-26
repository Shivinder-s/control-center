#pragma once

#include <QThread>

// ---------------------------------------------------------------------------
// VolumeController
//
// Wraps the Windows Core Audio COM API:
//   - IMMDeviceEnumerator  → default render endpoint
//   - IAudioEndpointVolume → master volume / mute (with change callback)
//   - IAudioSessionManager2 / IAudioSessionEnumerator → per-app volumes (Stage 2)
//
// Runs on a dedicated QThread with COINIT_MULTITHREADED COM apartment.
// Emits volumeChanged() — received by AppModel via QueuedConnection.
// ---------------------------------------------------------------------------
class VolumeController : public QThread
{
    Q_OBJECT

public:
    explicit VolumeController(QObject *parent = nullptr);
    ~VolumeController() override;

    void stop();

signals:
    // Emitted on every master volume / mute change (own action or external)
    void volumeChanged(float volume, bool muted);

public slots:
    // Connected from AppModel::requestSetMasterVolume / requestToggleMasterMute
    void onSetMasterVolume(float value);
    void onToggleMasterMute();

    // Invoked from VolumeCallback via QMetaObject::invokeMethod (QueuedConnection)
    void onExternalVolumeChange(float volume, bool muted);

protected:
    void run() override;

private:
    // COM implementation detail — hidden in .cpp to avoid Windows header
    // pollution in translation units that include this header
    struct Impl;
    Impl *m_impl = nullptr;

    bool m_running = false;
};
