#pragma once

#include <QThread>
#include "AppModel.h"   // for MediaInfo

// ---------------------------------------------------------------------------
// MediaController
//
// Wraps the Windows GlobalSystemMediaTransportControlsSessionManager (WinRT).
// Runs on a dedicated QThread with its own WinRT apartment.
//
// Emits mediaInfoUpdated() — received by AppModel via QueuedConnection.
// Receives command slots from AppModel signals (also QueuedConnection).
// ---------------------------------------------------------------------------
class MediaController : public QThread
{
    Q_OBJECT

public:
    explicit MediaController(QObject *parent = nullptr);
    ~MediaController() override;

    void stop();

signals:
    void mediaInfoUpdated(const MediaInfo &info);

public slots:
    // Invoked from AppModel request signals via QueuedConnection.
    // These are dispatched by exec() on the worker thread.
    void onPlay();
    void onPause();
    void onNext();
    void onPrev();
    void onSeek(qint64 positionMs);

protected:
    void run() override;

private slots:
    void pollSession();

private:
    void updateCurrentSession();

    struct Impl;
    Impl *m_impl = nullptr;

    bool m_running = false;
};
