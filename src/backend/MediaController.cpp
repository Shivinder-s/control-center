// MediaController.cpp — Stage 1
// Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager (WinRT)
//
// Threading model:
//   Worker thread (run()) — MTA apartment, owns WinRT session manager + polling timer
//   Main thread — posts commands via QueuedConnection which exec() dispatches here
//
// WinRT MUST be included BEFORE Qt headers in this TU.

// ── WinRT / Windows headers ──────────────────────────────────────────────────
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <winrt/base.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.Control.h>
#include <winrt/Windows.Storage.Streams.h>

namespace wmc = winrt::Windows::Media::Control;
namespace wf  = winrt::Windows::Foundation;

// ── Qt headers (after WinRT) ────────────────────────────────────────────────
#include "MediaController.h"

#include <QTimer>
#include <QDebug>
#include <QUrl>
#include <QDir>
#include <QStandardPaths>
#include <mutex>

// ============================================================================
// Pimpl — holds WinRT state
// ============================================================================
struct MediaController::Impl {
    wmc::GlobalSystemMediaTransportControlsSessionManager manager{ nullptr };
    wmc::GlobalSystemMediaTransportControlsSession         session{ nullptr };
    winrt::event_token sessionChangedToken{};
    std::mutex         sessionMutex;   // guards session across thread boundary
    bool               initialised = false;
};

// ============================================================================
MediaController::MediaController(QObject *parent)
    : QThread(parent)
    , m_impl(new Impl)
{}

MediaController::~MediaController()
{
    stop();
    wait();
    delete m_impl;
}

void MediaController::stop()
{
    m_running = false;
    quit();
}

// ---------------------------------------------------------------------------
// Run — worker thread, MTA
// ---------------------------------------------------------------------------
void MediaController::run()
{
    m_running = true;

    // Move object affinity to this worker thread so command slots (onPlay etc.)
    // are dispatched here by exec(), keeping WinRT calls on the MTA thread.
    moveToThread(QThread::currentThread());

    try {
        winrt::init_apartment(winrt::apartment_type::multi_threaded);
    } catch (const winrt::hresult_error &e) {
        // COM already initialised (e.g. Qt STA) — continue, object marshaling will handle it
        qWarning("MediaController: WinRT init note: %s",
                 qPrintable(QString::fromStdWString(e.message().c_str())));
    }

    try {
        // Request session manager (async → block here on worker thread)
        m_impl->manager =
            wmc::GlobalSystemMediaTransportControlsSessionManager::RequestAsync().get();

        // Subscribe to CurrentSessionChanged
        m_impl->sessionChangedToken = m_impl->manager.CurrentSessionChanged(
            [this](auto &&, auto &&) {
                updateCurrentSession();
                pollSession();
            });

        m_impl->initialised = true;
        qInfo("MediaController: GSMTCS session manager acquired");

        // Grab the initial current session
        updateCurrentSession();

    } catch (const winrt::hresult_error &e) {
        qCritical("MediaController: GSMTCS init failed: %s",
                  qPrintable(QString::fromStdWString(e.message().c_str())));
    }

    // Polling timer — runs on this thread's event loop (500ms for position, 1s for metadata)
    QTimer *pollTimer = nullptr;
    if (m_impl->initialised) {
        pollTimer = new QTimer();
        pollTimer->setInterval(1000);
        pollTimer->setTimerType(Qt::CoarseTimer);
        connect(pollTimer, &QTimer::timeout, this, &MediaController::pollSession);
        pollTimer->start();

        // Initial poll
        pollSession();
    } else {
        // Emit placeholder so QML doesn't show garbage
        MediaInfo info;
        info.title     = "Media unavailable";
        info.isPlaying = false;
        emit mediaInfoUpdated(info);
    }

    exec();  // Qt event loop — dispatches command slots (onPlay, onPause, etc.)

    // Cleanup
    if (pollTimer) { pollTimer->stop(); delete pollTimer; }

    if (m_impl->initialised && m_impl->manager) {
        m_impl->manager.CurrentSessionChanged(m_impl->sessionChangedToken);
        m_impl->manager = nullptr;
    }
    {
        std::lock_guard<std::mutex> lock(m_impl->sessionMutex);
        m_impl->session = nullptr;
    }
    m_impl->initialised = false;

    try { winrt::uninit_apartment(); } catch (...) {}
}

