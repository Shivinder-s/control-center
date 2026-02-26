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
    // These slots will be connected from AppModel::requestMediaXxx signals
    // They are invoked across the thread boundary via QueuedConnection.
    void onPlay();
    void onPause();
    void onNext();
    void onPrev();
    void onSeek(qint64 positionMs);

protected:
    void run() override;

private:
    // WinRT implementation detail — hidden in .cpp to avoid polluting headers
    // with WinRT includes (which conflict with Qt headers unless carefully isolated)
    struct Impl;
    Impl *m_impl = nullptr;

    bool m_running = false;
};
