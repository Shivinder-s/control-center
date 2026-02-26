// VolumeController.cpp — Stage 1
// Windows Core Audio COM API:
//   IMMDeviceEnumerator  → default render endpoint
//   IAudioEndpointVolume → master volume + mute with live change callback
//
// COM headers MUST be isolated in this TU away from Qt headers.

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <audiopolicy.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>          // Microsoft::WRL::ComPtr

using Microsoft::WRL::ComPtr;

#include "VolumeController.h"

#include <QDebug>
#include <QMetaObject>

// ============================================================================
// IAudioEndpointVolumeCallback implementation
// Fires on ANY master volume change (our own or external)
// ============================================================================
class VolumeCallback : public IAudioEndpointVolumeCallback
{
public:
    explicit VolumeCallback(VolumeController *controller)
        : m_controller(controller), m_refCount(1) {}

    // IUnknown
    ULONG STDMETHODCALLTYPE AddRef() override { return ++m_refCount; }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG ref = --m_refCount;
        if (ref == 0) delete this;
        return ref;
    }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **ppv) override {
        if (riid == IID_IUnknown || riid == __uuidof(IAudioEndpointVolumeCallback)) {
            *ppv = static_cast<IAudioEndpointVolumeCallback *>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    // IAudioEndpointVolumeCallback
    HRESULT STDMETHODCALLTYPE OnNotify(PAUDIO_VOLUME_NOTIFICATION_DATA pNotify) override {
        if (!pNotify) return E_POINTER;
        // Marshal back to Qt main thread via QueuedConnection
        QMetaObject::invokeMethod(
            m_controller, "onExternalVolumeChange",
            Qt::QueuedConnection,
            Q_ARG(float, pNotify->fMasterVolume),
            Q_ARG(bool,  pNotify->bMuted));
        return S_OK;
    }

private:
    VolumeController *m_controller;
    std::atomic<ULONG> m_refCount;
};

// ============================================================================
// Pimpl
// ============================================================================
struct VolumeController::Impl {
    ComPtr<IMMDeviceEnumerator>  enumerator;
    ComPtr<IMMDevice>            device;
    ComPtr<IAudioEndpointVolume> endpointVolume;
    VolumeCallback              *callback = nullptr;
    bool                         initialised = false;
};

// ============================================================================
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
void VolumeController::run()
{
    m_running = true;

    // Move object affinity to this worker thread so command slots and the
    // VolumeCallback invokeMethod both dispatch here via exec().
    moveToThread(QThread::currentThread());

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) {
        qCritical("VolumeController: CoInitializeEx failed (0x%08lx)", hr);
        return;
    }

    // Get device enumerator
    hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                          IID_PPV_ARGS(&m_impl->enumerator));
    if (FAILED(hr)) { qCritical("VolumeController: MMDeviceEnumerator failed"); goto cleanup; }

    // Get default audio render endpoint (speakers / headphones)
    hr = m_impl->enumerator->GetDefaultAudioEndpoint(
        eRender, eConsole, &m_impl->device);
    if (FAILED(hr)) { qCritical("VolumeController: GetDefaultAudioEndpoint failed"); goto cleanup; }

    // Activate IAudioEndpointVolume
    hr = m_impl->device->Activate(__uuidof(IAudioEndpointVolume),
                                   CLSCTX_ALL, nullptr,
                                   reinterpret_cast<void **>(m_impl->endpointVolume.GetAddressOf()));
    if (FAILED(hr)) { qCritical("VolumeController: IAudioEndpointVolume activate failed"); goto cleanup; }

    // Register change callback
    m_impl->callback = new VolumeCallback(this);
    m_impl->endpointVolume->RegisterControlChangeNotify(m_impl->callback);
    m_impl->initialised = true;

    {
        // Emit initial values
        float vol  = 0.f;
        BOOL  mute = FALSE;
        m_impl->endpointVolume->GetMasterVolumeLevelScalar(&vol);
        m_impl->endpointVolume->GetMute(&mute);
        emit volumeChanged(vol, static_cast<bool>(mute));
    }

    qInfo("VolumeController: Core Audio initialised successfully");
    exec();  // Event loop — processes onSetMasterVolume / onToggleMasterMute slots

    // Cleanup
    if (m_impl->callback) {
        m_impl->endpointVolume->UnregisterControlChangeNotify(m_impl->callback);
        m_impl->callback->Release();
        m_impl->callback = nullptr;
    }

cleanup:
    m_impl->endpointVolume.Reset();
    m_impl->device.Reset();
    m_impl->enumerator.Reset();
    m_impl->initialised = false;
    CoUninitialize();
}

// ---------------------------------------------------------------------------
// Command slots — invoked cross-thread via QueuedConnection (MTA is thread-safe)
// ---------------------------------------------------------------------------
void VolumeController::onSetMasterVolume(float value)
{
    if (!m_impl->initialised) return;
    value = qBound(0.f, value, 1.f);
    m_impl->endpointVolume->SetMasterVolumeLevelScalar(value, &GUID_NULL);
    // Callback will fire and emit volumeChanged — no need to emit here
}

void VolumeController::onToggleMasterMute()
{
    if (!m_impl->initialised) return;
    BOOL muted = FALSE;
    m_impl->endpointVolume->GetMute(&muted);
    m_impl->endpointVolume->SetMute(!muted, &GUID_NULL);
}

// Invoked from VolumeCallback via invokeMethod(QueuedConnection) — runs on main thread
void VolumeController::onExternalVolumeChange(float volume, bool muted)
{
    emit volumeChanged(volume, muted);
}