// ---------------------------------------------------------------------------
// Update which session is current (called from event callback or init)
// ---------------------------------------------------------------------------
void MediaController::updateCurrentSession()
{
    if (!m_impl->manager) return;
    std::lock_guard<std::mutex> lock(m_impl->sessionMutex);
    try {
        m_impl->session = m_impl->manager.GetCurrentSession();
    } catch (...) {
        m_impl->session = nullptr;
    }
}

// ---------------------------------------------------------------------------
// Poll current session for metadata + playback state
// ---------------------------------------------------------------------------
void MediaController::pollSession()
{
    MediaInfo info;
    wmc::GlobalSystemMediaTransportControlsSession session{ nullptr };

    {
        std::lock_guard<std::mutex> lock(m_impl->sessionMutex);
        session = m_impl->session;
    }

    if (!session) {
        emit mediaInfoUpdated(info);
        return;
    }

    try {
        // Media properties (title, artist, album art)
        auto props = session.TryGetMediaPropertiesAsync().get();
        if (props) {
            info.title  = QString::fromStdWString(props.Title().c_str());
            info.artist = QString::fromStdWString(props.Artist().c_str());
        }

        // Playback info (playing/paused)
        auto playback = session.GetPlaybackInfo();
        info.isPlaying =
            (playback.PlaybackStatus() ==
             wmc::GlobalSystemMediaTransportControlsSessionPlaybackStatus::Playing);

        // Timeline (position + duration)
        auto timeline = session.GetTimelineProperties();
        using namespace std::chrono;
        info.positionMs =
            duration_cast<milliseconds>(timeline.Position()).count();
        info.durationMs =
            duration_cast<milliseconds>(timeline.EndTime()).count();

    } catch (const winrt::hresult_error &e) {
        qDebug("MediaController: poll error: %s",
               qPrintable(QString::fromStdWString(e.message().c_str())));
    }

    emit mediaInfoUpdated(info);
}

// ---------------------------------------------------------------------------
// Command slots — dispatched by exec() on the worker thread
// Commands are connected with Qt::QueuedConnection in main.cpp so they run here
// ---------------------------------------------------------------------------
void MediaController::onPlay()
{
    std::lock_guard<std::mutex> lock(m_impl->sessionMutex);
    if (!m_impl->session) return;
    try { m_impl->session.TryPlayAsync().get(); } catch (...) {}
}

void MediaController::onPause()
{
    std::lock_guard<std::mutex> lock(m_impl->sessionMutex);
    if (!m_impl->session) return;
    try { m_impl->session.TryPauseAsync().get(); } catch (...) {}
}

void MediaController::onNext()
{
    std::lock_guard<std::mutex> lock(m_impl->sessionMutex);
    if (!m_impl->session) return;
    try { m_impl->session.TrySkipNextAsync().get(); } catch (...) {}
}

void MediaController::onPrev()
{
    std::lock_guard<std::mutex> lock(m_impl->sessionMutex);
    if (!m_impl->session) return;
    try { m_impl->session.TrySkipPreviousAsync().get(); } catch (...) {}
}

void MediaController::onSeek(qint64 positionMs)
{
    std::lock_guard<std::mutex> lock(m_impl->sessionMutex);
    if (!m_impl->session) return;
    try {
        using namespace std::chrono;
        nanoseconds pos = milliseconds(positionMs);
        m_impl->session.TryChangePlaybackPositionAsync(pos.count()).get();
    } catch (...) {}
}
