#pragma once

#include <QThread>
#include <QTimer>
#include <QNetworkAccessManager>
#include <QNetworkReply>

#include "AppModel.h"  // for SensorSnapshot

// ---------------------------------------------------------------------------
// SensorPoller
//
// Runs on a dedicated QThread. On each tick:
//   1. PDH query for CPU load and RAM.
//   2. HTTP GET to LibreHardwareMonitor REST (localhost:8085) for temps/fans.
// Emits sensorDataUpdated() which AppModel receives via QueuedConnection.
// ---------------------------------------------------------------------------
class SensorPoller : public QThread
{
    Q_OBJECT

public:
    explicit SensorPoller(QObject *parent = nullptr);
    ~SensorPoller() override;

    // Call before start() to customise the poll interval (ms)
    void setPollIntervalMs(int ms) { m_pollIntervalMs = ms; }

    // Gracefully stop the event loop and wait for the thread to finish
    void stop();

signals:
    void sensorDataUpdated(const SensorSnapshot &snap);

protected:
    void run() override;

private slots:
    void poll();

private:
    // PDH helpers
    bool  initPdh();
    float readCpuLoadPdh();
    void  readRam(float &usedGb, float &totalGb);

    // LHM helpers
    void probeLhm();   // blocking probe at startup
    void fetchLhmData();
    void parseLhmReply(QNetworkReply *reply, SensorSnapshot &snap);

    int  m_pollIntervalMs = 1000;
    bool m_running        = false;

    // PDH handles (opaque pointers — forward-declared to avoid pulling in pdh.h here)
    void *m_pdhQuery   = nullptr;
    void *m_cpuCounter = nullptr;

    QNetworkAccessManager *m_nam    = nullptr;
    QTimer                *m_timer  = nullptr;
    bool                   m_lhmAvailable = false;

    SensorSnapshot m_snapshot;
};
