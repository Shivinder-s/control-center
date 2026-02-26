// MediaController.cpp
//
// Stage 0: stub that emits placeholder MediaInfo so QML pages render.
// Stage 1: replace the stub bodies with real C++/WinRT GSMTCS calls.
//
// IMPORTANT: WinRT headers MUST be included before Qt headers in any TU that
// uses both.  This file keeps WinRT entirely isolated.

// ── WinRT includes (isolated to this TU) ────────────────────────────────────
// Uncomment when implementing Stage 1:
// #include <winrt/base.h>
// #include <winrt/Windows.Foundation.h>
// #include <winrt/Windows.Media.Control.h>

#include "MediaController.h"

#include <QTimer>
#include <QDebug>
#include <QThread>

// ---------------------------------------------------------------------------
// Pimpl — will hold WinRT session manager handle in Stage 1
// ---------------------------------------------------------------------------
struct MediaController::Impl {
    // winrt::Windows::Media::Control::GlobalSystemMediaTransportControlsSessionManager manager{nullptr};
    // winrt::Windows::Media::Control::GlobalSystemMediaTransportControlsSession currentSession{nullptr};
    bool initialised = false;
};

// ---------------------------------------------------------------------------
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
// Thread run — owns WinRT apartment
// ---------------------------------------------------------------------------
void MediaController::run()
{
    m_running = true;

    // TODO Stage 1: winrt::init_apartment(winrt::apartment_type::multi_threaded);
    // TODO Stage 1: Obtain GlobalSystemMediaTransportControlsSessionManager,
    //               subscribe to SessionsChanged and CurrentSessionChanged events.

    qDebug("MediaController: running (stub — Stage 1 will add WinRT GSMTCS)");

    // ── Stub: emit empty media info so QML page renders without crashing ─────
    MediaInfo placeholder;
    placeholder.title    = "No media";
    placeholder.artist   = "";
    placeholder.isPlaying = false;
    emit mediaInfoUpdated(placeholder);

    exec();  // Event loop — receives command slots cross-thread

    // TODO Stage 1: winrt::uninit_apartment();
}

// ---------------------------------------------------------------------------
// Command slots — invoked cross-thread via QueuedConnection
// ---------------------------------------------------------------------------
void MediaController::onPlay()
{
    // TODO Stage 1: currentSession.TryPlayAsync().get();
    qDebug("MediaController: play (stub)");
}

void MediaController::onPause()
{
    // TODO Stage 1: currentSession.TryPauseAsync().get();
    qDebug("MediaController: pause (stub)");
}

void MediaController::onNext()
{
    // TODO Stage 1: currentSession.TrySkipNextAsync().get();
    qDebug("MediaController: next (stub)");
}

void MediaController::onPrev()
{
    // TODO Stage 1: currentSession.TrySkipPreviousAsync().get();
    qDebug("MediaController: prev (stub)");
}

void MediaController::onSeek(qint64 positionMs)
{
    Q_UNUSED(positionMs)
    // TODO Stage 1: currentSession.TryChangePlaybackPositionAsync(
    //     std::chrono::duration_cast<std::chrono::nanoseconds>(
    //         std::chrono::milliseconds(positionMs)).count()).get();
    qDebug("MediaController: seek %lld ms (stub)", positionMs);
}
