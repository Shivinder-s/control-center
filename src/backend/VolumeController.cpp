// VolumeController.cpp
//
// Stage 0: stub that emits default volume so QML pages render.
// Stage 1: replace stub with real Core Audio COM implementation.
//
// COM headers are isolated to this translation unit.

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
// Stage 1 uncomment:
// #include <mmdeviceapi.h>
// #include <endpointvolume.h>
// #include <audiopolicy.h>
// #include <functiondiscoverykeys_devpkey.h>

#include "VolumeController.h"

#include <QDebug>
#include <QTimer>

// ---------------------------------------------------------------------------
// Pimpl — will hold COM interface pointers in Stage 1
// ---------------------------------------------------------------------------
struct VolumeController::Impl {
    // IMMDeviceEnumerator   *enumerator   = nullptr;
    // IMMDevice             *device       = nullptr;
    // IAudioEndpointVolume  *endpointVolume = nullptr;
    // IAudioSessionManager2 *sessionManager = nullptr;  // Stage 2
    bool initialised = false;
};

// ---------------------------------------------------------------------------
VolumeController::VolumeController(QObject *parent)
    : QThread(parent)
    , m_impl(new Impl)
{}

VolumeController::~VolumeController()
{
    stop();
    wait();
    delete m_impl;
}

void VolumeController::stop()
{
    m_running = false;
    quit();
}

// ---------------------------------------------------------------------------
// Thread run — owns COM apartment
// ---------------------------------------------------------------------------
void VolumeController::run()
{
    m_running = true;

    // TODO Stage 1: CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    // TODO Stage 1: CoCreateInstance(CLSID_MMDeviceEnumerator, ...) → IMMDeviceEnumerator
    // TODO Stage 1: enumerator->GetDefaultAudioEndpoint(eRender, eConsole) → IMMDevice
    // TODO Stage 1: device->Activate(IID_IAudioEndpointVolume, ...) → IAudioEndpointVolume
    // TODO Stage 1: Register IAudioEndpointVolumeCallback to get real-time change events

    qDebug("VolumeController: running (stub — Stage 1 will add Core Audio COM)");

    // ── Stub: emit 100% / unmuted so the QML slider has a sensible default ───
    emit volumeChanged(1.0f, false);

    exec();  // Event loop

    // TODO Stage 1: endpointVolume->Release(); device->Release(); enumerator->Release();
    // TODO Stage 1: CoUninitialize();
}

// ---------------------------------------------------------------------------
// Command slots — invoked cross-thread via QueuedConnection
// ---------------------------------------------------------------------------
void VolumeController::onSetMasterVolume(float value)
{
    // TODO Stage 1: m_impl->endpointVolume->SetMasterVolumeLevelScalar(value, &GUID_NULL);
    qDebug("VolumeController: set master volume %.2f (stub)", static_cast<double>(value));
    emit volumeChanged(value, false);
}

void VolumeController::onToggleMasterMute()
{
    // TODO Stage 1: BOOL muted; endpointVolume->GetMute(&muted);
    //               endpointVolume->SetMute(!muted, &GUID_NULL);
    qDebug("VolumeController: toggle mute (stub)");
}
